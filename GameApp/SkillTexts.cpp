#include "pch.h"

#include "SkillTexts.h"

#include <format>

namespace Game
{

  const SkillText& TextOf(Skill _skill) noexcept
  {
    static constexpr std::array<SkillText, SKILL_COUNT> TEXTS{{
      {"Cannon", "Renn", "Damage of the cannon", "A hit. More on a Raider that lies open"},
      {"Lance", "Renn", "Damage of the lance", "Fire it with all three aim points"},
      {"Burner", "Renn", "Damage of the burner", "On a Raider that does not burn yet, 3 times each"},
      {"Vent", "Ines", "Shield for your heat", "Hot, but before you overheat, 3 times a Raider"},
      {"Shields", "Ines", "How much the shield holds", "Being hit, 10 times by each Raider"},
      {"Jam", "Suri", "How long the Raider lies open", "An attack that you stop, 3 times a Raider"},
    }};
    return TEXTS[static_cast<std::size_t>(_skill)];
  }

  std::string DescribeDifference(int _raiderLevel, int _level)
  {
    const int above = _raiderLevel - _level;
    if (above == 0)
    {
      return "Your level";
    }
    const float teaching = TeachingFactor(above);
    constexpr float HARDLY = 0.1F;
    std::string_view lesson = teaching > 1.0F ? "teaches more" : "teaches less";
    lesson = teaching <= HARDLY ? "teaches nearly nothing" : lesson;
    return std::format("{} {} you, {}", std::abs(above), above > 0 ? "above" : "below", lesson);
  }

} // namespace Game
