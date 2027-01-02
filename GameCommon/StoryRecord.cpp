#include "pch.h"

#include "StoryRecord.h"

#include "Debug.h"
#include "Json.h"

#include <format>
#include <stdexcept>

using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr std::uint8_t TEXT_VERSION = 9;            // With the wall around the key.
    constexpr std::uint8_t VERSION_WITHOUT_WALL = 8;    // Nothing was between the Warren and the key.
    constexpr std::uint8_t VERSION_WITHOUT_SHIP = 7;    // Nothing stood in the hangar yet.
    constexpr std::uint8_t VERSION_WITHOUT_TRAIL = 5;   // The story ended with the first evening.
    constexpr std::uint8_t VERSION_WITHOUT_LOG = 4;     // Nobody could read what Commander Halden wrote.
    constexpr std::uint8_t VERSION_WITHOUT_COUNT = 3;   // The first Raider left the caller.
    constexpr std::uint8_t VERSION_WITHOUT_PARTS = 2;   // Nobody could have given any yet.
    constexpr std::uint8_t VERSION_WITHOUT_BREAKER = 1; // The generator was all it took, so whoever started it keeps the light.
    constexpr std::array<std::string_view, PERSON_COUNT> ASKED_NAMES{"askedInes", "askedRenn", "askedSuri", "askedMarrow"};
    constexpr std::array<std::string_view, RAM_SECTION_COUNT> SECTION_NAMES{"hasRamFuel", "hasRamEngine", "hasRamCooling", "hasRamEyes"};

    /// Whoever had the key before there was a wall is past it.
    Trail TrailWithWall(std::uint8_t _number, std::uint8_t _version) noexcept
    {
      constexpr int NEW_COUNT = static_cast<int>(Trail::WallBroken) - static_cast<int>(Trail::WarrenSeen);
      const bool isPast = _version <= VERSION_WITHOUT_WALL && _number > static_cast<std::uint8_t>(Trail::WarrenSeen);
      return static_cast<Trail>(std::min(_number + (isPast ? NEW_COUNT : 0), static_cast<int>(std::numeric_limits<std::uint8_t>::max())));
    }

    /// Throws when it is not there, or when it is not a whole number from 0 to 255.
    std::uint8_t NumberOf(const JsonValue& _object, std::string_view _name)
    {
      if (const auto* members = _object.As<std::vector<JsonMember>>())
      {
        const auto member = std::ranges::find(*members, _name, &JsonMember::name);
        const double* value = member != members->end() ? member->value.As<double>() : nullptr;
        if (value != nullptr && *value >= 0.0 && *value <= std::numeric_limits<std::uint8_t>::max() && *value == std::floor(*value))
        {
          return static_cast<std::uint8_t>(*value);
        }
      }
      throw std::runtime_error(std::format("The number {} is missing or not possible.", _name));
    }

  } // namespace

  std::string WriteStoryText(const Story& _story)
  {
    std::string text = std::format("{{\n  \"version\": {},\n  \"power\": {},\n  \"caller\": {},\n  \"lineCount\": {},\n  \"words\": {},\n  "
                                   "\"isCallerShared\": {},\n  \"raiderCount\": {},\n  \"hasReadLog\": {},\n  \"trail\": {}",
                                   TEXT_VERSION, static_cast<int>(_story.power), static_cast<int>(_story.caller), _story.lineCount,
                                   _story.words, static_cast<int>(_story.isCallerShared), _story.raiderCount,
                                   static_cast<int>(_story.hasReadLog), static_cast<int>(_story.trail));
    for (std::size_t i = 0; i < PERSON_COUNT; ++i)
    {
      text += std::format(",\n  \"{}\": {}", ASKED_NAMES[i], _story.asked[i]);
    }
    const SecondShip& ship = _story.secondShip;
    text += std::format(",\n  \"isRamLookedAt\": {},\n  \"isIceAboard\": {},\n  \"hasChosenShip\": {},\n  \"flownShip\": {}",
                        static_cast<int>(ship.isLookedAt), static_cast<int>(ship.isIceAboard), static_cast<int>(ship.hasChosen),
                        static_cast<int>(ship.flown));
    for (std::size_t i = 0; i < RAM_SECTION_COUNT; ++i)
    {
      text += std::format(",\n  \"{}\": {}", SECTION_NAMES[i], static_cast<int>(ship.isDone[i]));
    }
    return text + "\n}\n";
  }

  std::optional<Story> ReadStory(const JsonValue& _whole)
  {
    try
    {
      const std::uint8_t caller = NumberOf(_whole, "caller");
      const std::uint8_t version = NumberOf(_whole, "version");
      if (version < VERSION_WITHOUT_BREAKER || version > TEXT_VERSION || caller > static_cast<std::uint8_t>(CallerState::WithRenn))
      {
        return std::nullopt;
      }
      Story story;
      if (version == VERSION_WITHOUT_BREAKER)
      {
        story.power = NumberOf(_whole, "isPowered") != 0 ? Power::Full : Power::Dark;
      }
      else
      {
        story.power = static_cast<Power>(NumberOf(_whole, "power"));
      }
      story.caller = static_cast<CallerState>(caller);
      story.isCallerShared = version > VERSION_WITHOUT_PARTS && NumberOf(_whole, "isCallerShared") != 0;
      if (version > VERSION_WITHOUT_COUNT)
      {
        story.raiderCount = NumberOf(_whole, "raiderCount");
      }
      else
      {
        story.raiderCount = story.caller >= CallerState::Aboard ? MOST_RAIDERS : std::uint8_t{0};
      }
      story.hasReadLog = version > VERSION_WITHOUT_LOG ? NumberOf(_whole, "hasReadLog") != 0 : story.IsGiven();
      story.trail = version > VERSION_WITHOUT_TRAIL ? TrailWithWall(NumberOf(_whole, "trail"), version) : Trail::None;
      story.lineCount = NumberOf(_whole, "lineCount");
      story.words = NumberOf(_whole, "words");
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        story.asked[i] = NumberOf(_whole, ASKED_NAMES[i]);
      }
      if (version > VERSION_WITHOUT_SHIP)
      {
        story.secondShip.isLookedAt = NumberOf(_whole, "isRamLookedAt") != 0;
        story.secondShip.isIceAboard = NumberOf(_whole, "isIceAboard") != 0;
        story.secondShip.hasChosen = NumberOf(_whole, "hasChosenShip") != 0;
        story.secondShip.flown = static_cast<OwnShip>(NumberOf(_whole, "flownShip"));
        for (std::size_t i = 0; i < RAM_SECTION_COUNT; ++i)
        {
          story.secondShip.isDone[i] = NumberOf(_whole, SECTION_NAMES[i]) != 0;
        }
      }
      return IsPossible(story) ? std::optional{story} : std::nullopt;
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("A story cannot be read: {}\n", error.what());
      return std::nullopt; // A person may have changed it, or the disk was full.
    }
  }

  std::optional<Story> ReadStoryText(std::string_view _text)
  {
    try
    {
      return ReadStory(ParseJson(_text));
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("story.json is no JSON: {}\n", error.what());
      return std::nullopt;
    }
  }

} // namespace Game
