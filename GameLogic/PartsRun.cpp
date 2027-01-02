#include "pch.h"

#include "PartsRun.h"

#include "Salvage.h"
#include "Story.h"

using namespace DirectX;

namespace Game
{

  PartsRun::PartsRun(const Parts& _stored) noexcept
    : m_stored(_stored)
  {
  }

  void PartsRun::Leave(const XMFLOAT2& _place, const Parts& _parts)
  {
    if (_parts.IsEmpty())
    {
      return;
    }
    if (m_piles.size() >= MOST_PILES)
    {
      m_piles.erase(m_piles.begin());
    }
    m_piles.push_back({.position = _place, .parts = _parts});
  }

  void PartsRun::Step(const CombatShip& _ship, const BattleCommand& _command, bool _isCrewBusy) noexcept
  {
    // Starting values, meant to be changed while playing. As long as for the caller, so one pull takes both.
    constexpr float TAKE_SECONDS = 1.5F;
    constexpr float STARTLED_SECONDS = 0.5F; // After a hit the cable starts over.
    const auto isInReach = [&](const PartPile& _pile)
    {
      const auto apart = XMVectorSubtract(XMLoadFloat2(&_pile.position), XMLoadFloat2(&_ship.flight.position));
      return XMVectorGetX(XMVector2Length(apart)) < CALLER_REACH_UNITS;
    };
    const bool isSlow = XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.flight.velocity))) < WORK_SPEED_UNITS_PER_SECOND;
    const bool isWorking = _command.work && !_isCrewBusy && isSlow && _ship.sinceHurtSeconds > STARTLED_SECONDS;
    if (!isWorking || std::ranges::none_of(m_piles, isInReach))
    {
      m_workFraction = 0.0F;
      return;
    }
    m_workFraction += TICK_SECONDS / TAKE_SECONDS;
    if (m_workFraction >= 1.0F)
    {
      m_workFraction = 0.0F;
      for (const PartPile& pile : m_piles)
      {
        m_locker.Add(isInReach(pile) ? pile.parts : Parts{});
      }
      std::erase_if(m_piles, isInReach);
    }
  }

  void PartsRun::TakeAt(const XMFLOAT2& _door) noexcept
  {
    const auto isAtDoor = [&](const PartPile& _pile)
    {
      const auto apart = XMVectorSubtract(XMLoadFloat2(&_pile.position), XMLoadFloat2(&_door));
      return XMVectorGetX(XMVector2Length(apart)) < DOCK_RADIUS_UNITS + CALLER_REACH_UNITS;
    };
    for (const PartPile& pile : m_piles)
    {
      m_locker.Add(isAtDoor(pile) ? pile.parts : Parts{});
    }
    std::erase_if(m_piles, isAtDoor);
  }

  void PartsRun::Unload() noexcept
  {
    m_workFraction = 0.0F;
    m_stored.Add(m_locker);
    m_locker = {};
  }

  void PartsRun::LoseShip(const XMFLOAT2& _place)
  {
    m_workFraction = 0.0F;
    Leave(_place, m_locker);
    m_locker = {};
  }

  bool PartsRun::Pay(const Parts& _price) noexcept
  {
    if (_price.IsEmpty() || !m_stored.Has(_price))
    {
      return false;
    }
    m_stored.Remove(_price);
    return true;
  }

} // namespace Game
