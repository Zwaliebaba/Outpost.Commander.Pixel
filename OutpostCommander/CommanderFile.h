#pragma once

#include "Progress.h"

#include <filesystem>

/// What the commander and the crew have learned, kept for the next time beside the log (ADR-016). Nothing about the file ever stops the
/// game.
class CommanderFile
{
public:
  /// Reads it. A file that cannot be right is put aside, and a new commander begins.
  CommanderFile();

  [[nodiscard]] const Game::Progress& Loaded() const noexcept
  {
    return m_loaded;
  }
  [[nodiscard]] bool IsStartingOver() const noexcept
  {
    return m_isStartingOver;
  }
  /// Writes it when there is a new point or new experience. Call as often as you like.
  void Keep(const Game::Progress& _progress);
  /// At the end of the game: also the practice that is not a point yet.
  void Finish(const Game::Progress& _progress);

private:
  void Write(const Game::Progress& _progress);

  std::filesystem::path m_path;
  Game::Progress m_loaded;
  Game::Progress m_written;
  bool m_isStartingOver = false;
};
