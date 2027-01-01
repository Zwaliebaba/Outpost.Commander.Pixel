#pragma once

#include "BattleMessages.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Game
{

  /// Tells what the commander and the crew learned, as it happens. It compares one picture with the one before, so nothing needs to be sent
  /// for it and nothing can be lost on the way.
  class GrowthLines
  {
  public:
    enum class Tone : std::uint8_t
    {
      News,
      Skill,
      Experience
    };
    struct Line
    {
      std::string text;
      Tone tone = Tone::News;
      std::optional<Game::Skill> skill = std::nullopt; // That got better.
      float ageSeconds = 0.0F;
    };

    /// Call once per frame.
    void Step(const BattleSnapshot& _state, float _frameSeconds);
    /// The oldest first.
    [[nodiscard]] std::span<const Line> Lines() const noexcept
    {
      return m_lines;
    }
    /// A new level, for a few seconds. Otherwise empty.
    [[nodiscard]] const std::string& Headline() const noexcept
    {
      return m_headline;
    }

  private:
    void Add(std::string _text, Tone _tone, std::optional<Game::Skill> _skill = std::nullopt);

    std::vector<Line> m_lines;
    std::string m_headline;
    float m_headlineSeconds = 0.0F;
    BattleSnapshot m_before;
    bool m_hasBefore = false;
  };

} // namespace Game
