#pragma once

#include "BattleMessages.h"
#include "RockField.h"
#include "Secret.h"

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
    std::uint32_t tick = 0;         // Of the server. An older snapshot can arrive after a newer one.
    std::uint32_t lastCommand = 0;  // The number of the last command that is in this snapshot.
    std::uint32_t recordNumber = 0; // Of the record that belongs to it. Without that one it is not whole.
    BattleSnapshot snapshot;
  };

  // What follows travels surely: once, in order, and apart from the pictures (Design/ADR/ADR-029-reliable-stream.md).

  /// The first thing that a client says: who it is. How far its commander has come, what they own, and what they know counts only for a
  /// server that does not know them yet.
  struct Hello
  {
    bool isSameVersion = false; // If not, nothing else of it can be read.
    Neuron::Digest key{};       // The secret of this commander on this server. Never to be written down by the server.
    bool startsOver = false;    // As a new commander, and the one with this key is no more.
    Progress progress{};
    Belongings belongings{};
    Story story{};
  };

  enum class Answer : std::uint8_t
  {
    None, // Not yet.
    Welcome,
    Full,
    OtherVersion,
    Elsewhere,   // Later, after a welcome: the same commander plays on another computer now.
    NeedsPasskey // This computer is signed in to no account. It can make one or sign in now, and has to say hello again after that.
  };

  /// Enough to notice that client and server fly between different rocks. Not every last bit, because x64 and ARM64 round differently.
  struct RockMark
  {
    std::uint8_t count = 0;
    DirectX::XMFLOAT2 sum{}; // Of all places.
  };
  [[nodiscard]] RockMark MarkOf(std::span<const Rock> _rocks) noexcept;
  [[nodiscard]] bool AreSame(const RockMark& _a, const RockMark& _b) noexcept;

  /// What the server says to a hello.
  struct AnswerPacket
  {
    Answer answer = Answer::None;
    RockMark rocks;
  };

  /// Something that a commander does to what they own or to the story. It may not get lost, and it may not happen twice.
  struct Deed
  {
    std::uint32_t command = 0; // In which one it was pressed. It is done with that one or later, and never before.
    std::uint8_t changedFind = NO_FIND;
    StoryCommand story;
  };
  [[nodiscard]] bool HasDeed(const BattleCommand& _command) noexcept;

  /// What belongs to the commander and not to the moment. It is sent when it changes, and a picture leaves it out.
  struct RecordPacket
  {
    std::uint32_t number = 0; // Goes up whenever anything but the practice changes.
    Progress progress{};
    FindList finds{};
    std::uint8_t hangarVisits = 0;
    Parts locker;
    Parts storedParts;
    Story story{};
  };
  [[nodiscard]] RecordPacket RecordOf(const BattleSnapshot& _snapshot, std::uint32_t _number);
  /// Makes a picture whole again.
  void PutInto(BattleSnapshot& _snapshot, const RecordPacket& _record) noexcept;
  /// What the commander has at home and on the ship. What floats or is in the hold is not theirs yet.
  [[nodiscard]] Belongings OwnedIn(const BattleSnapshot& _snapshot) noexcept;
  /// Whether a picture may be shown with either of them. Experience and practice change with every hit, and nothing depends on them.
  [[nodiscard]] bool AreSameButForPractice(const RecordPacket& _a, const RecordPacket& _b) noexcept;
  [[nodiscard]] bool HaveSamePractice(const RecordPacket& _a, const RecordPacket& _b) noexcept;

  /// Structures to bytes and back. Reading returns false for anything that is not exactly a message of this version, and leaves the
  /// packet in no particular state.

  /// A hello and an answer are understood as such by every version, now and later. So two that do not match can say so.
  [[nodiscard]] std::vector<std::byte> WriteHello(const Hello& _hello);
  [[nodiscard]] bool ReadHello(std::span<const std::byte> _bytes, Hello& _hello);
  [[nodiscard]] std::vector<std::byte> WriteAnswer(const AnswerPacket& _packet);
  [[nodiscard]] bool ReadAnswer(std::span<const std::byte> _bytes, AnswerPacket& _packet);

  [[nodiscard]] std::vector<std::byte> WriteDeed(const Deed& _deed);
  [[nodiscard]] bool ReadDeed(std::span<const std::byte> _bytes, Deed& _deed);
  [[nodiscard]] std::vector<std::byte> WriteRecord(const RecordPacket& _packet);
  [[nodiscard]] bool ReadRecord(std::span<const std::byte> _bytes, RecordPacket& _packet);

  /// Without the deed, if there is one. That travels surely.
  [[nodiscard]] std::vector<std::byte> WriteCommands(const CommandPacket& _packet);
  [[nodiscard]] bool ReadCommands(std::span<const std::byte> _bytes, CommandPacket& _packet);

  /// Never longer than one packet may be. When a fight is too full, the oldest flashes are left out first and then the shots of
  /// commanders, but never a mark and hardly ever a shot of a Raider.
  /// It leaves out what is in the record.
  [[nodiscard]] std::vector<std::byte> WriteSnapshot(const SnapshotPacket& _packet);
  [[nodiscard]] bool ReadSnapshot(std::span<const std::byte> _bytes, SnapshotPacket& _packet);

} // namespace Game
