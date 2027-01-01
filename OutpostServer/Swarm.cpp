#include "pch.h"

#include "Swarm.h"

using namespace Game;

Swarm::Swarm(std::string _address, std::uint16_t _port, std::size_t _count)
  : m_address(std::move(_address)),
    m_port(_port),
    m_count(_count),
    m_random(1)
{
}

void Swarm::Listen(Player& _player)
{
  std::vector<std::byte> message;
  while (_player.link->ReceiveSure(message))
  {
    RecordPacket record;
    _player.recordCount += ReadRecord(message, record) ? 1U : 0U;
  }
  SnapshotPacket packet;
  while (_player.link->Receive(message))
  {
    if (!ReadSnapshot(message, packet))
    {
      continue;
    }
    _player.firstTick = _player.pictureCount == 0 ? packet.tick : std::min(_player.firstTick, packet.tick);
    ++_player.pictureCount;
    if (packet.tick <= _player.lastTick || packet.lastCommand > _player.lastNumber)
    {
      continue;
    }
    _player.lastTick = packet.tick;
    const std::size_t unheardCount = std::min<std::size_t>(_player.lastNumber - packet.lastCommand, _player.unheard.size());
    _player.unheard.erase(_player.unheard.begin(), _player.unheard.end() - static_cast<std::ptrdiff_t>(unheardCount));
  }
}

void Swarm::Play(Player& _player)
{
  constexpr std::uint32_t CHANGES_ONCE_IN = TICKS_PER_SECOND / 2;
  constexpr float FAR_UNITS = 400.0F;
  _player.held.pressedAbility = Ability::None;
  _player.held.restart = false;
  if (m_random.Below(CHANGES_ONCE_IN) == 0)
  {
    _player.held.aimPosition = {m_random.Between(-FAR_UNITS, FAR_UNITS), m_random.Between(-FAR_UNITS, FAR_UNITS)};
    _player.held.input.thrust = m_random.Below(4) != 0;
    _player.held.fire = true;
    _player.held.targetIndex = static_cast<std::uint8_t>(m_random.Below(static_cast<std::uint32_t>(RAIDER_COUNT)));
    _player.held.pressedAbility = static_cast<Ability>(m_random.Below(static_cast<std::uint32_t>(ABILITY_COUNT) + 1));
    _player.held.restart = m_random.Below(10) == 0; // It does nothing as long as somebody else is fighting.
  }
  ++_player.lastNumber;
  _player.unheard.push_back(_player.held);
  if (_player.unheard.size() > MAX_COMMANDS_PER_PACKET)
  {
    _player.unheard.erase(_player.unheard.begin());
  }
  if (_player.lastNumber % TICKS_PER_COMMAND_PACKET == 0)
  {
    _player.link->Send(WriteCommands(
      {.firstNumber = _player.lastNumber - static_cast<std::uint32_t>(_player.unheard.size()) + 1, .commands = _player.unheard}));
  }
}

void Swarm::Step()
{
  constexpr std::uint32_t TICKS_BETWEEN_ARRIVALS = 6; // All at once the server would turn most of them away.
  if (m_players.size() < m_count && m_tick % TICKS_BETWEEN_ARRIVALS == 0)
  {
    Player player;
    player.link = Neuron::QuicLink::Connect(m_address, m_port);
    player.link->SendSurely(WriteHello({.isSameVersion = true}));
    m_players.push_back(std::move(player));
  }
  ++m_tick;
  for (Player& player : m_players)
  {
    Listen(player);
    if (player.pictureCount > 0)
    {
      Play(player);
    }
  }
}

std::size_t Swarm::ArrivedCount() const noexcept
{
  return static_cast<std::size_t>(
    std::ranges::count_if(m_players, [](const Player& _player) { return _player.pictureCount > 0 && _player.recordCount > 0; }));
}

float Swarm::HeardPercent() const noexcept
{
  constexpr float WHOLE = 100.0F;
  std::uint64_t sentCount = 0;
  std::uint64_t heardCount = 0;
  for (const Player& player : m_players)
  {
    sentCount += player.pictureCount > 0 ? (player.lastTick - player.firstTick) / TICKS_PER_SNAPSHOT + 1 : 0;
    heardCount += player.pictureCount;
  }
  return sentCount == 0 ? 0.0F : WHOLE * static_cast<float>(heardCount) / static_cast<float>(sentCount);
}
