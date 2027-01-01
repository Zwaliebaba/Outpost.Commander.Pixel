#pragma once

#include "BattleMessages.h"
#include "Selection.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Game
{

  /// What the window about the selected thing says. Nothing in it is a guess: what the commander does not know is not there.
  struct TargetText
  {
    enum class Tone : std::uint8_t
    {
      Plain,
      Quiet, // What to press, and what is not known.
      Good,
      Danger
    };
    struct Line
    {
      std::string text;
      Tone tone = Tone::Plain;
    };

    std::string title;
    std::vector<Line> lines;
    std::optional<float> hullFraction = std::nullopt;
    std::optional<float> lookFraction = std::nullopt; // How far the closer look is.
    Odds odds = Odds::Unknown;
    std::size_t oddsLine = 0;                       // Which of the lines says the odds, when they are known.
    std::optional<bool> isSeeingYou = std::nullopt; // Of a Raider in sight. Drawn as an eye, open or struck out.
  };

  /// Nothing when nothing is selected.
  [[nodiscard]] std::optional<TargetText> DescribeSelected(const BattleSnapshot& _state, const Selection& _selection,
                                                           bool _isAttacking = false);

  /// What the player reads about a kind of Raider. Only the name of an unknown one is there.
  struct RaiderText
  {
    std::string_view name;
    std::string_view attack; // What it prepares.
    std::string_view weakness;
    std::string_view advice; // What Renn says when the commander has just learned how this kind fights.
    std::string_view destroyed;
  };
  [[nodiscard]] const RaiderText& TextOf(RaiderKind _kind) noexcept;

} // namespace Game
