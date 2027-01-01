#pragma once

#include "KeyRing.h"

#include <winrt/base.h>

#include <cstdint>
#include <filesystem>
#include <string_view>

/// Who the player is on each server, kept in servers.json. Whoever loses it is somebody else for every server.
///
/// A second game at the same time on the same computer is another player, and a third one as well. Otherwise each of them would push the
/// other off the server. They are the same ones every time, in the order in which they are started.
class KeyFile
{
public:
  /// Reads it. A file that cannot be right is put aside, and a new one begins.
  KeyFile();

  [[nodiscard]] const Game::KeyRing& Ring() const noexcept
  {
    return m_ring;
  }
  /// The secret for a server, on the disk before anybody hears it. If that fails, the player is known there only as long as the game runs.
  [[nodiscard]] Neuron::Digest KeyFor(const Neuron::Digest& _mark, std::string_view _address);

  /// What the game keeps in files belongs to the first one only.
  [[nodiscard]] bool IsFirstGame() const noexcept
  {
    return m_gameNumber == 1;
  }

private:
  winrt::handle m_gameMutex; // As long as it is there, no other game has this number.
  std::uint32_t m_gameNumber = 0;
  std::filesystem::path m_path;
  Game::KeyRing m_ring;
};
