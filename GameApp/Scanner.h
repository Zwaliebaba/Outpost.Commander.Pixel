#pragma once

#include "BattleMessages.h"
#include "RockField.h"
#include "ScreenArea.h"

#include <span>

namespace Game
{

  class GameCanvas;

  /// In the lower right corner, beside the box of Ines.
  inline constexpr Neuron::ScreenArea SCANNER_AREA{{540, 304}, {92, 46}};
  /// In all directions. About twice as far as the picture shows.
  inline constexpr float SCANNER_REACH_UNITS = 680.0F;

  /// During the first evening it waits until there is something to find on it.
  [[nodiscard]] bool ShowsScanner(const BattleSnapshot& _state, bool _isLed) noexcept;

  /// The ship in the middle, and around it what the server has told this commander already: nothing that is hidden elsewhere shows here.
  /// Each kind has a shape of its own, so that nothing depends on the color alone.
  void AddScanner(GameCanvas& _canvas, const BattleSnapshot& _state, std::span<const Rock> _rocks);

} // namespace Game
