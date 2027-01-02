#include "pch.h"

#include "BattleServer.h"

#include "Solids.h"

using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr std::size_t MAX_WAITING_COMMANDS = 240;                      // Two seconds. Nobody who plays along gets there.
    constexpr std::size_t SPARE_COMMANDS = 3;                              // Kept for the packet that comes a little late.
    constexpr std::size_t MAX_WAITING_REQUESTS = 4;                        // About the account. Everybody waits for the answer.
    constexpr std::uint32_t TICKS_BETWEEN_REQUESTS = TICKS_PER_SECOND / 4; // Checking a signature costs a part of a tick.

    /// What somebody has who is new here. If that is not possible, they have nothing.
    StoredCommander BroughtBy(const Hello& _hello)
    {
      const bool isPossible = IsPossible(_hello.progress) && IsPossible(_hello.belongings) && IsPossible(_hello.story);
      return isPossible ? StoredCommander{.record = {.progress = _hello.progress, .belongings = _hello.belongings}, .story = _hello.story}
                        : StoredCommander{};
    }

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

  BattleServer::BattleServer(Scenario _scenario, const Sector& _sector, CommanderArchive* _archive, const Digest& _mark)
    : m_scenario(_scenario),
      m_sector(_sector),
      m_battle(_scenario, std::nullopt, Battle::ROUND_LEVELS, _sector),
      m_rocks(MarkOf(BuildSolids(BuildRockField()))),
      m_archive(_archive),
      m_desk(_archive, _mark)
  {
  }

  void BattleServer::Add(std::unique_ptr<Link> _link)
  {
    constexpr std::size_t MAX_VISITORS = 32; // More at once are not players.
    if (m_visitors.size() < MAX_VISITORS)
    {
      m_visitors.push_back({.link = std::move(_link)});
    }
  }

  bool BattleServer::HasRoom() const noexcept
  {
    const auto comingCount =
      std::ranges::count_if(m_visitors, [](const Visitor& _visitor) { return !_visitor.isRefused && !_visitor.isAtDesk; });
    return m_seats.size() + static_cast<std::size_t>(comingCount) < MAX_COMMANDERS;
  }

  void BattleServer::Welcome(std::unique_ptr<Link> _link, std::size_t _index, const Hello& _hello, const Digest& _id,
                             const Digest& _computer)
  {
    _link->SendSurely(WriteAnswer({.answer = Answer::Welcome, .rocks = m_rocks}));
    Seat seat;
    seat.link = std::move(_link);
    seat.index = _index;
    seat.id = _id;
    seat.account.computer = _computer;
    // Whoever is in the archive is what the archive says. What others bring counted once, when they made their passkey.
    const StoredCommander commander = m_archive != nullptr ? m_archive->Find(_id).value_or(StoredCommander{}) : BroughtBy(_hello);
    m_battle.Introduce(_index, commander.record.progress, commander.record.belongings, commander.story);
    Keep(seat);
    m_seats.push_back(std::move(seat));
  }

  void BattleServer::SayElsewhere(Seat& _seat, const Digest& _computer)
  {
    if (_seat.account.computer != _computer && _seat.link->IsOpen())
    {
      _seat.link->SendSurely(WriteAnswer({.answer = Answer::Elsewhere, .rocks = m_rocks}));
      m_leaving.push_back({.link = std::move(_seat.link), .isRefused = true});
    }
  }

  void BattleServer::TakeOver(Seat& _seat, std::unique_ptr<Link> _link, const Digest& _computer)
  {
    SayElsewhere(_seat, _computer);
    _link->SendSurely(WriteAnswer({.answer = Answer::Welcome, .rocks = m_rocks}));
    Seat seat; // A new client counts from the start.
    seat.link = std::move(_link);
    seat.index = _seat.index;
    seat.id = _seat.id;
    seat.account.computer = _computer;
    _seat = std::move(seat);
  }

  void BattleServer::Keep(Seat& _seat)
  {
    _seat.keptTick = m_tick;
    if (m_archive != nullptr)
    {
      const BattleSnapshot now = m_battle.Snapshot(_seat.index);
      m_archive->Keep(_seat.id, {.record = {.progress = now.ship.progress, .belongings = OwnedIn(now)}, .story = now.story});
    }
  }

  void BattleServer::KeepAll()
  {
    std::ranges::for_each(m_seats, [this](Seat& _seat) { Keep(_seat); });
  }

  bool BattleServer::IsLeft(Seat& _seat)
  {
    constexpr std::uint32_t STAYS_TICKS = 10 * TICKS_PER_SECOND;
    if (_seat.link->IsOpen())
    {
      return false;
    }
    if (_seat.awayTicks++ < STAYS_TICKS && m_archive != nullptr && m_battle.IsInDanger(_seat.index))
    {
      return false;
    }
    Keep(_seat);
    m_battle.Leave(_seat.index);
    return true;
  }

  void BattleServer::ForgetRoundIfEmpty()
  {
    if (m_seats.empty())
    {
      m_battle = Battle(m_scenario, std::nullopt, Battle::ROUND_LEVELS, m_sector);
    }
  }

  void BattleServer::ServeAtDesk(Visitor& _visitor)
  {
    std::vector<std::byte> message;
    AccountRequest request;
    while (_visitor.link->ReceiveSure(message))
    {
      if (ReadAccountRequest(message, request) && _visitor.requests.size() < MAX_WAITING_REQUESTS)
      {
        _visitor.requests.push_back(std::move(request));
        request = {};
        _visitor.waitedTicks = 0;
      }
    }
    if (m_tick % TICKS_BETWEEN_REQUESTS == 0)
    {
      // Who they are can change with every answer.
      AnswerNextRequest(*_visitor.link, m_archive->CommanderOf(_visitor.account.computer), _visitor.account, _visitor.requests);
    }
  }

  bool BattleServer::IsStillVisiting(Visitor& _visitor)
  {
    constexpr std::uint32_t LONGEST_DESK_TICKS = 600 * TICKS_PER_SECOND; // To read, to think of a name, and to find the phone.
    constexpr std::uint32_t LONGEST_SILENCE_TICKS = 10 * TICKS_PER_SECOND;
    constexpr std::uint32_t GOODBYE_TICKS = 3 * TICKS_PER_SECOND; // Closing at once would throw the answer away.
    ++_visitor.waitedTicks;
    const std::uint32_t patienceTicks = _visitor.isAtDesk ? LONGEST_DESK_TICKS : LONGEST_SILENCE_TICKS;
    if (!_visitor.link->IsOpen() || _visitor.waitedTicks > (_visitor.isRefused ? GOODBYE_TICKS : patienceTicks))
    {
      return false;
    }
    if (_visitor.isAtDesk)
    {
      ServeAtDesk(_visitor);
      return true;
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
    Digest id{};
    Digest computer{};
    if (hello.isSameVersion && m_archive != nullptr)
    {
      if (hello.key == Digest{})
      {
        return false; // No game forgets its key.
      }
      computer = HashOf(hello.key);
      id = m_archive->CommanderOf(computer);
      if (!m_desk.IsSignedIn(id, computer))
      {
        _visitor.link->SendSurely(WriteAnswer({.answer = Answer::NeedsPasskey, .rocks = m_rocks}));
        _visitor.account = {.computer = computer, .brought = BroughtBy(hello)};
        _visitor.isAtDesk = true;
        _visitor.waitedTicks = 0;
        return true;
      }
      m_desk.NoteArrival(id);
      const auto seat = std::ranges::find(m_seats, id, &Seat::id);
      if (hello.startsOver)
      {
        if (seat != m_seats.end())
        {
          SayElsewhere(*seat, computer);
          m_battle.Leave(seat->index);
          m_seats.erase(seat);
          ForgetRoundIfEmpty();
        }
        m_archive->StartOver(id);
      }
      else if (seat != m_seats.end())
      {
        TakeOver(*seat, std::move(_visitor.link), computer);
        return false;
      }
    }
    const std::optional<std::size_t> index = hello.isSameVersion ? m_battle.Join() : std::nullopt;
    if (index.has_value())
    {
      Welcome(std::move(_visitor.link), *index, hello, id, computer);
      return false;
    }
    ++m_refusedCount;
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
      AccountRequest request;
      if (ReadAccountRequest(message, request) && _seat.requests.size() < MAX_WAITING_REQUESTS)
      {
        _seat.requests.push_back(std::move(request));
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

  void BattleServer::AnswerNextRequest(Link& _link, const Digest& _commander, AccountVisit& _visit,
                                       std::vector<AccountRequest>& _requests) const
  {
    if (!_requests.empty())
    {
      _link.SendSurely(WriteAccountReply(m_desk.Answer(_commander, _visit, _requests.front(), m_tick)));
      _requests.erase(_requests.begin());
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
    constexpr std::uint32_t TICKS_BETWEEN_SAVES = 10 * TICKS_PER_SECOND;   // What matters is saved at once. This is for practice.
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
    if (isNew || m_tick - _seat.keptTick >= TICKS_BETWEEN_SAVES)
    {
      Keep(_seat);
    }
    _seat.link->Send(WriteSnapshot({.tick = m_tick, .lastCommand = _seat.lastPlayed, .recordNumber = record.number, .snapshot = snapshot}));
  }

  void BattleServer::Step()
  {
    if (std::erase_if(m_seats, [this](Seat& _seat) { return IsLeft(_seat); }) > 0)
    {
      ForgetRoundIfEmpty();
    }
    std::erase_if(m_visitors, [this](Visitor& _visitor) { return !IsStillVisiting(_visitor); });
    std::erase_if(m_leaving, [this](Visitor& _visitor) { return !IsStillVisiting(_visitor); });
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
      if (m_tick % TICKS_BETWEEN_REQUESTS == 0)
      {
        AnswerNextRequest(*seat.link, seat.id, seat.account, seat.requests);
      }
      if (!seat.link->IsOpen())
      {
        continue; // Nobody is at the keys. The ship stops.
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
