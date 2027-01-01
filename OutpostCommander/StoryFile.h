#pragma once

#include "Story.h"

#include <filesystem>

/// How far the commander is in the story, kept for the next time in story.json, beside commander.json (ADR-017). Nothing about the file
/// ever stops the game.
class StoryFile
{
public:
  /// Reads it. A file that cannot be right is put aside, and the story begins again.
  StoryFile();

  [[nodiscard]] const Game::Story& Loaded() const noexcept
  {
    return m_loaded;
  }
  [[nodiscard]] bool IsStartingOver() const noexcept
  {
    return m_isStartingOver;
  }
  /// Writes it when something has changed. Call as often as you like.
  void Keep(const Game::Story& _story);
  /// Keeps one copy as story-before.json, before somebody starts over. A file in which nothing has happened does not replace it.
  void PutAside() const;

private:
  std::filesystem::path m_path;
  Game::Story m_loaded;
  Game::Story m_written;
  bool m_isStartingOver = false;
};
