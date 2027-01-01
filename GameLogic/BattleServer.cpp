#include "pch.h"

#include "BattleServer.h"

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
      _command.callsRaider = false;
    }

  } // namespace

  BattleServer::BattleServer(Scenario _scenario, const Sector& _sector)
    : m_scenario(_scenario),
      m_sector(_sector),
      m_battle(_scenario, std::nullopt, Battle::ROUND_LEVELS, _sector),
      m_rocks(MarkOf(BuildRockField()))
  {
  }

  void BattleServer::Add(std::unique_ptr<Neuron::Link> _link)
  {
    constexpr std::size_t MAX_VISITORS = 32; // More at once are not players.
    if (m_visitors.size() < MAX_VISITORS)
    {
      m_visitors.push_back({.link = std::move(_link)});
    }
  }

  bool BattleServer::HasRoom() const noexcept
  {
    const auto comingCount = std::ranges::count(m_visitors, false, &Visitor::isRefused);
    return m_seats.size() + static_cast<std::size_t>(comingCount) < MAX_COMMANDERS;
  }

  void BattleServer::Welcome(std::unique_ptr<Neuron::Link> _link, std::size_t _index, const Hello& _hello)
  {
    _link->SendSurely(WriteAnswer({.answer = Answer::Welcome, .rocks = m_rocks}));
    Seat seat;
    seat.link = std::move(_link);
    seat.index = _index;
    if (IsPossible(_hello.progress) && IsPossible(_hello.belongings) && IsPossible(_hello.story)) // Otherwise they are a new commander.
    {
      m_battle.Introduce(seat.index, _hello.progress, _hello.belongings, _hello.story);
    }
    m_seats.push_back(std::move(seat));
  }

  bool BattleServer::IsStillVisiting(Visitor& _visitor)
  {
    constexpr std::uint32_t LONGEST_SILENCE_TICKS = 10 * TICKS_PER_SECOND;
    constexpr std::uint32_t GOODBYE_TICKS = 3 * TICKS_PER_SECOND; // Closing at once would throw the answer away.
    ++_visitor.waitedTicks;
    if (!_visitor.link->IsOpen() || _visitor.waitedTicks > (_visitor.isRefused ? GOODBYE_TICKS : LONGEST_SILENCE_TICKS))
    {
      return false;
    }
    std::vector<std::byte> message;
    if (_visitor.isRefused || !_visitor.link->ReceiveSure(message))
    {
      return true;
    }
    Hello hello;
    if (!ReadHello(message, hello))
    {
      return false;
    }
    const std::optional<std::size_t> index = hello.isSameVersion ? m_battle.Join() : std::nullopt;
    if (index.has_value())
    {
      Welcome(std::move(_visitor.link), *index, hello);
      return false;
    }
    _visitor.link->SendSurely(WriteAnswer({.answer = hello.isSameVersion ? Answer::Full : Answer::OtherVersion, .rocks = m_rocks}));
    _visitor.isRefused = true;
    _visitor.waitedTicks = 0;
    return true;
  }

  void BattleServer::Listen(Seat& _seat)
  {
    constexpr std::size_t MAX_WAITING_DEEDS = 64; // Nobody presses that much ahead.
    std::vector<std::byte> message;
    while (_seat.link->ReceiveSure(message))
    {
      Deed deed;
      if (ReadDeed(message, deed) && _seat.deeds.size() < MAX_WAITING_DEEDS)
      {
        _seat.deeds.push_back(deed);
      }
    }
    CommandPacket packet;
    while (_seat.link->Receive(message))
    {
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
      next.pressedAbility = next.pressedAbility != Ability::None ? next.pressedAbility : skipped.pressedAbility;
    }
    _seat.fewestWaiting = _seat.waiting.size();
  }

  void BattleServer::DoNextDeed(Seat& _seat, BattleCommand& _command)
  {
    if (!_seat.deeds.empty() && _seat.deeds.front().command <= _seat.lastPlayed)
    {
      _command.changedFind = _seat.deeds.front().changedFind;
      _command.story = _seat.deeds.front().story;
      _seat.deeds.erase(_seat.deeds.begin());
    }
  }

  void BattleServer::Tell(Seat& _seat)
  {
    constexpr std::uint32_t TICKS_BETWEEN_PRACTICE = TICKS_PER_SECOND / 2; // Every hit changes it, and it is only looked at.
    const BattleSnapshot snapshot = m_battle.Snapshot(_seat.index);
    RecordPacket record = RecordOf(snapshot, _seat.record.number);
    const bool isNew = record.number == 0 || !AreSameButForPractice(record, _seat.record);
    if (isNew || (m_tick - _seat.sentTick >= TICKS_BETWEEN_PRACTICE && !HaveSamePractice(record, _seat.record)))
    {
      record.number += isNew ? 1U : 0U;
      _seat.link->SendSurely(WriteRecord(record));
      _seat.record = record;
      _seat.sentTick = m_tick;
    }
    _seat.link->Send(WriteSnapshot({.tick = m_tick, .lastCommand = _seat.lastPlayed, .recordNumber = record.number, .snapshot = snapshot}));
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
    std::erase_if(m_visitors, [this](Visitor& _visitor) { return !IsStillVisiting(_visitor); });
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
      DoNextDeed(seat, commands[seat.index]);
    }
    m_battle.Step(commands);
    if (m_tick % TICKS_PER_SNAPSHOT == 0)
    {
      for (Seat& seat : m_seats)
      {
        Tell(seat);
      }
    }
  }

} // namespace Game
