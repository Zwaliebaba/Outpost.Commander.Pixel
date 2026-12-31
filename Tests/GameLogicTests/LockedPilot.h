#pragma once

#include "Abilities.h"
#include "Battle.h"
#include "Obstacles.h"
#include "Pilot.h"
#include "RandomSequence.h"

#include <deque>

namespace GameLogicTests
{

/// How a pilot uses the action bar. They all fly the same, so whatever is different comes from the keys.
enum class KeyStyle : std::uint8_t
{
  Chooses,  // By what the target does, by its own heat, and by how well the gunner has aimed.
  HoldsAll, // Every key, all the time.
  HoldsOne, // Only the cannon.
  Sequence, // Always the best order, without looking. What a macro would do.
  NeverJams // Chooses, but leaves that key alone.
};

/// A commander in a locked fight, who sees only the snapshot and sees it late.
class LockedPilot
{
public:
  LockedPilot(KeyStyle _style, std::uint32_t _seed, float _reactionSeconds)
    : m_style(_style),
      m_random(_seed),
      m_reactionTicks(static_cast<std::size_t>(_reactionSeconds * static_cast<float>(Game::TICKS_PER_SECOND)))
  {
    m_circlesRight = m_random.Below(2) == 0;
    m_wantedUnits = m_random.Between(120.0F, 180.0F);
  }

  Game::BattleCommand Decide(const Game::BattleSnapshot& _now, std::span<const Game::Rock> _rocks)
  {
    m_seen.push_back(_now);
    if (m_seen.size() > m_reactionTicks + 1)
    {
      m_seen.pop_front();
    }
    const Game::BattleSnapshot& state = m_seen.front();
    Game::BattleCommand command;
    ChooseTarget(state);
    if (m_target == Game::RAIDER_COUNT || state.contacts[m_target].state != Game::ContactState::Seen)
    {
      command = m_scout.Decide(state, _rocks);
      command.fire = false;
      command.useSlot = false;
      command.chargeLance = false;
    }
    else
    {
      Fly(command, state, _rocks);
      PressKeys(command, state);
    }
    Pilot::Dodge(command, state);
    return command;
  }

private:
  void ChooseTarget(const Game::BattleSnapshot& _state)
  {
    const auto isSeen = [&](std::size_t _index)
    { return _index < Game::RAIDER_COUNT && _state.contacts[_index].state == Game::ContactState::Seen; };
    const bool isLooking = m_style == KeyStyle::Chooses;
    if (isLooking && _state.ship.abilities.jamSeconds <= 0.0F)
    {
      for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
      {
        const bool isWorthIt = _state.contacts[i].kind == Game::RaiderKind::Lurker; // Out of the way of a Ram it can step.
        if (isSeen(i) && isWorthIt && _state.contacts[i].castFraction > 0.0F &&
            DistanceBetween(_state.contacts[i].position, _state.ship.flight.position) < Game::ABILITY_RANGE_UNITS)
        {
          m_target = i;
          return;
        }
      }
    }
    if (isSeen(m_target))
    {
      return;
    }
    m_target = Game::RAIDER_COUNT;
    float nearest = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
    {
      const float distance = DistanceBetween(_state.contacts[i].position, _state.ship.flight.position);
      if (isSeen(i) && distance < nearest)
      {
        nearest = distance;
        m_target = i;
      }
    }
  }

  void Fly(Game::BattleCommand& _command, const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
  {
    const Game::Contact& target = _state.contacts[m_target];
    const DirectX::XMVECTOR there = DirectX::XMLoadFloat2(&target.position);
    const float distance = DistanceBetween(target.position, _state.ship.flight.position);
    _command.targetIndex = static_cast<std::uint8_t>(m_target);
    _command.aimPosition = target.position;
    if (distance > Game::ABILITY_RANGE_UNITS * 0.9F)
    {
      Pilot::Go(_command, _state, there, _rocks);
      return;
    }
    _command.input.thrust = distance > m_wantedUnits + 20.0F;
    _command.input.brake = distance < m_wantedUnits - 20.0F;
    _command.input.slideRight = m_circlesRight;
    _command.input.slideLeft = !m_circlesRight;
  }

  void PressKeys(Game::BattleCommand& _command, const Game::BattleSnapshot& _state)
  {
    using Game::Ability;
    using Game::BitOf;
    const Game::AbilityState& ready = _state.ship.abilities;
    const Game::Contact& target = _state.contacts[m_target];
    switch (m_style)
    {
    case KeyStyle::HoldsAll:
      _command.heldAbilities =
        BitOf(Ability::Cannon) | BitOf(Ability::Lance) | BitOf(Ability::Burner) | BitOf(Ability::Vent) | BitOf(Ability::Jam);
      return;
    case KeyStyle::HoldsOne:
      _command.heldAbilities = BitOf(Ability::Cannon);
      return;
    case KeyStyle::Sequence:
    {
      constexpr std::array<Ability, 10> ORDER{Ability::Burner, Ability::Cannon, Ability::Cannon, Ability::Cannon, Ability::Lance,
                                              Ability::Cannon, Ability::Cannon, Ability::Cannon, Ability::Lance,  Ability::Vent};
      // The next one as soon as the cooldown started again, which is when the last one was used.
      m_step += ready.sharedSeconds > m_sharedBefore ? 1U : 0U;
      m_sharedBefore = ready.sharedSeconds;
      _command.heldAbilities = BitOf(ORDER[m_step % ORDER.size()]) | BitOf(Ability::Jam);
      return;
    }
    default:
      break;
    }

    if (m_style == KeyStyle::Chooses && target.castFraction > 0.0F && target.kind == Game::RaiderKind::Lurker)
    {
      _command.pressedAbility = Ability::Jam;
    }
    const bool isTired = _state.ship.HeatFraction() > 0.7F && _state.ship.shield < 25.0F;
    Ability wanted = Ability::Cannon;
    if ((isTired || _state.ship.HeatFraction() > 0.85F) && ready.ventSeconds <= 0.0F)
    {
      wanted = Ability::Vent;
    }
    else if (ready.aimPoints == Game::MAX_AIM_POINTS || (target.isOpen && ready.aimPoints > 1))
    {
      wanted = Ability::Lance;
    }
    else if (target.burnSeconds <= 0.0F && target.hullFraction > 0.2F && !target.isOpen)
    {
      wanted = Ability::Burner;
    }
    _command.heldAbilities = BitOf(wanted);
  }

  KeyStyle m_style;
  Neuron::RandomSequence m_random;
  std::size_t m_reactionTicks;
  std::deque<Game::BattleSnapshot> m_seen;
  Pilot m_scout;
  std::size_t m_target = Game::RAIDER_COUNT;
  bool m_circlesRight = false;
  float m_wantedUnits = 150.0F;
  std::size_t m_step = 0;
  float m_sharedBefore = 0.0F;
};

} // namespace GameLogicTests
