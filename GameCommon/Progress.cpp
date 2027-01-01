#include "pch.h"

#include "Progress.h"

namespace Game
{

  float SkillFactor(const Progress& _progress, Skill _skill) noexcept
  {
    constexpr float MORE_PER_POINT = 0.01F;
    return 1.0F + MORE_PER_POINT * static_cast<float>(_progress.Of(_skill).points);
  }

  float DifferenceFactor(int _levelsAbove) noexcept
  {
    constexpr float FACTOR_PER_LEVEL = 1.1F;
    constexpr int MOST_LEVELS = 10;
    return std::pow(FACTOR_PER_LEVEL, static_cast<float>(std::clamp(_levelsAbove, -MOST_LEVELS, MOST_LEVELS)));
  }

  float TeachingFactor(int _levelsAbove) noexcept
  {
    struct Step
    {
      int fromLevelsAbove;
      float factor;
    };
    constexpr std::array<Step, 5> STEPS{{{3, 1.5F}, {1, 1.2F}, {0, 1.0F}, {-2, 0.8F}, {-4, 0.5F}}};
    constexpr float FAR_BELOW = 0.1F;
    const auto step = std::ranges::find_if(STEPS, [_levelsAbove](const Step& _step) { return _levelsAbove >= _step.fromLevelsAbove; });
    return step != STEPS.end() ? step->factor : FAR_BELOW;
  }

  float PracticeNeeded(int _points) noexcept
  {
    constexpr float FIRST = 50.0F;
    constexpr float MORE_PER_POINT = 2.0F;
    return FIRST + MORE_PER_POINT * static_cast<float>(_points);
  }

  float ExperienceNeeded(int _level) noexcept
  {
    constexpr float FIRST = 900.0F;
    constexpr float MORE_PER_LEVEL = 210.0F;
    return FIRST + MORE_PER_LEVEL * static_cast<float>(_level);
  }

  void AddPractice(Progress& _progress, Skill _skill, float _practice) noexcept
  {
    SkillProgress& skill = _progress.skills[static_cast<std::size_t>(_skill)];
    const int limit = SkillLimitAt(_progress.level);
    skill.practice += _practice;
    while (skill.points < limit && skill.practice >= PracticeNeeded(skill.points))
    {
      skill.practice -= PracticeNeeded(skill.points);
      ++skill.points;
    }
    skill.practice = skill.points < limit ? skill.practice : 0.0F; // Nothing is saved up for the next level.
  }

  void AddExperience(Progress& _progress, float _experience) noexcept
  {
    _progress.experience += _experience;
    while (_progress.level < HIGHEST_LEVEL && _progress.experience >= ExperienceNeeded(_progress.level))
    {
      _progress.experience -= ExperienceNeeded(_progress.level);
      ++_progress.level;
    }
    _progress.experience = _progress.level < HIGHEST_LEVEL ? _progress.experience : 0.0F;
  }

  bool IsPossible(const Progress& _progress) noexcept
  {
    // Written so that a number that is none fails too.
    const auto isPartOf = [](float _value, float _whole) { return _value >= 0.0F && _value < _whole; };
    const int limit = SkillLimitAt(_progress.level);
    return _progress.level >= 1 && _progress.level <= HIGHEST_LEVEL && isPartOf(_progress.experience, ExperienceNeeded(_progress.level)) &&
           std::ranges::all_of(_progress.skills, [&](const SkillProgress& _skill)
                               { return _skill.points <= limit && isPartOf(_skill.practice, PracticeNeeded(_skill.points)); });
  }

} // namespace Game
