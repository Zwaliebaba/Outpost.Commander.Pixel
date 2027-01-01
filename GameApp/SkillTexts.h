#pragma once

#include "Progress.h"

#include <string>
#include <string_view>

namespace Game
{

  /// What the screen of the crew says about a skill.
  struct SkillText
  {
    std::string_view name;
    std::string_view person;
    std::string_view gain;     // What gets better.
    std::string_view practice; // What counts as practice.
  };

  [[nodiscard]] const SkillText& TextOf(Skill _skill) noexcept;

  /// How the level of a Raider compares, such as "3 above you, teaches more".
  [[nodiscard]] std::string DescribeDifference(int _raiderLevel, int _level);

} // namespace Game
