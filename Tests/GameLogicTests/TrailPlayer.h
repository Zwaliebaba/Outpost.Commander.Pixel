#pragma once

#include "Newcomer.h"
#include "Obstacles.h"
#include "Story.h"
#include "Warren.h"

namespace GameLogicTests
{

  /// Somebody who looks for the place where the Raiders hide, for the first time. Fights like the Newcomer, and does what Ines says a few
  /// seconds after she said it: that is how long it takes to read a line in the middle of a fight.
  class TrailPlayer
  {
  public:
    enum class Habit : std::uint8_t
    {
      Fights, // Whoever stands in the way.
      Slips   // Past the guards, and never shoots at them.
    };

    enum class WhenStopped : std::uint8_t // With the courier on the cable.
    {
      PullsOn,
      LetsGo // Fights, and comes back for it.
    };

    TrailPlayer(std::uint32_t _seed, Game::WarrenWay _way, Habit _habit, WhenStopped _whenStopped = WhenStopped::LetsGo,
                Game::OwnShip _ship = Game::OwnShip::RamWithShield)
      : m_newcomer(_seed + 11, 0.4F + 0.5F * static_cast<float>(_seed * 37 % 101) / 100.0F, true),
        m_way(_way),
        m_habit(_habit),
        m_whenStopped(_whenStopped),
        m_ship(_ship)
    {
      constexpr float FASTEST_SECONDS = 1.5F;
      constexpr float SLOWER_SECONDS = 2.5F;
      m_readSeconds = FASTEST_SECONDS + SLOWER_SECONDS * static_cast<float>(_seed * 53 % 101) / 100.0F;
    }

    Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      Game::BattleCommand command = Choose(_state, _rocks);
      // Whoever is stuck between rocks flies back a little, or aside.
      constexpr float STUCK_UNITS_PER_SECOND = 12.0F;
      constexpr float PATIENCE_SECONDS = 1.0F;
      const bool isStuck =
        command.input.thrust && std::hypot(_state.ship.flight.velocity.x, _state.ship.flight.velocity.y) < STUCK_UNITS_PER_SECOND;
      m_stuckSeconds = isStuck || m_stuckSeconds > PATIENCE_SECONDS ? m_stuckSeconds + Game::TICK_SECONDS : 0.0F;
      if (m_stuckSeconds > PATIENCE_SECONDS)
      {
        command.input.thrust = false;
        command.input.reverse = m_stuckCount % 3 == 0;
        command.input.slideLeft = m_stuckCount % 3 == 1;
        command.input.slideRight = m_stuckCount % 3 == 2;
        if (m_stuckSeconds > 2.0F * PATIENCE_SECONDS)
        {
          m_stuckSeconds = 0.0F;
          ++m_stuckCount;
        }
      }
      return command;
    }

