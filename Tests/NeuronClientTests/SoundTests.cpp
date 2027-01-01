#include "pch.h"

#include "SoundBank.h"
#include "SoundEngine.h"
#include "SoundSpace.h"
#include "Wave.h"

#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronClientTests
{

  namespace
  {

    constexpr std::array<std::string_view, 2> NAMES{"Shot", "Hum"};

    template <typename T> void Append(std::vector<std::byte>& _bytes, T _value)
    {
      const std::size_t start = _bytes.size();
      _bytes.resize(start + sizeof(T));
      std::memcpy(_bytes.data() + start, &_value, sizeof(T));
    }

    /// A .wav file of 16 bits and 1000 Hz, written out by hand. In front of the sound stands a chunk of three bytes that means nothing.
    std::vector<std::byte> SmallWave(std::uint16_t _channelCount, std::uint32_t _frameCount, std::uint16_t _format = 1)
    {
      const std::uint32_t dataBytes = _frameCount * _channelCount * 2;
      std::vector<std::byte> file;
      Append(file, 0x46464952U);
      Append(file, 48 + dataBytes);
      Append(file, 0x45564157U);
      Append(file, 0x20746D66U);
      Append(file, 16U);
      Append(file, _format);
      Append(file, _channelCount);
      Append(file, 1000U);
      Append(file, 2000U * _channelCount);
      Append(file, static_cast<std::uint16_t>(_channelCount * 2));
      Append(file, std::uint16_t{16});
      Append(file, 0x5453494CU);
      Append(file, 3U);
      Append(file, 0U); // Three bytes and one to get to an even place.
      Append(file, 0x61746164U);
      Append(file, dataBytes);
      for (std::uint32_t i = 0; i < _frameCount * _channelCount; ++i)
      {
        Append(file, static_cast<std::int16_t>(i));
      }
      return file;
    }

    bool IsRefused(const std::vector<std::byte>& _file)
    {
      try
      {
        static_cast<void>(ReadWave(_file));
        return false;
      }
      catch (const std::runtime_error&)
      {
        return true;
      }
    }

    /// A directory with sounds in it that is gone after the test.
    class SoundDirectory
    {
    public:
      explicit SoundDirectory(std::string_view _name)
        : m_path(std::filesystem::temp_directory_path() / std::format("OutpostCommander{}{}", _name, GetCurrentProcessId()))
      {
        std::filesystem::create_directories(m_path / "Audio");
        Write("Audio/Mono.wav", SmallWave(1, 1000));
        Write("Audio/Stereo.wav", SmallWave(2, 1000));
      }
      ~SoundDirectory()
      {
        try
        {
          std::filesystem::remove_all(m_path);
        }
        catch (...)
        {
          OutputDebugStringA("A directory of the sound tests stays behind.\n"); // No reason for a test to fail.
        }
      }
      SoundDirectory(const SoundDirectory&) = delete;
      SoundDirectory& operator=(const SoundDirectory&) = delete;
      SoundDirectory(SoundDirectory&&) = delete;
      SoundDirectory& operator=(SoundDirectory&&) = delete;

      [[nodiscard]] SoundBank Load(std::string_view _json) const
      {
        Write("Audio.json", std::as_bytes(std::span(_json)));
        return LoadSoundBank(m_path / "Audio.json", NAMES);
      }
      /// What the loader says about a file that is wrong. Empty when it takes it.
      [[nodiscard]] std::string ProblemWith(std::string_view _shot) const
      {
        try
        {
          static_cast<void>(Load(std::format(
            R"({{"sounds": {{"Shot": {}, "Hum": {{"file": "Audio/Stereo.wav", "loop": true, "positional": false}}}}}})", _shot)));
          return {};
        }
        catch (const std::runtime_error& error)
        {
          return error.what();
        }
      }

    private:
      void Write(std::string_view _name, std::span<const std::byte> _bytes) const
      {
        std::ofstream file(m_path / _name, std::ios::binary);
        file.write(reinterpret_cast<const char*>(_bytes.data()), static_cast<std::streamsize>(_bytes.size()));
      }

      std::filesystem::path m_path;
    };

  } // namespace

  TEST_CLASS(SoundTests)
  {
  public:
    TEST_METHOD(AWaveGivesItsSamples)
    {
      const Wave wave = ReadWave(SmallWave(2, 5));
      Assert::AreEqual(2U, wave.channelCount);
      Assert::AreEqual(1000U, wave.framesPerSecond);
      Assert::AreEqual(16U, wave.bitsPerSample);
      Assert::IsFalse(wave.isFloat);
      Assert::AreEqual(5U, wave.FrameCount());
      Assert::AreEqual(9, std::to_integer<int>(wave.bytes[18]));
    }

    TEST_METHOD(AWaveThatCannotBePlayedIsRefused)
    {
      constexpr std::uint16_t COMPRESSED = 2;
      Assert::IsTrue(IsRefused({}));
      Assert::IsTrue(IsRefused(SmallWave(1, 5, COMPRESSED)));
      Assert::IsTrue(IsRefused(SmallWave(6, 5)));
      Assert::IsTrue(IsRefused(SmallWave(1, 0)));
      // Cut off anywhere, it must not be read past its end.
      const std::vector<std::byte> whole = SmallWave(1, 5);
      for (std::size_t length = 0; length < whole.size(); ++length)
      {
        Assert::IsTrue(IsRefused({whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(length)}));
      }
    }

    TEST_METHOD(TheFileSaysHowEachSoundPlays)
    {
      const SoundDirectory directory("Settings");
      const SoundBank bank = directory.Load(R"({
      "masterVolume": 0.5,
      "sounds": {
        "Hum": { "file": "Audio/Stereo.wav", "loop": true, "loopStartSeconds": 0.25, "loopEndSeconds": 0.75, "fadeSeconds": 2, "positional": false },
        "Shot": { "file": "Audio/Mono.wav", "volume": 0.3, "pitchVariation": 0.1, "maxVoices": 6, "nearUnits": 10, "farUnits": 90 }
      }
    })");
      Assert::AreEqual(0.5F, bank.masterVolume);
      Assert::AreEqual(std::size_t{2}, bank.sounds.size());
      const SoundType& shot = bank.sounds[0]; // In the order of the names, not of the file.
      Assert::AreEqual(std::string("Shot"), shot.name);
      Assert::AreEqual(0.3F, shot.volume);
      Assert::AreEqual(0.1F, shot.pitchVariation);
      Assert::AreEqual(6U, shot.maxVoices);
      Assert::AreEqual(10.0F, shot.nearUnits);
      Assert::AreEqual(90.0F, shot.farUnits);
      Assert::IsFalse(shot.isLooping);
      Assert::IsTrue(shot.isPositional);
      const SoundType& hum = bank.sounds[1];
      Assert::IsTrue(hum.isLooping);
      Assert::IsFalse(hum.isPositional);
      Assert::AreEqual(250U, hum.loopFirstFrame);
      Assert::AreEqual(500U, hum.loopFrameCount);
      Assert::AreEqual(2.0F, hum.fadeSeconds);
    }

    TEST_METHOD(AMistakeInTheFileNamesTheSound)
    {
      const SoundDirectory directory("Mistakes");
      Assert::AreEqual(std::string(), directory.ProblemWith(R"({"file": "Audio/Mono.wav"})"));
      Assert::AreEqual(std::string("Audio.json: Shot: there is no setting called volum"),
                       directory.ProblemWith(R"({"file": "Audio/Mono.wav", "volum": 1})"));
      for (const std::string_view wrong :
           {R"({})", R"(5)", R"({"file": "Audio/Nothing.wav"})", R"({"file": "Audio/Stereo.wav"})",
            R"({"file": "Audio/Mono.wav", "loop": 1})", R"({"file": "Audio/Mono.wav", "volume": -1})",
            R"({"file": "Audio/Mono.wav", "loopStartSeconds": 0.1})", R"({"file": "Audio/Mono.wav", "loop": true, "loopEndSeconds": 1.5})",
            R"({"file": "Audio/Mono.wav", "nearUnits": 600})"})
      {
        Assert::IsTrue(directory.ProblemWith(wrong).starts_with("Audio.json: Shot: "), std::wstring(wrong.begin(), wrong.end()).c_str());
      }
      Assert::ExpectException<std::runtime_error>([&] { static_cast<void>(directory.Load(R"({"sounds": {}})")); });
    }

    TEST_METHOD(ASoundGetsQuieterUntilNobodyHearsIt)
    {
      Assert::AreEqual(1.0F, LoudnessAt(0.0F, 50.0F, 500.0F));
      Assert::AreEqual(1.0F, LoudnessAt(50.0F, 50.0F, 500.0F));
      const float middle = LoudnessAt(100.0F, 50.0F, 500.0F);
      Assert::IsTrue(middle > 0.4F && middle < 0.5F);
      Assert::IsTrue(LoudnessAt(300.0F, 50.0F, 500.0F) < middle);
      Assert::AreEqual(0.0F, LoudnessAt(500.0F, 50.0F, 500.0F), 0.0001F);
      Assert::AreEqual(0.0F, LoudnessAt(9000.0F, 50.0F, 500.0F), 0.0001F);
    }

    TEST_METHOD(ASoundComesFromItsSide)
    {
      const SoundSpace stereo(SPEAKER_STEREO);
      Assert::AreEqual(2U, stereo.SpeakerCount());
      std::array<float, 2> right{};
      std::array<float, 2> left{};
      std::array<float, 2> here{};
      stereo.FindLevels({}, {100.0F, 0.0F, 0.0F}, 50.0F, 500.0F, right);
      stereo.FindLevels({}, {-100.0F, 0.0F, 0.0F}, 50.0F, 500.0F, left);
      stereo.FindLevels({}, {}, 50.0F, 500.0F, here);
      Assert::IsTrue(right[1] > right[0] * 2.0F);
      Assert::AreEqual(right[1], left[0], 0.001F);
      Assert::IsTrue(here[0] > 0.0F);
      Assert::AreEqual(here[0], here[1], 0.001F);

      // Behind is behind, for whoever has the speakers for it.
      const SoundSpace surround(SPEAKER_5POINT1);
      std::array<float, 6> behind{};
      surround.FindLevels({}, {0.0F, 0.0F, -100.0F}, 50.0F, 500.0F, behind);
      Assert::IsTrue(behind[4] + behind[5] > (behind[0] + behind[1] + behind[2]) * 2.0F);
    }

    TEST_METHOD(TheEngineRunsWithAndWithoutADevice)
    {
      // The computers that test this have no sound device, and then it must be silent and nothing else. Where there is one, it counts.
      // The test runner may have started COM on this thread already, in its own way. That is as good.
      const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
      Assert::IsTrue(SUCCEEDED(com) || com == RPC_E_CHANGED_MODE);
      {
        const SoundDirectory directory("Engine");
        SoundEngine engine(directory.Load(R"({"masterVolume": 0, "sounds": {
        "Shot": {"file": "Audio/Mono.wav", "maxVoices": 2},
        "Hum": {"file": "Audio/Stereo.wav", "loop": true, "positional": false, "fadeSeconds": 0.1}}})"));
        const auto count = [&engine](std::uint32_t _count) { return engine.HasDevice() ? _count : 0U; };
        const std::array<SoundCue, 2> both{{{.soundIndex = 0}, {.soundIndex = 1}}};
        engine.Play(both, {}, 0.01F);
        Assert::AreEqual(count(2), engine.VoiceCount());
        engine.Play(both, {}, 0.01F);
        engine.Play(both, {}, 0.01F);
        Assert::AreEqual(count(3), engine.VoiceCount()); // The same loop goes on, and there are no more than two shots.
        const std::array<SoundCue, 1> farAway{{{.soundIndex = 0, .position = {5000.0F, 0.0F, 0.0F}}}};
        engine.Suspend();
        engine.Play(farAway, {}, 0.01F);
        Assert::AreEqual(count(3), engine.VoiceCount()); // The loop fades.
        engine.Play({}, {}, 0.05F);
        Assert::AreEqual(count(2), engine.VoiceCount());
      }
      if (SUCCEEDED(com))
      {
        CoUninitialize();
      }
    }
  };

} // namespace NeuronClientTests
