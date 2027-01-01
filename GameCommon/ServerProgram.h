#pragma once

#include <string_view>

namespace Game
{

  // What the game and the server program that it starts for itself have agreed on (Design/ADR/ADR-030-own-server.md).

  /// Tells the server that it belongs to a game. It then stops as soon as its standard input ends, and that also happens when the game
  /// crashes or is stopped by a debugger.
  inline constexpr std::string_view FOR_GAME_OPTION = "--for-game";

  /// The line that the server writes once the game can join.
  inline constexpr std::string_view SERVER_READY = "READY";

  /// How the server ends when this computer has one already.
  inline constexpr int SERVER_RUNS_ALREADY = 3;

} // namespace Game
