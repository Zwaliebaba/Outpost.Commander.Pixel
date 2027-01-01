#pragma once

#include "RandomSequence.h"
#include "SoundBank.h"
#include "SoundSpace.h"

#include <DirectXMath.h>

#include <cstdint>
#include <memory>
#include <span>

namespace Neuron
{

  /// One thing to hear. It is to sound what a Sprite is to the picture.
  ///
  /// A sound that does not loop starts when it is asked for, and plays to its end. A loop has to be asked for in every frame, and fades out
  /// when it no longer is. So whoever plays it never has to remember to stop it.
  struct SoundCue
  {
    std::uint32_t soundIndex = 0; // In the bank.
    DirectX::XMFLOAT3 position{}; // Means nothing for a sound that is not positional.
    float volume = 1.0F;          // On top of the volume in the bank.
    float pitch = 1.0F;           // Two plays it twice as fast. That is the limit.
    std::uint32_t sourceKey = 0;  // Tells loops of one sound apart: the same key goes on with the same loop.
  };

  /// Plays the sounds of a bank with XAudio2 on whatever Windows plays its sound on. Without any such device it stays silent and keeps
  /// looking for one, because a game must run without sound. The thread needs COM.
  class SoundEngine
  {
  public:
    explicit SoundEngine(SoundBank _bank);
    ~SoundEngine();

    SoundEngine(const SoundEngine&) = delete;
    SoundEngine& operator=(const SoundEngine&) = delete;
    SoundEngine(SoundEngine&&) = delete;
    SoundEngine& operator=(SoundEngine&&) = delete;

    /// Everything there is to hear in this frame. Call once per frame, also when there is nothing.
    void Play(std::span<const SoundCue> _cues, const SoundListener& _listener, float _frameSeconds);
    /// Holds everything where it is until the next Play.
    void Suspend() noexcept;

    /// False when there is nothing to play on.
    [[nodiscard]] bool HasDevice() const noexcept
    {
      return m_device != nullptr;
    }
    /// How many sounds are being played now.
    [[nodiscard]] std::uint32_t VoiceCount() const noexcept;

  private:
    struct Voice;
    struct Device;

    [[nodiscard]] bool PrepareDevice(float _frameSeconds);
    void Start(const SoundCue& _cue, const SoundListener& _listener);
    void Advance(const SoundType& _type, Voice& _voice, const SoundListener& _listener, float _frameSeconds);

    SoundBank m_bank; // Before the device, which plays right out of it.
    RandomSequence m_random;
    float m_sinceTrySeconds = 0.0F; // Since it last looked for a device.
    bool m_isSuspended = false;
    std::unique_ptr<Device> m_device; // Null when there is none.
  };

} // namespace Neuron
