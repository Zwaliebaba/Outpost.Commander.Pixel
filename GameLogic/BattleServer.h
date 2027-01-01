#pragma once

#include "Battle.h"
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
    explicit BattleServer(Scenario _scenario = Scenario::Salvage, const Sector& _sector = {});

    /// Lets somebody in. When the fight is full the connection is closed.
    void Add(std::unique_ptr<Neuron::Link> _link);
    /// Plays one tick.
    void Step();

    [[nodiscard]] std::size_t CommanderCount() const noexcept
    {
      return m_seats.size();
    }
    [[nodiscard]] bool IsFull() const noexcept
    {
      return m_seats.size() >= MAX_COMMANDERS;
    }

  private:
    /// One commander and what they sent.
    struct Seat
    {
      std::unique_ptr<Neuron::Link> link;
      std::size_t index = 0;              // In the fight.
      std::vector<BattleCommand> waiting; // One is played each tick.
      std::uint32_t lastArrived = 0;
      std::uint32_t lastPlayed = 0;
      bool isIntroduced = false; // Said how far they have come. Only once, and only before they play.
      BattleCommand held;        // Goes on when nothing arrives in time.
      std::size_t fewestWaiting = 0;
    };

    void Listen(Seat& _seat);
    [[nodiscard]] static BattleCommand NextCommand(Seat& _seat);
    static void ShortenQueue(Seat& _seat);

    Scenario m_scenario;
    Sector m_sector;
    Battle m_battle;
    std::vector<Seat> m_seats;
    std::uint32_t m_tick = 0;
  };

} // namespace Game
