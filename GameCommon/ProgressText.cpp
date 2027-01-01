#include "pch.h"

#include "ProgressText.h"

#include "Debug.h"
#include "Json.h"

#include <format>
#include <stdexcept>

using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr double TEXT_VERSION = 1.0;

    /// The number of this name in an object. Throws when it is not there.
    double NumberOf(const JsonValue& _object, std::string_view _name)
    {
      if (const auto* members = _object.As<std::vector<JsonMember>>())
      {
        const auto member = std::ranges::find(*members, _name, &JsonMember::name);
        if (member != members->end() && member->value.As<double>() != nullptr)
        {
          return *member->value.As<double>();
        }
      }
      throw std::runtime_error(std::format("The number {} is missing.", _name));
    }

    /// Null when it is not there.
    const JsonValue* FindIn(const JsonValue& _object, std::string_view _name) noexcept
    {
      if (const auto* members = _object.As<std::vector<JsonMember>>())
      {
        const auto member = std::ranges::find(*members, _name, &JsonMember::name);
        return member != members->end() ? &member->value : nullptr;
      }
      return nullptr;
    }

    const JsonValue& ObjectOf(const JsonValue& _object, std::string_view _name)
    {
      if (const JsonValue* value = FindIn(_object, _name))
      {
        return *value;
      }
      throw std::runtime_error(std::format("{} is missing.", _name));
    }

    /// Throws when it is not a whole number from 0 to 255.
    std::uint8_t WholeNumberOf(const JsonValue& _object, std::string_view _name)
    {
      const double value = NumberOf(_object, _name);
      if (value < 0.0 || value > std::numeric_limits<std::uint8_t>::max() || value != std::floor(value))
      {
        throw std::runtime_error(std::format("{} is not possible.", _name));
      }
      return static_cast<std::uint8_t>(value);
    }

    constexpr std::array<std::string_view, PART_COUNT> PART_NAMES{"coil", "servo", "lens"};
    constexpr std::string_view STORED = "in storage";
    constexpr std::string_view FITTED = "on the ship";

    /// Throws when it says something that is neither. A find without a line is not there yet.
    Belongings BelongingsOf(const JsonValue& _finds)
    {
      Belongings belongings;
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const auto kind = static_cast<FindKind>(i);
        const JsonValue* value = FindIn(_finds, RecordNameOf(kind));
        if (value == nullptr)
        {
          continue;
        }
        const std::string* place = value->As<std::string>();
        if (place == nullptr || (*place != STORED && *place != FITTED))
        {
          throw std::runtime_error(std::format("The place of {} is not possible.", RecordNameOf(kind)));
        }
        (*place == STORED ? belongings.stored : belongings.fitted).Add(kind);
      }
      return belongings;
    }

  } // namespace

  std::string_view RecordNameOf(Skill _skill) noexcept
  {
    constexpr std::array<std::string_view, SKILL_COUNT> NAMES{"Cannon", "Lance", "Burner", "Vent", "Shields", "Jam"};
    return NAMES[static_cast<std::size_t>(_skill)];
  }

  std::string_view RecordNameOf(FindKind _kind) noexcept
  {
    constexpr std::array<std::string_view, FIND_COUNT> NAMES{"Focused scanner", "Prow plate",  "Short cannon", "Heat radiator",
                                                             "Deep shield",     "Afterburner", "Heat store"};
    return NAMES[static_cast<std::size_t>(_kind)];
  }

  std::string WriteCommanderText(const CommanderRecord& _record)
  {
    const Progress& progress = _record.progress;
    std::string text = std::format("{{\n  \"version\": {},\n  \"level\": {},\n  \"experience\": {},\n  \"skills\": {{", TEXT_VERSION,
                                   progress.level, progress.experience);
    for (std::size_t i = 0; i < SKILL_COUNT; ++i)
    {
      const SkillProgress& skill = progress.skills[i];
      text += std::format("{}\n    \"{}\": {{ \"points\": {}, \"practice\": {} }}", i == 0 ? "" : ",", RecordNameOf(static_cast<Skill>(i)),
                          skill.points, skill.practice);
    }
    text += "\n  },\n  \"finds\": {";
    std::string_view separator;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const auto kind = static_cast<FindKind>(i);
      if (_record.belongings.stored.Has(kind) || _record.belongings.fitted.Has(kind))
      {
        text += std::format("{}\n    \"{}\": \"{}\"", separator, RecordNameOf(kind), _record.belongings.fitted.Has(kind) ? FITTED : STORED);
        separator = ",";
      }
    }
    text += "\n  },\n  \"parts\": {";
    separator = {};
    for (std::size_t i = 0; i < PART_COUNT; ++i)
    {
      const auto kind = static_cast<PartKind>(i);
      text += std::format("{}\n    \"{}\": {}", separator, PART_NAMES[i], _record.belongings.parts.Of(kind));
      separator = ",";
    }
    return text + "\n  }\n}\n";
  }

  std::optional<CommanderRecord> ReadCommander(const JsonValue& _whole)
  {
    try
    {
      if (NumberOf(_whole, "version") != TEXT_VERSION)
      {
        return std::nullopt;
      }
      CommanderRecord record;
      Progress& progress = record.progress;
      progress.level = WholeNumberOf(_whole, "level");
      progress.experience = static_cast<float>(NumberOf(_whole, "experience"));
      const JsonValue& skills = ObjectOf(_whole, "skills");
      for (std::size_t i = 0; i < SKILL_COUNT; ++i)
      {
        const JsonValue& skill = ObjectOf(skills, RecordNameOf(static_cast<Skill>(i)));
        progress.skills[i] = {.points = WholeNumberOf(skill, "points"), .practice = static_cast<float>(NumberOf(skill, "practice"))};
      }
      if (const JsonValue* finds = FindIn(_whole, "finds"))
      {
        record.belongings = BelongingsOf(*finds);
      }
      if (const JsonValue* parts = FindIn(_whole, "parts")) // Whoever played before there were any has none.
      {
        for (std::size_t i = 0; i < PART_COUNT; ++i)
        {
          record.belongings.parts.counts[i] = WholeNumberOf(*parts, PART_NAMES[i]);
        }
      }
      return IsPossible(progress) && IsPossible(record.belongings) ? std::optional{record} : std::nullopt;
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("A commander cannot be read: {}\n", error.what());
      return std::nullopt; // A person may have changed it, or the disk was full.
    }
  }

  std::optional<CommanderRecord> ReadCommanderText(std::string_view _text)
  {
    try
    {
      return ReadCommander(ParseJson(_text));
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("commander.json is no JSON: {}\n", error.what());
      return std::nullopt;
    }
  }

} // namespace Game
