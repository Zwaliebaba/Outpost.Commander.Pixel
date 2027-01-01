#pragma once

#include "ProgressText.h"

#include <filesystem>

/// What the commander and the crew have learned, and what they own, kept for the next time beside the log (ADR-016). Nothing about the file ever stops the
/// game.
class CommanderFile
{
public:
  /// Reads it. A file that cannot be right is put aside, and a new commander begins.
  CommanderFile();

  [[nodiscard]] const Game::CommanderRecord& Loaded() const noexcept
  {
    return m_loaded;
  }
  [[nodiscard]] bool IsStartingOver() const noexcept
  {
    return m_isStartingOver;
  }
  /// Writes it when there is a new point or new experience, or when a find
  /// has another place. Call as often as you like.
  void Keep(const Game::CommanderRecord& _record);
  /// At the end of the game: also the practice that is not a point yet.
  void Finish(const Game::CommanderRecord& _record);
  /// Keeps one copy as commander-before.json, before somebody starts over. A file in which nothing has happened does not replace it.
  void PutAside() const;

private:
  void Write(const Game::CommanderRecord& _record);

  std::filesystem::path m_path;
  Game::CommanderRecord m_loaded;
  Game::CommanderRecord m_written;
  bool m_isStartingOver = false;
};
