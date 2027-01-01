#include "pch.h"

#include "SoundEngine.h"

#include "Debug.h"

#include <winrt/base.h>

#include <atomic>
#include <optional>
#include <utility>

using namespace winrt;

namespace Neuron
{

  namespace
  {

    constexpr std::size_t MAX_SPEAKERS = XAUDIO2_MAX_AUDIO_CHANNELS;

    /// Voices of XAudio2 are not COM objects: they are destroyed, not released.
    struct VoiceDeleter
    {
      void operator()(IXAudio2Voice* _voice) const noexcept
      {
        _voice->DestroyVoice();
      }
    };

    /// Hears from XAudio2, on its own thread, that the device is gone.
    class DeviceWatch final : public IXAudio2EngineCallback
    {
    public:
      void STDMETHODCALLTYPE OnProcessingPassStart() noexcept override {}
      void STDMETHODCALLTYPE OnProcessingPassEnd() noexcept override {}
      void STDMETHODCALLTYPE OnCriticalError(HRESULT /*_error*/) noexcept override
      {
        m_isLost = true;
      }

      [[nodiscard]] bool IsLost() const noexcept
      {
        return m_isLost;
      }

    private:
      std::atomic<bool> m_isLost = false;
    };

    WAVEFORMATEX FormatOf(const Wave& _wave) noexcept
    {
      WAVEFORMATEX format{};
      format.wFormatTag = _wave.isFloat ? WAVE_FORMAT_IEEE_FLOAT : WAVE_FORMAT_PCM;
      format.nChannels = static_cast<WORD>(_wave.channelCount);
      format.nSamplesPerSec = _wave.framesPerSecond;
      format.nAvgBytesPerSec = _wave.framesPerSecond * _wave.FrameBytes();
      format.nBlockAlign = static_cast<WORD>(_wave.FrameBytes());
      format.wBitsPerSample = static_cast<WORD>(_wave.bitsPerSample);
      return format;
    }

  } // namespace

  struct SoundEngine::Voice
  {
    std::unique_ptr<IXAudio2SourceVoice, VoiceDeleter> source;
    SoundCue cue;
    float pitchFactor = 1.0F;
    float fade = 0.0F;        // From zero to one. Only a loop fades.
    std::uint64_t number = 0; // Grows with every start, so the lowest is the oldest.
    bool isActive = false;    // It has something to play.
    bool isWaiting = false;   // It has not been started yet.
    bool isWanted = false;    // Somebody asked for this loop in this frame.
  };

  struct SoundEngine::Device
  {
    // In this order, because the voices have to go before XAudio2 does, and XAudio2 before whoever listens to it.
    DeviceWatch watch;
    com_ptr<IXAudio2> audio;
    std::unique_ptr<IXAudio2MasteringVoice, VoiceDeleter> master;
    std::optional<SoundSpace> space;
    std::vector<std::vector<Voice>> voices; // For every sound of the bank.
    std::uint64_t startCount = 0;

    /// Throws winrt::hresult_error when there is nothing to play on.
    explicit Device(const SoundBank& _bank)
    {
      check_hresult(XAudio2Create(audio.put()));
      check_hresult(audio->RegisterForCallbacks(&watch));
      IXAudio2MasteringVoice* newMaster = nullptr;
      check_hresult(audio->CreateMasteringVoice(&newMaster, XAUDIO2_DEFAULT_CHANNELS, XAUDIO2_DEFAULT_SAMPLERATE, 0, nullptr, nullptr,
                                                AudioCategory_GameEffects));
      master.reset(newMaster);
      check_hresult(master->SetVolume(_bank.masterVolume));
      DWORD speakerMask = 0;
      check_hresult(master->GetChannelMask(&speakerMask));
      XAUDIO2_VOICE_DETAILS details{};
      master->GetVoiceDetails(&details);
      if (speakerMask == 0) // Some drivers do not say.
      {
        speakerMask = details.InputChannels == 1 ? SPEAKER_MONO : SPEAKER_STEREO;
      }
      space.emplace(speakerMask);

      // All voices exist from the start. A shot then costs no more than handing over its samples.
      for (const SoundType& type : _bank.sounds)
      {
        const WAVEFORMATEX format = FormatOf(type.wave);
        std::vector<Voice>& pool = voices.emplace_back(type.maxVoices);
        for (Voice& voice : pool)
        {
          IXAudio2SourceVoice* source = nullptr;
          check_hresult(audio->CreateSourceVoice(&source, &format));
          voice.source.reset(source);
        }
      }
    }
  };

  SoundEngine::SoundEngine(SoundBank _bank)
    : m_bank(std::move(_bank)),
      m_random(1)
  {
    static_cast<void>(PrepareDevice(0.0F));
  }

  SoundEngine::~SoundEngine() = default;

  bool SoundEngine::PrepareDevice(float _frameSeconds)
  {
    constexpr float RETRY_SECONDS = 5.0F;
    if (m_device != nullptr && m_device->watch.IsLost())
    {
      m_device.reset();
    }
    if (m_device != nullptr)
    {
      return true;
    }
    if (m_sinceTrySeconds > 0.0F)
    {
      m_sinceTrySeconds += _frameSeconds;
      m_sinceTrySeconds = m_sinceTrySeconds > RETRY_SECONDS ? 0.0F : m_sinceTrySeconds;
      return false;
    }
    try
    {
      m_device = std::make_unique<Device>(m_bank);
      m_isSuspended = false;
      return true;
    }
    catch (const hresult_error& error)
    {
      DebugTrace("Sound: nothing to play on (0x{:08X}).\n", static_cast<std::uint32_t>(error.code().value));
      m_sinceTrySeconds = std::max(_frameSeconds, 0.001F); // No device, or it went away again. Later perhaps.
      return false;
    }
  }

