#include "pch.h"

#include "ProgressText.h"

#include "Json.h"
#include "SkillTexts.h"

#include <format>
#include <stdexcept>

namespace Game
{

using Neuron::JsonMember;
using Neuron::JsonValue;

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

const JsonValue& ObjectOf(const JsonValue& _object, std::string_view _name)
{
  if (const auto* members = _object.As<std::vector<JsonMember>>())
  {
    const auto member = std::ranges::find(*members, _name, &JsonMember::name);
    if (member != members->end())
    {
      return member->value;
    }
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

} // namespace

std::string WriteProgressText(const Progress& _progress)
{
  std::string text = std::format("{{\n  \"version\": {},\n  \"level\": {},\n  \"experience\": {},\n  \"skills\": {{", TEXT_VERSION,
                                 _progress.level, _progress.experience);
  for (std::size_t i = 0; i < SKILL_COUNT; ++i)
  {
    const SkillProgress& skill = _progress.skills[i];
    text += std::format("{}\n    \"{}\": {{ \"points\": {}, \"practice\": {} }}", i == 0 ? "" : ",", TextOf(static_cast<Skill>(i)).name,
                        skill.points, skill.practice);
  }
  return text + "\n  }\n}\n";
}

std::optional<Progress> ReadProgressText(std::string_view _text)
{
  try
  {
    const JsonValue whole = Neuron::ParseJson(_text);
    if (NumberOf(whole, "version") != TEXT_VERSION)
    {
      return std::nullopt;
    }
    Progress progress;
    progress.level = WholeNumberOf(whole, "level");
    progress.experience = static_cast<float>(NumberOf(whole, "experience"));
    const JsonValue& skills = ObjectOf(whole, "skills");
    for (std::size_t i = 0; i < SKILL_COUNT; ++i)
    {
      const JsonValue& skill = ObjectOf(skills, TextOf(static_cast<Skill>(i)).name);
      progress.skills[i] = {.points = WholeNumberOf(skill, "points"), .practice = static_cast<float>(NumberOf(skill, "practice"))};
    }
    return IsPossible(progress) ? std::optional{progress} : std::nullopt;
  }
  catch (const std::runtime_error&)
  {
    return std::nullopt; // A person may have changed it, or the disk was full.
  }
}

} // namespace Game
