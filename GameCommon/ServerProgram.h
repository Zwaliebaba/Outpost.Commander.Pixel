#pragma once

#include <string_view>

namespace Game
{

  // What the two programs have agreed on, apart from their messages (Design/ADR/ADR-030-own-server.md).

  /// Tells the server that it belongs to a game. It then stops as soon as its standard input ends, and that also happens when the game
  /// crashes or is stopped by a debugger.
  inline constexpr std::string_view FOR_GAME_OPTION = "--for-game";

  /// The line that the server writes once the game can join.
  inline constexpr std::string_view SERVER_READY = "READY";

  /// How the server ends when this computer has one already.
  inline constexpr int SERVER_RUNS_ALREADY = 3;

  /// Where both programs keep their files, in the documents of whoever plays. The server has a folder of its own in it.
  inline constexpr std::wstring_view GAME_FOLDER = L"OutpostCommander";

} // namespace Game
