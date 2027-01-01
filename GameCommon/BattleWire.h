#pragma once

#include "BattleMessages.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Game
{

  /// Where a server listens, over UDP. Below 49152, where Windows hands ports out and sets whole blocks of them aside.
  inline constexpr std::uint16_t SERVER_PORT = 27437;

  /// How often each side speaks, in ticks. Both add little delay next to that of the connection itself.
  inline constexpr std::uint32_t TICKS_PER_COMMAND_PACKET = 2;
  inline constexpr std::uint32_t TICKS_PER_SNAPSHOT = 3;

  inline constexpr std::size_t MAX_COMMANDS_PER_PACKET = 64;

  /// The newest commands of one client, one for each tick. Those the server has not confirmed are sent again every time, so a lost packet
  /// costs nothing as long as the next one arrives.
  struct CommandPacket
  {
    std::uint32_t firstNumber = 0; // Of the first command. The others follow it without a gap.
    std::vector<BattleCommand> commands;
  };

  struct SnapshotPacket
  {
    std::uint32_t tick = 0;        // Of the server. An older snapshot can arrive after a newer one.
    std::uint32_t lastCommand = 0; // The number of the last command that is in this snapshot.
    bool isIntroduced = false;     // The server knows who this is. Before that, what the snapshot says about their progress is not theirs.
    BattleSnapshot snapshot;
  };

  /// Structures to bytes and back. Reading returns false for anything that is not exactly a message of this version, and leaves the
  /// packet in no particular state.
  /// The first thing that a client says: how far its commander has come, what they own, and what they know. It says so until a snapshot tells
  /// that the server heard it.
  [[nodiscard]] std::vector<std::byte> WriteIntroduction(const Progress& _progress, const Belongings& _belongings, const Story& _story);
  [[nodiscard]] bool ReadIntroduction(std::span<const std::byte> _bytes, Progress& _progress, Belongings& _belongings, Story& _story);

  [[nodiscard]] std::vector<std::byte> WriteCommands(const CommandPacket& _packet);
  [[nodiscard]] bool ReadCommands(std::span<const std::byte> _bytes, CommandPacket& _packet);

  /// Never longer than one packet may be. When a fight is too full, the oldest flashes are left out first and then the shots of
  /// commanders, but never a mark and hardly ever a shot of a Raider.
  [[nodiscard]] std::vector<std::byte> WriteSnapshot(const SnapshotPacket& _packet);
  [[nodiscard]] bool ReadSnapshot(std::span<const std::byte> _bytes, SnapshotPacket& _packet);

} // namespace Game
