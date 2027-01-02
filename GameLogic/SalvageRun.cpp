#include "pch.h"

#include "SalvageRun.h"

#include "Obstacles.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    // Starting values, meant to be changed while playing.
    constexpr float TAKE_SECONDS = 2.5F;
    constexpr float RECOGNIZED_UNITS = 230.0F; // About as far as the screen shows.
    constexpr float STARTLED_SECONDS = 0.5F;   // After a hit the cable starts over.

  } // namespace

  SalvageRun::SalvageRun(const Belongings& _belongings) noexcept
  {
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const auto kind = static_cast<FindKind>(i);
      if (_belongings.stored.Has(kind) || _belongings.fitted.Has(kind))
      {
        m_finds[i].state = _belongings.fitted.Has(kind) ? FindState::Fitted : FindState::Stored;
      }
    }
  }

  void SalvageRun::LookForWreck(const CombatShip& _ship, std::span<const Rock> _rocks) noexcept
  {
    const XMVECTOR here = XMLoadFloat2(&_ship.flight.position);
    for (std::size_t i = 0; i < WRECK_FIND_COUNT; ++i)
    {
      const XMVECTOR there = XMLoadFloat2(&FIND_PLACES[i]);
      const bool isNear = XMVectorGetX(XMVector2Length(XMVectorSubtract(there, here))) < RECOGNIZED_UNITS;
      if (m_finds[i].state == FindState::Unknown && isNear && FindRockBetween(here, there, _rocks) == nullptr)
      {
        m_finds[i] = {.state = FindState::Floating, .position = FIND_PLACES[i]};
      }
    }
  }

  void SalvageRun::DropLast(const XMFLOAT2& _place) noexcept
  {
    const std::size_t last = LastTaken(m_finds);
    if (last < FIND_COUNT)
    {
      m_finds[last] = {.state = FindState::Floating, .position = _place};
    }
  }

  void SalvageRun::Unload() noexcept
  {
    if (CountIn(m_finds, FindState::Carried) == 0)
    {
      return;
    }
    for (Find& find : m_finds)
    {
      if (find.state == FindState::Carried)
      {
        find = {.state = FindState::Stored};
      }
    }
    ++m_hangarVisits;
  }

  void SalvageRun::Change(FindKind _kind) noexcept
  {
    Find& find = m_finds[static_cast<std::size_t>(_kind)];
    if (find.state == FindState::Fitted)
    {
      find.state = FindState::Stored;
    }
    else if (find.state == FindState::Stored)
    {
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const bool isInTheWay = m_finds[i].state == FindState::Fitted && FitPlaceOf(static_cast<FindKind>(i)) == FitPlaceOf(_kind);
        m_finds[i].state = isInTheWay ? FindState::Stored : m_finds[i].state;
      }
      find.state = FindState::Fitted;
    }
  }

  bool SalvageRun::Work(float _seconds) noexcept
  {
    m_workFraction += TICK_SECONDS / _seconds;
    if (m_workFraction < 1.0F)
    {
      return false;
    }
    m_workFraction = 0.0F;
    return true;
  }

  void SalvageRun::Load(CombatShip& _ship) const noexcept
  {
    _ship.holdCount = CountIn(m_finds, FindState::Carried);
    _ship.fitted = _ship.kind == OwnShip::Wren ? BelongingsIn(m_finds).fitted : FindSet{}; // They were made for the Wren, and stay on it.
  }

  bool SalvageRun::OwnsAny() const noexcept
  {
    return std::ranges::any_of(m_finds,
                               [](const Find& _find) { return _find.state == FindState::Stored || _find.state == FindState::Fitted; });
  }

  bool SalvageRun::HasMoreInWreck() const noexcept
  {
    for (std::size_t i = 0; i < WRECK_FIND_COUNT; ++i)
    {
      const bool isOutside = m_finds[i].state == FindState::Unknown || m_finds[i].state == FindState::Floating;
      if (isOutside && !m_taken.Has(static_cast<FindKind>(i)))
      {
        return true;
      }
    }
    return false;
  }

  SalvageEvent SalvageRun::Step(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _rocks, bool _isWreckOpen) noexcept
  {
    LookForWreck(_ship, _rocks);
    SalvageEvent event = SalvageEvent::None;
    if (_command.drop)
    {
      DropLast(_ship.flight.position);
    }
    const float speed = XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.flight.velocity)));
    const bool isWorking = _command.work && speed < WORK_SPEED_UNITS_PER_SECOND && _ship.sinceHurtSeconds > STARTLED_SECONDS;
    const std::size_t inReach = FindInReach(_ship.flight, m_finds);
    // In front of the station the crew goes inside first.
    const bool isLoose = inReach < FIND_COUNT && (_isWreckOpen || !IsInWreck(m_finds[inReach], inReach));
    if (isWorking && !IsAtDock(_ship.flight) && isLoose && CountIn(m_finds, FindState::Carried) < HOLD_SIZE)
    {
      if (Work(TAKE_SECONDS))
      {
        const std::size_t last = LastTaken(m_finds);
        const auto order = static_cast<std::uint8_t>(last < FIND_COUNT ? m_finds[last].holdOrder + 1 : 0);
        m_finds[inReach] = {.state = FindState::Carried, .holdOrder = order};
        const auto kind = static_cast<FindKind>(inReach);
        event = m_taken.Has(kind) || inReach >= WRECK_FIND_COUNT ? SalvageEvent::None : SalvageEvent::TakenFromWreck;
        m_taken.Add(kind);
      }
    }
    else
    {
      m_workFraction = 0.0F;
    }
    Load(_ship);
    return event;
  }

  void SalvageRun::FindInStores() noexcept
  {
    Find& find = m_finds[static_cast<std::size_t>(FindKind::HeatStore)];
    if (find.state == FindState::Unknown)
    {
      find.state = FindState::Stored;
      ++m_hangarVisits;
    }
  }

  void SalvageRun::LetGo() noexcept
  {
    m_workFraction = 0.0F;
  }

  void SalvageRun::StepInHangar(CombatShip& _ship, const BattleCommand& _command) noexcept
  {
    m_workFraction = 0.0F;
    Unload();
    if (_command.changedFind < FIND_COUNT)
    {
      Change(static_cast<FindKind>(_command.changedFind));
    }
    Load(_ship);
  }

  void SalvageRun::LoseShip(const XMFLOAT2& _place, const FindSet& _fitted) noexcept
  {
    // In a ring, or nobody could tell them apart. No rock is so near that the cable cannot reach them all.
    constexpr float ASIDE_UNITS = 24.0F;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      if (m_finds[i].state == FindState::Carried || _fitted.Has(static_cast<FindKind>(i)))
      {
        const float angle = XM_2PI * static_cast<float>(i) / static_cast<float>(FIND_COUNT);
        m_finds[i] = {.state = FindState::Floating,
                      .position = {_place.x + std::cos(angle) * ASIDE_UNITS, _place.y + std::sin(angle) * ASIDE_UNITS}};
      }
    }
    m_workFraction = 0.0F;
  }

  void SalvageRun::BeginRound() noexcept
  {
    for (Find& find : m_finds)
    {
      if (find.state == FindState::Carried)
      {
        find = {.state = FindState::Stored};
      }
      else if (find.state == FindState::Floating)
      {
        const bool isFromWreck = &find < &m_finds[0] + WRECK_FIND_COUNT;
        find = isFromWreck ? Find{} : Find{.state = FindState::Stored};
      }
    }
    m_taken = {};
    m_workFraction = 0.0F;
  }

} // namespace Game