  private:
    Game::BattleCommand Choose(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      Game::BattleCommand command;
      if (_state.isDocked)
      {
        constexpr std::uint32_t CLICK_TICKS = Game::TICKS_PER_SECOND;
        if (m_tick++ % CLICK_TICKS == 0)
        {
          const Game::StoryStep step = Game::StepOf(_state.story);
          const Game::SecondShip& ram = _state.story.secondShip;
          const bool reads = step == Game::StoryStep::ReadList || step == Game::StoryStep::SendCourier ||
                             (step == Game::StoryStep::FindForty && !ram.isLookedAt);
          const bool chooses = ram.IsWhole() && ram.flown != m_ship;
          command.story = {.action = reads     ? Game::StoryAction::GoOn
                                     : chooses ? Game::StoryAction::Fly
                                               : Game::StoryAction::Leave,
                           .person = {},
                           .word = {},
                           .ship = m_ship};
        }
        return command;
      }
      switch (Game::StepOf(_state.story))
      {
      case Game::StoryStep::Open:
        return Track(_state, _rocks);
      case Game::StoryStep::FindWarren:
        return GoTo(_state, Game::WARREN_PLACE, 1.0F, _rocks);
      case Game::StoryStep::TakeKey:
        return TakeKey(_state, _rocks);
      case Game::StoryStep::FindCourier:
      case Game::StoryStep::ReadLetter:
      case Game::StoryStep::BringCourier:
        return BringCourier(_state, _rocks);
      case Game::StoryStep::FindForty:
        return CollectFor(_state, _rocks);
      default:
        return IsAfterMe(_state) && m_habit == Habit::Fights ? m_newcomer.Decide(_state, _rocks)
                                                             : GoTo(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
      }
    }

    [[nodiscard]] static bool IsAfterMe(const Game::BattleSnapshot& _state) noexcept
    {
      return std::ranges::any_of(_state.contacts, [](const Game::Contact& _contact)
                                 { return _contact.state == Game::ContactState::Seen && _contact.noticeFraction >= 1.0F; });
    }

    Game::BattleCommand Track(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      const auto runner = std::ranges::find_if(_state.contacts, &Game::Contact::isRunningHome);
      m_runSeconds = runner != _state.contacts.end() || m_runSeconds > m_readSeconds ? m_runSeconds + Game::TICK_SECONDS : 0.0F;
      if (m_runSeconds > m_readSeconds)
      {
        constexpr float BEHIND_UNITS = 170.0F;
        if (runner != _state.contacts.end())
        {
          m_lastSeen = runner->position;
        }
        else if (DistanceBetween(m_lastSeen, _state.ship.flight.position) < BEHIND_UNITS)
        {
          m_runSeconds = 0.0F; // It is gone. Somebody else has to show the way.
        }
        return GoTo(_state, m_lastSeen, BEHIND_UNITS, _rocks);
      }
      if (std::ranges::any_of(_state.contacts, [](const Game::Contact& _contact)
                              { return _contact.state == Game::ContactState::Seen || _contact.state == Game::ContactState::Trace; }))
      {
        return m_newcomer.Decide(_state, _rocks);
      }
      return GoTo(_state, Game::PATROL_PLACE, 100.0F, _rocks);
    }

    /// What the second ship still needs: whatever floats, then the parts of the two kinds of Raider, then the ice, then the lenses.
    Game::BattleCommand CollectFor(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      const Game::SecondShip& ram = _state.story.secondShip;
      if (IsAfterMe(_state))
      {
        return m_newcomer.Decide(Around(_state, 450.0F), _rocks);
      }
      const auto isWanted = [&ram](const Game::Parts& _parts)
      {
        Game::Parts rest = Game::PartsMissing(ram);
        rest.Remove(_parts);
        return rest != Game::PartsMissing(ram);
      };
      const auto pile = std::ranges::find_if(_state.piles, [&](const Game::PartPile& _pile) { return isWanted(_pile.parts); });
      if (pile != _state.piles.end())
      {
        return Hold(GoTo(_state, pile->position, Game::CALLER_REACH_UNITS * 0.8F, _rocks));
      }
      if (!ram.IsInWork() || ram.isIceAboard || isWanted(_state.locker))
      {
        return GoTo(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
      }
      if (!ram.Has(Game::RamSection::Engine) || !ram.Has(Game::RamSection::Cooling))
      {
        if (std::ranges::contains(_state.contacts, Game::ContactState::Seen, &Game::Contact::state))
        {
          return m_newcomer.Decide(_state, _rocks);
        }
        // Where the nearest of them was last, and where they fly their rounds, in turn.
        constexpr float EACH_SECONDS = 20.0F;
        m_searchSeconds = std::fmod(m_searchSeconds + Game::TICK_SECONDS, 2.0F * EACH_SECONDS);
        DirectX::XMFLOAT2 next = Game::PATROL_PLACE;
        float units = std::numeric_limits<float>::max();
        for (const Game::Contact& contact : _state.contacts)
        {
          const bool isKnown = contact.state == Game::ContactState::Trace || contact.state == Game::ContactState::LastKnown;
          const float away = DistanceBetween(contact.position, _state.ship.flight.position);
          if (isKnown && away < units && m_searchSeconds < EACH_SECONDS)
          {
            next = contact.position;
            units = away;
          }
        }
        return GoTo(_state, next, 60.0F, _rocks);
      }
      if (ram.NeedsIce())
      {
        return Hold(GoTo(_state, Game::ICE_PLACE, Game::ICE_REACH_UNITS * 0.9F, _rocks));
      }
      // A guard that is far away is often seen over rocks, and the way to it leads around them.
      constexpr float NEAR_UNITS = 150.0F;
      const auto guard = std::ranges::find(_state.contacts, Game::ContactState::Seen, &Game::Contact::state);
      const bool isFar = guard != _state.contacts.end() && DistanceBetween(guard->position, _state.ship.flight.position) > NEAR_UNITS;
      return isFar ? GoTo(_state, guard->position, NEAR_UNITS, _rocks) : TakeKey(_state, _rocks);
    }

    /// Each thing wants the key pressed again.
    Game::BattleCommand Hold(Game::BattleCommand _command) noexcept
    {
      constexpr std::uint32_t HOLD_TICKS = 4 * Game::TICKS_PER_SECOND;
      constexpr std::uint32_t RELEASE_TICKS = Game::TICKS_PER_SECOND / 4;
      _command.work = _command.work && m_tick++ % HOLD_TICKS > RELEASE_TICKS;
      return _command;
    }

    /// Only whoever is here. The one that stayed near home does not matter now.
    [[nodiscard]] static Game::BattleSnapshot Around(const Game::BattleSnapshot& _state, float _units)
    {
      Game::BattleSnapshot here = _state;
      for (Game::Contact& contact : here.contacts)
      {
        contact = DistanceBetween(contact.position, _state.ship.flight.position) < _units ? contact : Game::Contact{};
      }
      return here;
    }

    Game::BattleCommand TakeKey(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      const auto target =
        std::ranges::find_if(_state.contacts, [](const Game::Contact& _contact) { return _contact.state == Game::ContactState::Seen; });
      if (m_habit == Habit::Fights && target != _state.contacts.end())
      {
        return m_newcomer.Decide(Around(_state, 450.0F), _rocks);
      }
      const std::array<DirectX::XMFLOAT2, 4>& way = Game::WARREN_WAYS[static_cast<std::size_t>(m_way)];
      if (Game::WarrenPartAt(_state.ship.flight.position) == Game::WarrenPart::Outside)
      {
        return GoTo(_state, way.front(), 1.0F, _rocks);
      }
      Game::BattleCommand command = GoTo(_state, Game::KEY_PLACE, Game::WORK_REACH_UNITS * 0.8F, _rocks);
      command.work = DistanceBetween(Game::KEY_PLACE, _state.ship.flight.position) < Game::WORK_REACH_UNITS * 0.8F;
      return command;
    }

    Game::BattleCommand BringCourier(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      m_attackedSeconds = IsAfterMe(_state) ? m_attackedSeconds + Game::TICK_SECONDS : 0.0F;
      if (_state.courier.state == Game::CourierState::Towed)
      {
        Game::BattleCommand command = GoTo(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
        const bool letsGo = m_whenStopped == WhenStopped::LetsGo && m_attackedSeconds > m_readSeconds;
        command.work = command.work || letsGo;
        return command;
      }
      if (IsAfterMe(_state))
      {
        return m_newcomer.Decide(_state, _rocks);
      }
      return Hold(GoTo(_state, _state.courier.position, Game::WORK_REACH_UNITS * 0.8F, _rocks));
    }

    Game::BattleCommand GoTo(const Game::BattleSnapshot& _state, const DirectX::XMFLOAT2& _place, float _nearUnits,
                             std::span<const Game::Rock> _rocks)
    {
      Game::BattleCommand command;
      const Game::ShipState& flight = _state.ship.flight;
      const bool isNear = DistanceBetween(_place, flight.position) < _nearUnits;
      const DirectX::XMVECTOR here = DirectX::XMLoadFloat2(&flight.position);
      const bool isBlocked = Game::FindRockBetween(here, DirectX::XMLoadFloat2(&_place), _rocks) != nullptr;
      const DirectX::XMFLOAT2 next = isBlocked ? Game::NextOnWay(flight.position, _place) : _place;
      const bool isOnWay = Game::WarrenPartAt(flight.position) != Game::WarrenPart::Outside &&
                           Game::FindRockBetween(here, DirectX::XMLoadFloat2(&next), _rocks) == nullptr;
      m_newcomer.Fly(command, flight, next, isNear, isOnWay ? std::span<const Game::Rock>{} : _rocks);
      command.work = isNear;
      return command;
    }

    Newcomer m_newcomer;
    Game::WarrenWay m_way;
    Habit m_habit;
    WhenStopped m_whenStopped;
    Game::OwnShip m_ship;
    float m_attackedSeconds = 0.0F;
    float m_readSeconds = 0.0F;
    float m_runSeconds = 0.0F;
    float m_searchSeconds = 0.0F;
    DirectX::XMFLOAT2 m_lastSeen{};
    float m_stuckSeconds = 0.0F;
    std::uint32_t m_stuckCount = 0;
    std::uint32_t m_tick = 0;
  };

} // namespace GameLogicTests
