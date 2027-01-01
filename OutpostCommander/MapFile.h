#pragma once

#include "ExploredRegion.h"

#include <filesystem>

/// What the commander flew past, kept for the next time in map.json, beside story.json (ADR-027). Nothing about the file ever stops the game.
class MapFile
{
public:
  /// Reads it. A file that cannot be right is put aside, and the map is dark again.
  MapFile();

  [[nodiscard]] const Game::ExploredRegion& Loaded() const noexcept
  {
    return m_loaded;
  }
  /// Writes it now and then while something changes, because in flight that is all the time. Call once per frame.
  void Keep(const Game::ExploredRegion& _explored, float _frameSeconds);
  /// Writes it at once, at the end of the game or before somebody starts over.
  void Finish(const Game::ExploredRegion& _explored);
  /// Keeps one copy as map-before.json, before somebody starts over. A file in which nothing has happened does not replace it.
  void PutAside() const;

private:
  std::filesystem::path m_path;
  Game::ExploredRegion m_loaded;
  Game::ExploredRegion m_written;
  float m_sinceWrittenSeconds = 0.0F;
};
