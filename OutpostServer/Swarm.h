#pragma once

#include "BattleWire.h"
#include "QuicLink.h"
#include "RandomSequence.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/// Simulated players who reach a server over the real network, to measure what it can carry. They fly about, shoot and begin again, and do
/// not play well.
class Swarm
{
public:
  Swarm(std::string _address, std::uint16_t _port, std::size_t _count);

  /// Plays one tick for everybody. They arrive one after the other.
  void Step();

  /// Those that the server has sent a record and a picture.
  [[nodiscard]] std::size_t ArrivedCount() const noexcept;
  /// How many pictures arrived, of a hundred that were sent to those who are there.
  [[nodiscard]] float HeardPercent() const noexcept;

private:
  struct Player
  {
    std::unique_ptr<Neuron::QuicLink> link;
    std::vector<Game::BattleCommand> unheard;
    Game::BattleCommand held;
    std::uint32_t lastNumber = 0;
    std::uint32_t firstTick = 0; // Of the server, in the first picture.
    std::uint32_t lastTick = 0;
    std::uint32_t pictureCount = 0;
    std::uint32_t recordCount = 0;
  };

  static void Listen(Player& _player);
  void Play(Player& _player);

  std::string m_address;
  std::uint16_t m_port;
  std::size_t m_count;
  Neuron::RandomSequence m_random;
  std::uint32_t m_tick = 0;
  std::vector<Player> m_players;
};
