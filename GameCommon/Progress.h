#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Game
{

  /// What the crew gets better at by doing it (Design/05-Levels-and-Skills.md).
  enum class Skill : std::uint8_t
  {
    Cannon,
    Lance,
    Burner,
    Vent,
    Shields,
    Jam
  };
  inline constexpr std::size_t SKILL_COUNT = 6;

  inline constexpr std::uint8_t HIGHEST_LEVEL = 5; // For now. The rules go on above it, and a Raider can be higher.

  struct SkillProgress
  {
    std::uint8_t points = 0;
    float practice = 0.0F; // Towards the next point.

    [[nodiscard]] bool operator==(const SkillProgress&) const = default;
  };

  /// What a commander and the crew have learned. It outlives the ship and the fight.
  struct Progress
  {
    std::uint8_t level = 1;
    float experience = 0.0F; // Towards the next level.
    std::array<SkillProgress, SKILL_COUNT> skills{};

    [[nodiscard]] const SkillProgress& Of(Skill _skill) const noexcept
    {
      return skills[static_cast<std::size_t>(_skill)];
    }
    [[nodiscard]] bool operator==(const Progress&) const = default;
  };

  /// How many points a skill can have at a level. What more practice there is waits for the next level.
  [[nodiscard]] constexpr int SkillLimitAt(int _level) noexcept
  {
    constexpr int POINTS_PER_LEVEL = 5;
    return (_level + 1) * POINTS_PER_LEVEL;
  }

  /// The hull and the damage of a ship or a Raider of this level, compared with level 1.
  [[nodiscard]] constexpr float LevelFactor(int _level) noexcept
  {
    constexpr float MORE_PER_LEVEL = 0.05F;
    return 1.0F + MORE_PER_LEVEL * static_cast<float>(_level - 1);
  }

  /// How much better a skill makes what it is about.
  [[nodiscard]] float SkillFactor(const Progress& _progress, Skill _skill) noexcept;

  /// How much harder it is to damage a Raider that is so many levels above the commander, and how much harder it hits. Below 1 for one that
  /// is below. Without this a level would hardly matter: the strength alone never kept a beginner from winning eight levels up.
  [[nodiscard]] float DifferenceFactor(int _levelsAbove) noexcept;

  /// How much a Raider teaches, by experience and by practice.
  [[nodiscard]] float TeachingFactor(int _levelsAbove) noexcept;

  /// What fills the bar until the next point, and until the next level.
  [[nodiscard]] float PracticeNeeded(int _points) noexcept;
  [[nodiscard]] float ExperienceNeeded(int _level) noexcept;

  void AddPractice(Progress& _progress, Skill _skill, float _practice) noexcept;
  void AddExperience(Progress& _progress, float _experience) noexcept;

  /// Whether somebody can have come this far by the rules. What comes from a file or from another computer may be anything.
  [[nodiscard]] bool IsPossible(const Progress& _progress) noexcept;

} // namespace Game
