#include "pch.h"

#include "SkillTexts.h"

#include "GameTexts.h"

namespace Game
{

  const SkillText& TextOf(Skill _skill) noexcept
  {
    return TextsInUse().skills[static_cast<std::size_t>(_skill)];
  }

  std::string DescribeDifference(int _raiderLevel, int _level)
  {
    const int above = _raiderLevel - _level;
    if (above == 0)
    {
      return std::string(TextOf(TextId::LevelSame));
    }
    constexpr float HARDLY = 0.1F;
    const TextId below = TeachingFactor(above) <= HARDLY ? TextId::LevelFarBelow : TextId::LevelBelow;
    return Neuron::FillText(TextOf(above > 0 ? TextId::LevelAbove : below), {{"count", std::to_string(std::abs(above))}});
  }

} // namespace Game