  void SoundEngine::Play(std::span<const SoundCue> _cues, const SoundListener& _listener, float _frameSeconds)
  {
    if (!PrepareDevice(_frameSeconds))
    {
      return;
    }
    if (m_isSuspended)
    {
      m_isSuspended = FAILED(m_device->audio->StartEngine());
    }
    for (std::vector<Voice>& pool : m_device->voices)
    {
      for (Voice& voice : pool)
      {
        voice.isWanted = false;
      }
    }
    for (const SoundCue& cue : _cues)
    {
      Start(cue, _listener);
    }
    for (std::size_t i = 0; i < m_bank.sounds.size(); ++i)
    {
      for (Voice& voice : m_device->voices[i])
      {
        if (voice.isActive)
        {
          Advance(m_bank.sounds[i], voice, _listener, _frameSeconds);
        }
      }
    }
  }

  void SoundEngine::Start(const SoundCue& _cue, const SoundListener& _listener)
  {
    using DirectX::XMLoadFloat3;
    ASSERT(_cue.soundIndex < m_bank.sounds.size());
    const SoundType& type = m_bank.sounds[_cue.soundIndex];
    const float distance = DirectX::XMVectorGetX(
      DirectX::XMVector3Length(DirectX::XMVectorSubtract(XMLoadFloat3(&_cue.position), XMLoadFloat3(&_listener.position))));
    if (type.isPositional && distance >= type.farUnits)
    {
      return; // Nobody hears it, and it would take the voice of something that can be heard.
    }

    std::vector<Voice>& pool = m_device->voices[_cue.soundIndex];
    if (type.isLooping)
    {
      const auto same = std::ranges::find_if(pool, [&](const Voice& _v) { return _v.isActive && _v.cue.sourceKey == _cue.sourceKey; });
      if (same != pool.end())
      {
        same->cue = _cue;
        same->isWanted = true;
        return;
      }
    }
    // A free voice if there is one, and otherwise the oldest.
    Voice& voice = *std::ranges::min_element(pool, {}, [](const Voice& _v) { return std::pair(_v.isActive, _v.number); });
    if (voice.isActive && type.isLooping && voice.isWanted)
    {
      return;
    }
    IXAudio2SourceVoice& source = *voice.source;
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(type.wave.bytes.size());
    buffer.pAudioData = reinterpret_cast<const BYTE*>(type.wave.bytes.data());
    if (type.isLooping)
    {
      buffer.LoopBegin = type.loopFirstFrame;
      buffer.LoopLength = type.loopFrameCount;
      buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
    }
    static_cast<void>(source.Stop());
    static_cast<void>(source.FlushSourceBuffers());
    if (FAILED(source.SubmitSourceBuffer(&buffer)))
    {
      voice.isActive = false;
      return;
    }
    voice.cue = _cue;
    voice.pitchFactor = 1.0F + m_random.Between(-type.pitchVariation, type.pitchVariation);
    voice.fade = type.isLooping ? 0.0F : 1.0F;
    voice.number = ++m_device->startCount;
    voice.isActive = true;
    voice.isWaiting = true;
    voice.isWanted = true;
  }

  void SoundEngine::Advance(const SoundType& _type, Voice& _voice, const SoundListener& _listener, float _frameSeconds)
  {
    IXAudio2SourceVoice& source = *_voice.source;
    if (_type.isLooping)
    {
      const float step = _type.fadeSeconds > 0.0F ? _frameSeconds / _type.fadeSeconds : 1.0F;
      _voice.fade = std::clamp(_voice.fade + (_voice.isWanted ? step : -step), 0.0F, 1.0F);
      if (!_voice.isWanted && _voice.fade <= 0.0F)
      {
        static_cast<void>(source.Stop());
        static_cast<void>(source.FlushSourceBuffers());
        _voice.isActive = false;
        return;
      }
    }
    else
    {
      XAUDIO2_VOICE_STATE state{};
      source.GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
      if (state.BuffersQueued == 0)
      {
        _voice.isActive = false;
        return;
      }
    }

    // What can fail here fails because the device is gone, and then the next frame finds out.
    static_cast<void>(source.SetVolume(_type.volume * _voice.cue.volume * _voice.fade));
    static_cast<void>(
      source.SetFrequencyRatio(std::clamp(_voice.cue.pitch * _voice.pitchFactor, XAUDIO2_MIN_FREQ_RATIO, XAUDIO2_DEFAULT_FREQ_RATIO)));
    if (_type.isPositional)
    {
      std::array<float, MAX_SPEAKERS> levels{};
      const SoundSpace& space = *m_device->space;
      const std::uint32_t speakerCount = space.SpeakerCount();
      space.FindLevels(_listener, _voice.cue.position, _type.nearUnits, _type.farUnits, std::span(levels).first(speakerCount));
      static_cast<void>(source.SetOutputMatrix(nullptr, 1, speakerCount, levels.data()));
    }
    if (_voice.isWaiting)
    {
      // Only now, or it could be heard for a moment with the settings of whatever this voice played before.
      static_cast<void>(source.Start());
      _voice.isWaiting = false;
    }
  }

  void SoundEngine::Suspend() noexcept
  {
    if (m_device != nullptr && !m_isSuspended)
    {
      m_device->audio->StopEngine();
      m_isSuspended = true;
    }
  }

  std::uint32_t SoundEngine::VoiceCount() const noexcept
  {
    std::ptrdiff_t count = 0;
    if (m_device != nullptr)
    {
      for (const std::vector<Voice>& pool : m_device->voices)
      {
        count += std::ranges::count_if(pool, &Voice::isActive);
      }
    }
    return static_cast<std::uint32_t>(count);
  }

} // namespace Neuron
