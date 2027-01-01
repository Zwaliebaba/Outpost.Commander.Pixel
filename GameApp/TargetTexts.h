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
  };

  /// Nothing when nothing is selected.
  [[nodiscard]] std::optional<TargetText> DescribeSelected(const BattleSnapshot& _state, const Selection& _selection,
                                                           bool _isAttacking = false);

  /// What Renn says when the commander has just learned how this kind fights.
  [[nodiscard]] std::string_view AdviceAgainst(RaiderKind _kind) noexcept;

} // namespace Game
