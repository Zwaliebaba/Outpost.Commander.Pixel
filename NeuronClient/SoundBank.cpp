#include "pch.h"

#include "SoundBank.h"

#include "BinaryFile.h"
#include "Json.h"

#include <cmath>
#include <format>
#include <optional>

namespace Neuron
{

  namespace
  {

    using JsonObject = std::vector<JsonMember>;

    constexpr double MAX_UNITS = 1.0e6;
    constexpr double MAX_SECONDS = 3600.0;

    /// The settings of one object in the file. A setting that nobody asked for is a typing error.
    class Settings
    {
    public:
      explicit Settings(const JsonValue& _value)
        : m_object(_value.As<JsonObject>())
      {
        if (m_object == nullptr)
        {
          throw std::runtime_error("it must be an object in { }");
        }
      }

      [[nodiscard]] const JsonValue* Find(std::string_view _name)
      {
        m_known.push_back(_name);
        const auto found = std::ranges::find(*m_object, _name, &JsonMember::name);
        return found == m_object->end() ? nullptr : &found->value;
      }

      /// Leaves the target as it is when the file does not have the setting.
      template <typename T> void Read(std::string_view _name, T& _target, std::string_view _kind)
      {
        if (const JsonValue* value = Find(_name))
        {
          const T* found = value->As<T>();
          if (found == nullptr)
          {
            throw std::runtime_error(std::format("{} must be {}", _name, _kind));
          }
          _target = *found;
        }
      }

      [[nodiscard]] std::optional<double> ReadNumber(std::string_view _name, double _lowest, double _highest)
      {
        if (Find(_name) == nullptr)
        {
          return std::nullopt;
        }
        double number = 0.0;
        Read(_name, number, "a number");
        if (number < _lowest || number > _highest)
        {
          throw std::runtime_error(std::format("{} must be from {} to {}", _name, _lowest, _highest));
        }
        return number;
      }

      void ReadNumber(std::string_view _name, float& _target, double _lowest, double _highest)
      {
        _target = static_cast<float>(ReadNumber(_name, _lowest, _highest).value_or(_target));
      }

      void RefuseUnknown() const
      {
        for (const JsonMember& member : *m_object)
        {
          if (!std::ranges::contains(m_known, member.name))
          {
            throw std::runtime_error(std::format("there is no setting called {}", member.name));
          }
        }
      }

    private:
      const JsonObject* m_object;
      std::vector<std::string_view> m_known;
    };

    Wave ReadWaveOf(const std::filesystem::path& _directory, const std::string& _fileName)
    {
      const std::filesystem::path relative(std::u8string(_fileName.begin(), _fileName.end()));
      const std::vector<std::byte> file = ReadBinaryFile(_directory / relative);
      try
      {
        return ReadWave(file);
      }
      catch (const std::exception& error)
      {
        throw std::runtime_error(std::format("{}: {}", _fileName, error.what()));
      }
    }

    void ReadLoop(Settings& _settings, SoundType& _type)
    {
      const std::optional<double> start = _settings.ReadNumber("loopStartSeconds", 0.0, MAX_SECONDS);
      const std::optional<double> end = _settings.ReadNumber("loopEndSeconds", 0.0, MAX_SECONDS);
      const bool hasFade = _settings.Find("fadeSeconds") != nullptr;
      _settings.ReadNumber("fadeSeconds", _type.fadeSeconds, 0.0, MAX_SECONDS);
      if (!_type.isLooping && (start.has_value() || end.has_value() || hasFade))
      {
        throw std::runtime_error("loopStartSeconds, loopEndSeconds and fadeSeconds need \"loop\": true");
      }
      const auto frameAt = [&_type](double _seconds)
      { return static_cast<std::uint32_t>(std::llround(_seconds * _type.wave.framesPerSecond)); };
      const std::uint32_t first = frameAt(start.value_or(0.0));
      const std::uint32_t last = end.has_value() ? frameAt(*end) : _type.wave.FrameCount();
      if (first >= last || last > _type.wave.FrameCount())
      {
        throw std::runtime_error("the loop must begin before it ends, and end within the file");
      }
      _type.loopFirstFrame = first;
      _type.loopFrameCount = last - first;
    }

    SoundType ReadSoundType(const JsonMember& _member, const std::filesystem::path& _directory)
    {
      constexpr double MAX_VOLUME = 4.0;
      constexpr double MAX_PITCH_VARIATION = 0.5;
      constexpr double MAX_VOICES = 32.0;
      Settings settings(_member.value);
      SoundType type;
      type.name = _member.name;

      std::string fileName;
      settings.Read("file", fileName, "the name of a .wav file");
      if (fileName.empty())
      {
        throw std::runtime_error("file is missing");
      }
      settings.Read("loop", type.isLooping, "true or false");
      settings.Read("positional", type.isPositional, "true or false");
      settings.ReadNumber("volume", type.volume, 0.0, MAX_VOLUME);
      settings.ReadNumber("pitchVariation", type.pitchVariation, 0.0, MAX_PITCH_VARIATION);
      type.maxVoices = static_cast<std::uint32_t>(settings.ReadNumber("maxVoices", 1.0, MAX_VOICES).value_or(type.maxVoices));
      const bool hasDistances = settings.Find("nearUnits") != nullptr || settings.Find("farUnits") != nullptr;
      settings.ReadNumber("nearUnits", type.nearUnits, 0.0, MAX_UNITS);
      settings.ReadNumber("farUnits", type.farUnits, 0.0, MAX_UNITS);
      type.wave = ReadWaveOf(_directory, fileName);
      ReadLoop(settings, type);
      settings.RefuseUnknown();

      if (hasDistances && !type.isPositional)
      {
        throw std::runtime_error("nearUnits and farUnits need \"positional\": true");
      }
      if (type.nearUnits <= 0.0F || type.nearUnits >= type.farUnits)
      {
        throw std::runtime_error("nearUnits must be more than 0 and less than farUnits");
      }
      if (type.isPositional && type.wave.channelCount != 1)
      {
        throw std::runtime_error(std::format("{} is stereo. A positional sound comes from one place, so it must be mono", fileName));
      }
      return type;
    }

  } // namespace

  SoundBank LoadSoundBank(const std::filesystem::path& _filePath, std::span<const std::string_view> _names)
  {
    constexpr double MAX_VOLUME = 4.0;
    const std::string fileName = FileNameOf(_filePath);
    std::string soundName;
    try
    {
      const std::vector<std::byte> bytes = ReadBinaryFile(_filePath);
      const JsonValue file = ParseJson({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
      Settings settings(file);
      SoundBank bank;
      settings.ReadNumber("masterVolume", bank.masterVolume, 0.0, MAX_VOLUME);
      JsonObject sounds;
      settings.Read("sounds", sounds, "an object in { }");
      settings.RefuseUnknown();
      for (const JsonMember& member : sounds)
      {
        if (!std::ranges::contains(_names, std::string_view(member.name)))
        {
          throw std::runtime_error(std::format("the game has no sound called {}", member.name));
        }
      }
      for (const std::string_view name : _names)
      {
        const auto found = std::ranges::find(sounds, name, &JsonMember::name);
        if (found == sounds.end())
        {
          throw std::runtime_error(std::format("the sound {} is missing", name));
        }
        soundName = std::format("{}: ", name);
        bank.sounds.push_back(ReadSoundType(*found, _filePath.parent_path()));
        soundName.clear();
      }
      return bank;
    }
    catch (const std::exception& error)
    {
      throw std::runtime_error(std::format("{}: {}{}", fileName, soundName, error.what()));
    }
  }

} // namespace Neuron
