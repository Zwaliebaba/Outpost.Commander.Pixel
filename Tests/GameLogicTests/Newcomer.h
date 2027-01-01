#pragma once

#include "Pilot.h"

namespace GameLogicTests
{

  /// Somebody who plays for the first time. Sees late, holds A or D for about as long as the turn needs, flies up to the Raider, lets go of W
  /// there and never dodges. The Pilot wins fights that no person can play, so a fight has to work for this one as well.
  class Newcomer
  {
  public:
    Newcomer(std::uint32_t _seed, float _reactionSeconds, bool _usesAbilities)
      : m_random(_seed),
        m_reactionTicks(static_cast<std::size_t>(_reactionSeconds * static_cast<float>(Game::TICKS_PER_SECOND))),
        m_usesAbilities(_usesAbilities),
        m_wantedUnits(m_random.Between(130.0F, 190.0F))
    {
    }

    Game::BattleCommand Decide(const Game::BattleSnapshot& _now, std::span<const Game::Rock> _rocks)
    {
      m_seen.push_back(_now);
      if (m_seen.size() > m_reactionTicks + 1)
      {
        m_seen.pop_front();
      }
      const Game::BattleSnapshot& state = m_seen.front();
      ChooseTarget(state, _now);
      Game::BattleCommand command;
      constexpr std::array<DirectX::XMFLOAT2, 4> ROUTE{{{300.0F, -200.0F}, {300.0F, 300.0F}, {-200.0F, 300.0F}, {-250.0F, -150.0F}}};
      DirectX::XMFLOAT2 goal = ROUTE[m_routeIndex];
      bool isNear = false;
      if (m_target < Game::RAIDER_COUNT)
      {
        const Game::Contact& target = state.contacts[m_target];
        goal = target.position;
        constexpr float WELL_INSIDE_UNITS = 30.0F; // Somebody with a short cannon has read that it is short.
        const float wantedUnits = std::min(m_wantedUnits, Game::ReachUnits(state.ship, Game::Ability::Cannon) - WELL_INSIDE_UNITS);
        isNear = target.state == Game::ContactState::Seen && DistanceBetween(goal, _now.ship.flight.position) < wantedUnits;
        command.targetIndex = static_cast<std::uint8_t>(m_target);
        command.fire = true;
        if (m_usesAbilities && target.state == Game::ContactState::Seen)
        {
          command.pressedAbility = ChooseAbility(state.ship, target);
        }
      }
      else if (DistanceBetween(goal, _now.ship.flight.position) < 60.0F)
      {
        m_routeIndex = (m_routeIndex + 1) % ROUTE.size();
      }

      Fly(command, _now.ship.flight, goal, isNear, _rocks);
      return command;
    }

    /// Turns towards a place, and holds W until it is near.
    void Fly(Game::BattleCommand& _command, const Game::ShipState& _ship, const DirectX::XMFLOAT2& _goal, bool _isNear,
             std::span<const Game::Rock> _rocks)
    {
      const DirectX::XMVECTOR here = DirectX::XMLoadFloat2(&_ship.position);
      const DirectX::XMVECTOR there = DirectX::XMLoadFloat2(&_goal);
      const DirectX::XMVECTOR way = _isNear ? DirectX::XMVectorSubtract(there, here) : Game::DirectionAround(here, there, 13.0F, _rocks);
      const float offNose = Game::TurnTowards(_ship.headingRadians, way);
      Turn(_command, _ship, offNose);
      _command.input.thrust = !_isNear && std::abs(offNose) < 1.2F;
    }

