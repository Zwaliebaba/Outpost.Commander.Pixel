#include "pch.h"

#include "StoryRecord.h"

#include "Json.h"

#include <format>
#include <stdexcept>

namespace Game
{

using Neuron::JsonMember;
using Neuron::JsonValue;

namespace
{

constexpr std::uint8_t TEXT_VERSION = 1;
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
  std::string text = std::format("{{\n  \"version\": {},\n  \"isPowered\": {},\n  \"caller\": {},\n  \"lineCount\": {},\n  \"words\": {}",
                                 TEXT_VERSION, _story.isPowered ? 1 : 0, static_cast<int>(_story.caller), _story.lineCount, _story.words);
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
    if (NumberOf(whole, "version") != TEXT_VERSION || caller > static_cast<std::uint8_t>(CallerState::WithRenn))
    {
      return std::nullopt;
    }
    Story story;
    story.isPowered = NumberOf(whole, "isPowered") != 0;
    story.caller = static_cast<CallerState>(caller);
    story.lineCount = NumberOf(whole, "lineCount");
    story.words = NumberOf(whole, "words");
    for (std::size_t i = 0; i < PERSON_COUNT; ++i)
    {
      story.asked[i] = NumberOf(whole, ASKED_NAMES[i]);
    }
    return IsPossible(story) ? std::optional{story} : std::nullopt;
  }
  catch (const std::runtime_error&)
  {
    return std::nullopt; // A person may have changed it, or the disk was full.
  }
}

} // namespace Game
