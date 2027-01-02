#pragma once

#include "AccountDesk.h"
#include "Battle.h"
#include "BattleWire.h"
#include "CommanderArchive.h"
#include "Link.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace Game
{

  /// Listens to the clients, plays the fight in ticks, and tells each commander what they may know.
  class BattleServer
  {
  public:
    /// Without an archive it remembers nobody, and everybody is who they say they are. With one, only whoever has a passkey plays. The archive must live longer than the server. The
    /// mark is the one that the clients know this server by, and passkeys are for it alone.
    explicit BattleServer(Scenario _scenario = Scenario::Salvage, const Sector& _sector = {}, CommanderArchive* _archive = nullptr,
                          const Neuron::Digest& _mark = {});

    /// For somebody who just connected. They get a place as soon as they have said who they are, or hear why not.
    void Add(std::unique_ptr<Neuron::Link> _link);
    /// Plays one tick.
    void Step();
    /// Hands everybody who is here to the archive, because the server stops.
    void KeepAll();

    [[nodiscard]] std::size_t CommanderCount() const noexcept
    {
      return m_seats.size();
    }
    /// Whether everybody who is at the door already could get a place, and one more.
    [[nodiscard]] bool HasRoom() const noexcept;
    /// How many have heard that there is no place for them.
    [[nodiscard]] std::size_t RefusedCount() const noexcept
    {
      return m_refusedCount;
    }

  private:
    /// Somebody who has no place yet, or who was told that there is none for them.
    struct Visitor
    {
      std::unique_ptr<Neuron::Link> link;
      std::uint32_t waitedTicks = 0;
      bool isRefused = false;
      bool isAtDesk = false; // Makes an account or signs in. After that they come back as somebody who is known.
      AccountVisit account{};
      std::vector<AccountRequest> requests{};
    };

    /// One commander and what they sent.
    struct Seat
    {
      std::unique_ptr<Neuron::Link> link;
      std::size_t index = 0;              // In the fight.
      std::vector<BattleCommand> waiting; // One is played each tick.
      std::uint32_t lastArrived = 0;
      std::uint32_t lastPlayed = 0;
      BattleCommand held; // Goes on when nothing arrives in time.
      std::size_t fewestWaiting = 0;
      std::vector<Deed> deeds;    // Not done yet.
      RecordPacket record;        // As it was sent last.
      std::uint32_t sentTick = 0; // That was then.
      Neuron::Digest id{};        // In the archive.
      std::uint32_t keptTick = 0; // When the archive got it last.
      std::uint32_t awayTicks = 0;
      AccountVisit account{};
      std::vector<AccountRequest> requests{}; // Not answered yet.
    };

    /// Hears who is at the door, and gives them a place or an answer. Returns whether they are still there.
    [[nodiscard]] bool IsStillVisiting(Visitor& _visitor);
    /// For somebody without a passkey here. They have no ship and take no place.
    void ServeAtDesk(Visitor& _visitor);
    void Welcome(std::unique_ptr<Neuron::Link> _link, std::size_t _index, const Hello& _hello, const Neuron::Digest& _id,
                 const Neuron::Digest& _computer);
    /// Whoever had the seat on another computer hears why it is gone. Otherwise that one would come back at once, and throw out the new one.
    void SayElsewhere(Seat& _seat, const Neuron::Digest& _computer);
    /// The same commander again, while their ship is still here. They go on with it, and whoever had it before is out.
    void TakeOver(Seat& _seat, std::unique_ptr<Neuron::Link> _link, const Neuron::Digest& _computer);
    /// A seat of somebody who is gone. In danger the ship stays for a while, and can be lost.
    [[nodiscard]] bool IsLeft(Seat& _seat);
    /// A server goes on when the last one leaves. Who comes next must not find the Raiders and the round of somebody else.
    void ForgetRoundIfEmpty();
    void Keep(Seat& _seat);
    void Tell(Seat& _seat);
    void Listen(Seat& _seat);
    void AnswerNextRequest(Neuron::Link& _link, const Neuron::Digest& _commander, AccountVisit& _visit,
                           std::vector<AccountRequest>& _requests) const;
    [[nodiscard]] static BattleCommand NextCommand(Seat& _seat);
    static void ShortenQueue(Seat& _seat);
    static void DoNextDeed(Seat& _seat, BattleCommand& _command);

    Scenario m_scenario;
    Sector m_sector;
    Battle m_battle;
    RockMark m_rocks;
    std::vector<Visitor> m_visitors;
    std::vector<Visitor> m_leaving; // They have heard why, and are let go a moment later.
    std::vector<Seat> m_seats;
    std::uint32_t m_tick = 0;
    CommanderArchive* m_archive;
    AccountDesk m_desk;
    std::size_t m_refusedCount = 0;
  };

} // namespace Game