  private:
    void ChooseTarget(const Game::BattleSnapshot& _state, const Game::BattleSnapshot& _now)
    {
      const auto isThere = [](const Game::BattleSnapshot& _seen, std::size_t _index)
      {
        const Game::ContactState state = _seen.contacts[_index].state;
        return state != Game::ContactState::Unknown && state != Game::ContactState::Destroyed;
      };
      // Nobody lets go of what has just come into view.
      if (m_target < Game::RAIDER_COUNT && (isThere(_state, m_target) || isThere(_now, m_target)))
      {
        return;
      }
      m_target = Game::RAIDER_COUNT;
      float nearest = std::numeric_limits<float>::max();
      for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
      {
        const float distance = DistanceBetween(_state.contacts[i].position, _now.ship.flight.position);
        if (isThere(_state, i) && distance < nearest)
        {
          nearest = distance;
          m_target = i;
        }
      }
    }

    [[nodiscard]] static Game::Ability ChooseAbility(const Game::CombatShip& _ship, const Game::Contact& _target) noexcept
    {
      const Game::AbilityState& ready = _ship.abilities;
      if (_target.kind == Game::RaiderKind::Lurker && _target.castFraction > 0.0F && ready.jamSeconds <= 0.0F)
      {
        return Game::Ability::Jam;
      }
      if (ready.sharedSeconds > 0.0F)
      {
        return Game::Ability::None;
      }
      if (_ship.HeatFraction() > 0.8F && ready.ventSeconds <= 0.0F)
      {
        return Game::Ability::Vent;
      }
      if (ready.aimPoints == Game::MAX_AIM_POINTS)
      {
        return Game::Ability::Lance;
      }
      return _target.burnSeconds <= 0.0F ? Game::Ability::Burner : Game::Ability::None;
    }

    /// One press at a time, a little too long or too short, and then a look at where the nose ended up.
    void Turn(Game::BattleCommand& _command, const Game::ShipState& _ship, float _offNoseRadians)
    {
      constexpr float KEY_RADIANS_PER_SECOND = 2.97F;
      constexpr float KEY_TURN_RADIANS = 0.27F; // As in Helm.
      constexpr float RUN_OUT_SECONDS = 0.03F;
      constexpr float GOOD_ENOUGH_RADIANS = 0.2F;
      if (m_holdSeconds > 0.0F)
      {
        m_holdSeconds -= Game::TICK_SECONDS;
        if (m_holdSeconds <= 0.0F)
        {
          m_side = 0.0F;
          m_pauseSeconds = m_random.Between(0.1F, 0.25F);
        }
      }
      else if (m_pauseSeconds > 0.0F)
      {
        m_pauseSeconds -= Game::TICK_SECONDS;
      }
      else if (std::abs(_offNoseRadians) > GOOD_ENOUGH_RADIANS)
      {
        m_side = _offNoseRadians > 0.0F ? 1.0F : -1.0F;
        m_holdSeconds = std::abs(_offNoseRadians) / KEY_RADIANS_PER_SECOND * m_random.Between(0.8F, 1.2F);
      }
      if (m_side != 0.0F || !m_hasHeading)
      {
        m_hasHeading = true;
        m_headingRadians = _ship.headingRadians + _ship.turnRateRadiansPerSecond * RUN_OUT_SECONDS;
      }
      const float wanted = m_side != 0.0F ? _ship.headingRadians + m_side * KEY_TURN_RADIANS : m_headingRadians;
      DirectX::XMStoreFloat2(&_command.aimPosition,
                             DirectX::XMVectorMultiplyAdd(Game::DirectionOf(wanted), DirectX::XMVectorReplicate(1000.0F),
                                                          DirectX::XMLoadFloat2(&_ship.position)));
    }

    Neuron::RandomSequence m_random;
    std::size_t m_reactionTicks;
    bool m_usesAbilities;
    float m_wantedUnits;
    std::deque<Game::BattleSnapshot> m_seen;
    std::size_t m_target = Game::RAIDER_COUNT;
    std::size_t m_routeIndex = 0;
    float m_side = 0.0F;
    float m_holdSeconds = 0.0F;
    float m_pauseSeconds = 0.0F;
    float m_headingRadians = 0.0F;
    bool m_hasHeading = false;
  };

} // namespace GameLogicTests
