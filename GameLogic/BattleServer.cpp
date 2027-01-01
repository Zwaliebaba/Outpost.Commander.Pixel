#include "pch.h"

#include "BattleServer.h"

#include "BattleWire.h"

namespace Game
{

  namespace
  {

    constexpr std::size_t MAX_WAITING_COMMANDS = 240; // Two seconds. Nobody who plays along gets there.
    constexpr std::size_t SPARE_COMMANDS = 3;         // Kept for the packet that comes a little late.

    /// What was pressed once must not be done twice when a command is played again.
    void ForgetPresses(BattleCommand& _command) noexcept
    {
      _command.burst = false;
      _command.drop = false;
      _command.restart = false;
      _command.pressedAbility = Ability::None;
      _command.changedFind = NO_FIND;
      _command.callsRaider = false;
      _command.story = {};
    }

  } // namespace

  BattleServer::BattleServer(Scenario _scenario, const Sector& _sector)
    : m_scenario(_scenario),
      m_sector(_sector),
      m_battle(_scenario, std::nullopt, Battle::ROUND_LEVELS, _sector)
  {
  }

  void BattleServer::Add(std::unique_ptr<Neuron::Link> _link)
  {
    const std::optional<std::size_t> index = m_battle.Join();
    if (index.has_value())
    {
      Seat seat;
      seat.link = std::move(_link);
      seat.index = *index;
      m_seats.push_back(std::move(seat));
    }
  }

  void BattleServer::Listen(Seat& _seat)
  {
    std::vector<std::byte> message;
    CommandPacket packet;
    while (_seat.link->Receive(message))
    {
      Progress progress;
      Belongings belongings;
      Story story;
      if (!_seat.isIntroduced && _seat.lastArrived == 0 && ReadIntroduction(message, progress, belongings, story))
      {
        _seat.isIntroduced = true;
        if (IsPossible(progress) && IsPossible(belongings) && IsPossible(story)) // Otherwise they go on as a new commander.
        {
          m_battle.Introduce(_seat.index, progress, belongings, story);
        }
        continue;
      }
      if (!ReadCommands(message, packet))
      {
        continue;
      }
      for (std::size_t i = 0; i < packet.commands.size(); ++i)
      {
        // Most of them came before. A gap stays a gap: those commands are lost.
        const std::uint32_t number = packet.firstNumber + static_cast<std::uint32_t>(i);
        if (number > _seat.lastArrived && _seat.waiting.size() < MAX_WAITING_COMMANDS)
        {
          _seat.lastArrived = number;
          _seat.waiting.push_back(packet.commands[i]);
        }
      }
    }
  }

  BattleCommand BattleServer::NextCommand(Seat& _seat)
  {
    _seat.fewestWaiting = std::min(_seat.fewestWaiting, _seat.waiting.size());
    if (_seat.waiting.empty())
    {
      // Late or lost. The ship goes on as it went, and what arrives afterwards waits one tick longer, so the next delay does no harm.
      ForgetPresses(_seat.held);
      return _seat.held;
    }
    _seat.held = _seat.waiting.front();
    _seat.waiting.erase(_seat.waiting.begin());
    _seat.lastPlayed = _seat.lastArrived - static_cast<std::uint32_t>(_seat.waiting.size());
    return _seat.held;
  }

  void BattleServer::ShortenQueue(Seat& _seat)
  {
    // When there were always more waiting than needed, all of them only make the answer slower. Some are left out, but not what they pressed.
    // After a hitch there are many, so it goes by halves.
    const std::size_t extraCount = _seat.fewestWaiting > SPARE_COMMANDS ? _seat.fewestWaiting - SPARE_COMMANDS : 0;
    for (std::size_t i = 0; i < (extraCount + 1) / 2; ++i)
    {
      const BattleCommand skipped = _seat.waiting.front();
      _seat.waiting.erase(_seat.waiting.begin());
      BattleCommand& next = _seat.waiting.front();
      next.burst = next.burst || skipped.burst;
      next.drop = next.drop || skipped.drop;
      next.restart = next.restart || skipped.restart;
      next.fire = next.fire || skipped.fire;
      next.callsRaider = next.callsRaider || skipped.callsRaider;
      next.story = next.story.action != StoryAction::None ? next.story : skipped.story;
      next.pressedAbility = next.pressedAbility != Ability::None ? next.pressedAbility : skipped.pressedAbility;
      next.changedFind = next.changedFind != NO_FIND ? next.changedFind : skipped.changedFind;
    }
    _seat.fewestWaiting = _seat.waiting.size();
  }

  void BattleServer::Step()
  {
    const std::size_t leftCount = std::erase_if(m_seats,
                                                [this](const Seat& _seat)
                                                {
                                                  if (_seat.link->IsOpen())
                                                  {
                                                    return false;
                                                  }
                                                  m_battle.Leave(_seat.index);
                                                  return true;
                                                });
    if (leftCount > 0 && m_seats.empty())
    {
      // A server goes on when the last one leaves. Who comes next must not find the Raiders and the round of somebody else.
      m_battle = Battle(m_scenario, std::nullopt, Battle::ROUND_LEVELS, m_sector);
    }
    ++m_tick;
    std::array<BattleCommand, MAX_COMMANDERS> commands{};
    for (Seat& seat : m_seats)
    {
      constexpr std::uint32_t TICKS_BETWEEN_LOOKS = TICKS_PER_SECOND / 4;
      Listen(seat);
      if (m_tick % TICKS_BETWEEN_LOOKS == 0)
      {
        ShortenQueue(seat);
      }
      commands[seat.index] = NextCommand(seat);
    }
    m_battle.Step(commands);
    if (m_tick % TICKS_PER_SNAPSHOT == 0)
    {
      for (Seat& seat : m_seats)
      {
        seat.link->Send(WriteSnapshot(
          {.tick = m_tick, .lastCommand = seat.lastPlayed, .isIntroduced = seat.isIntroduced, .snapshot = m_battle.Snapshot(seat.index)}));
      }
    }
  }

} // namespace Game
