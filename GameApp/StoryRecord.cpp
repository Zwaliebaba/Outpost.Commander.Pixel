#include "pch.h"

#include "StoryRecord.h"

#include "Debug.h"
#include "Json.h"

#include <format>
#include <stdexcept>

namespace Game
{

  using Neuron::JsonMember;
  using Neuron::JsonValue;

  namespace
  {

    constexpr std::uint8_t TEXT_VERSION = 7;            // With the courier.
    constexpr std::uint8_t VERSION_WITHOUT_TRAIL = 5;   // The story ended with the first evening.
    constexpr std::uint8_t VERSION_WITHOUT_LOG = 4;     // Nobody could read what Commander Halden wrote.
    constexpr std::uint8_t VERSION_WITHOUT_COUNT = 3;   // The first Raider left the caller.
    constexpr std::uint8_t VERSION_WITHOUT_PARTS = 2;   // Nobody could have given any yet.
    constexpr std::uint8_t VERSION_WITHOUT_BREAKER = 1; // The generator was all it took, so whoever started it keeps the light.
    constexpr std::array<std::string_view, PERSON_COUNT> ASKED_NAMES{"askedInes", "askedRenn", "askedSuri", "askedMarrow"};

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
    return text + "\n}\n";
  }

  std::optional<Story> ReadStoryText(std::string_view _text)
  {
    try
    {
      const JsonValue whole = Neuron::ParseJson(_text);
      const std::uint8_t caller = NumberOf(whole, "caller");
      const std::uint8_t version = NumberOf(whole, "version");
      if (version < VERSION_WITHOUT_BREAKER || version > TEXT_VERSION || caller > static_cast<std::uint8_t>(CallerState::WithRenn))
      {
        return std::nullopt;
      }
      Story story;
      if (version == VERSION_WITHOUT_BREAKER)
      {
        story.power = NumberOf(whole, "isPowered") != 0 ? Power::Full : Power::Dark;
      }
      else
      {
        story.power = static_cast<Power>(NumberOf(whole, "power"));
      }
      story.caller = static_cast<CallerState>(caller);
      story.isCallerShared = version > VERSION_WITHOUT_PARTS && NumberOf(whole, "isCallerShared") != 0;
      if (version > VERSION_WITHOUT_COUNT)
      {
        story.raiderCount = NumberOf(whole, "raiderCount");
      }
      else
      {
        story.raiderCount = story.caller >= CallerState::Aboard ? MOST_RAIDERS : std::uint8_t{0};
      }
      story.hasReadLog = version > VERSION_WITHOUT_LOG ? NumberOf(whole, "hasReadLog") != 0 : story.IsGiven();
      story.trail = version > VERSION_WITHOUT_TRAIL ? static_cast<Trail>(NumberOf(whole, "trail")) : Trail::None;
      story.lineCount = NumberOf(whole, "lineCount");
      story.words = NumberOf(whole, "words");
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        story.asked[i] = NumberOf(whole, ASKED_NAMES[i]);
      }
      return IsPossible(story) ? std::optional{story} : std::nullopt;
    }
    catch (const std::runtime_error& error)
    {
      Neuron::DebugTrace("story.json cannot be read: {}\n", error.what());
      return std::nullopt; // A person may have changed it, or the disk was full.
    }
  }

} // namespace Game
