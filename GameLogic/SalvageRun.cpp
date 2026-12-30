#include "pch.h"

#include "SalvageRun.h"

#include "Obstacles.h"

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

namespace
{

// Starting values, meant to be changed while playing.
constexpr float TAKE_SECONDS = 2.5F;
constexpr float FIT_SECONDS = 2.0F;
constexpr float RECOGNIZED_UNITS = 230.0F; // About as far as the screen shows.
constexpr float STARTLED_SECONDS = 0.5F;   // After a hit the cable starts over.

} // namespace

void SalvageRun::LookForWreck(const CombatShip& _ship, std::span<const Rock> _rocks) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&_ship.flight.position);
  for (std::size_t i = 0; i < FIND_COUNT; ++i)
  {
    const XMVECTOR there = XMLoadFloat2(&FIND_PLACES[i]);
    const bool isNear = XMVectorGetX(XMVector2Length(XMVectorSubtract(there, here))) < RECOGNIZED_UNITS;
    if (m_finds[i].state == FindState::Unknown && isNear && FindRockBetween(here, there, _rocks) == nullptr)
    {
      m_finds[i] = {.state = FindState::Floating, .position = FIND_PLACES[i]};
    }
  }
}

void SalvageRun::Drop(CombatShip& _ship, const XMFLOAT2& _place) noexcept
{
  const std::size_t carried = CarriedFind(m_finds);
  if (carried < FIND_COUNT)
  {
    m_finds[carried] = {.state = FindState::Floating, .position = _place};
    _ship.isLoaded = false;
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

SalvageEvent SalvageRun::Step(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _rocks) noexcept
{
  LookForWreck(_ship, _rocks);
  if (_command.drop)
  {
    Drop(_ship, _ship.flight.position);
  }
  const float speed = XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.flight.velocity)));
  const bool isWorking = _command.work && speed < WORK_SPEED_UNITS_PER_SECOND && _ship.sinceHurtSeconds > STARTLED_SECONDS;
  const std::size_t carried = CarriedFind(m_finds);
  const std::size_t inReach = FindInReach(_ship.flight, m_finds);
  // The bench comes first: whoever carries something to the dock came to fit it.
  if (isWorking && carried < FIND_COUNT && IsAtDock(_ship.flight))
  {
    if (Work(FIT_SECONDS))
    {
      m_finds[carried] = {.state = FindState::Fitted, .position = {}};
      _ship.isLoaded = false;
      _ship.hasScanner = _ship.hasScanner || carried == static_cast<std::size_t>(FindKind::Scanner);
      _ship.hasRadiator = _ship.hasRadiator || carried == static_cast<std::size_t>(FindKind::Radiator);
      return SalvageEvent::FittedOne;
    }
    return SalvageEvent::None;
  }
  if (isWorking && inReach < FIND_COUNT)
  {
    if (Work(TAKE_SECONDS))
    {
      // There is room for one, so the other one stays here.
      Drop(_ship, m_finds[inReach].position);
      m_finds[inReach] = {.state = FindState::Carried, .position = {}};
      _ship.isLoaded = true;
      return SalvageEvent::Taken;
    }
    return SalvageEvent::None;
  }
  m_workFraction = 0.0F;
  return SalvageEvent::None;
}

void SalvageRun::LoseShip(const XMFLOAT2& _place) noexcept
{
  // Next to each other, or nobody could tell them apart.
  constexpr std::array<float, FIND_COUNT> ASIDE_UNITS{-12.0F, 12.0F};
  for (std::size_t i = 0; i < FIND_COUNT; ++i)
  {
    if (m_finds[i].state == FindState::Carried || m_finds[i].state == FindState::Fitted)
    {
      m_finds[i] = {.state = FindState::Floating, .position = {_place.x + ASIDE_UNITS[i], _place.y - ASIDE_UNITS[i]}};
    }
  }
  m_workFraction = 0.0F;
}

} // namespace Game
