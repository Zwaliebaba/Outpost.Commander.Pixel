#include "pch.h"

#include "Abilities.h"

#include "Obstacles.h"

namespace Game
{

using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Length;
using DirectX::XMVector2Normalize;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

// Every number of the action bar that nobody else needs. Starting values, meant to be changed while playing.
constexpr float OVERHEATED_FACTOR = 2.0F; // On the shared cooldown. It never falls silent.
constexpr float QUEUE_SECONDS = 0.4F;     // A press may come this much too early.
constexpr float GUN_HALF_ARC_RADIANS = 1.2F;

constexpr float CANNON_DAMAGE = 12.0F;
constexpr float CANNON_HEAT = 11.0F;
// By aim points. Much more than twice as good with twice as many, so waiting for the third one pays.
constexpr std::array<float, MAX_AIM_POINTS + 1> LANCE_DAMAGE{6.0F, 18.0F, 46.0F, 92.0F};
constexpr float LANCE_HEAT = 24.0F;
constexpr float BURNER_DAMAGE = 4.0F;
constexpr float BURNER_HEAT = 14.0F;
constexpr float JAM_HEAT = 15.0F; // The price of a jam at nothing.
constexpr float SHIELD_PER_VENTED_HEAT = 0.4F;

constexpr float COOLING_PER_SECOND = 6.0F;
constexpr float REST_COOLING_PER_SECOND = 26.0F;
constexpr float REST_AFTER_SECONDS = 2.5F; // Without a shot.

constexpr float CANNON_UNITS_PER_SECOND = 520.0F;
constexpr float LANCE_UNITS_PER_SECOND = 800.0F;
constexpr float BURNER_UNITS_PER_SECOND = 360.0F;

FiredShot ShotAt(const CombatShip& _ship, const AimTarget& _target, ShotKind _kind, float _unitsPerSecond, float _damage) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&_ship.flight.position);
  const XMVECTOR direction = XMVector2Normalize(XMVectorSubtract(XMLoadFloat2(&_target.position), here));
  FiredShot fired;
  fired.shot.kind = _kind;
  fired.damage = _damage;
  XMStoreFloat2(&fired.shot.position, XMVectorMultiplyAdd(direction, XMVectorReplicate(CombatShip::RADIUS_UNITS), here));
  XMStoreFloat2(&fired.shot.velocity, XMVectorScale(direction, _unitsPerSecond));
  return fired;
}

void Use(CombatShip& _ship, Ability _ability, const std::optional<AimTarget>& _target, std::vector<FiredShot>& _fired)
{
  AbilityState& state = _ship.abilities;
  state.last = _ability;
  state.sharedSeconds = SHARED_COOLDOWN_SECONDS * (_ship.isOverheated ? OVERHEATED_FACTOR : 1.0F);
  if (_ability == Ability::Vent)
  {
    _ship.shield = std::min(CombatShip::FULL_SHIELD, _ship.shield + VentedShield(_ship));
    _ship.heat = 0.0F;
    _ship.isOverheated = false;
    state.ventSeconds = VENT_COOLDOWN_SECONDS;
    return;
  }
  if (!_target.has_value())
  {
    return;
  }
  _ship.sinceShotSeconds = 0.0F;
  if (_ability == Ability::Cannon)
  {
    _fired.push_back(ShotAt(_ship, *_target, ShotKind::Cannon, CANNON_UNITS_PER_SECOND, CANNON_DAMAGE));
    state.aimPoints = std::min<std::uint8_t>(MAX_AIM_POINTS, static_cast<std::uint8_t>(state.aimPoints + 1));
    AddHeat(_ship, CANNON_HEAT);
  }
  else if (_ability == Ability::Lance)
  {
    const float damage = LANCE_DAMAGE[std::min(state.aimPoints, MAX_AIM_POINTS)];
    _fired.push_back(ShotAt(_ship, *_target, ShotKind::Lance, LANCE_UNITS_PER_SECOND, damage));
    state.aimPoints = 0;
    AddHeat(_ship, LANCE_HEAT);
  }
  else
  {
    _fired.push_back(ShotAt(_ship, *_target, ShotKind::Missile, BURNER_UNITS_PER_SECOND, BURNER_DAMAGE));
    AddHeat(_ship, BURNER_HEAT);
  }
}

/// What to do now: what was pressed last, and otherwise the next one of what is held, in turn.
Ability Choose(const CombatShip& _ship, const BattleCommand& _command, bool _canReach) noexcept
{
  const AbilityState& state = _ship.abilities;
  const auto isPossible = [&](Ability _ability)
  { return (_ability == Ability::Vent || _canReach) && WaitSeconds(_ship, _ability) <= 0.0F; };
  if (state.queuedSeconds > 0.0F && isPossible(state.queued))
  {
    return state.queued;
  }
  constexpr std::array<Ability, 4> SHARING{Ability::Cannon, Ability::Lance, Ability::Burner, Ability::Vent};
  const std::size_t start = static_cast<std::size_t>(state.last); // The one after it, because None comes first.
  for (std::size_t i = 0; i < SHARING.size(); ++i)
  {
    const Ability ability = SHARING[(start + i) % SHARING.size()];
    if ((_command.heldAbilities & BitOf(ability)) != 0 && isPossible(ability))
    {
      return ability;
    }
  }
  return Ability::None;
}

} // namespace

TargetProblem FindTargetProblem(const CombatShip& _ship, const std::optional<AimTarget>& _target) noexcept
{
  if (!_target.has_value())
  {
    return TargetProblem::NoTarget;
  }
  const XMVECTOR offset = XMVectorSubtract(XMLoadFloat2(&_target->position), XMLoadFloat2(&_ship.flight.position));
  if (XMVectorGetX(XMVector2Length(offset)) > ABILITY_RANGE_UNITS)
  {
    return TargetProblem::TooFar;
  }
  const bool isInArc = std::abs(TurnTowards(_ship.flight.headingRadians, offset)) < GUN_HALF_ARC_RADIANS;
  return isInArc ? TargetProblem::None : TargetProblem::BesideNose;
}

float WaitSeconds(const CombatShip& _ship, Ability _ability) noexcept
{
  const AbilityState& state = _ship.abilities;
  switch (_ability)
  {
  case Ability::Jam:
    return state.jamSeconds;
  case Ability::Vent:
    return std::max(state.sharedSeconds, state.ventSeconds);
  default:
    return state.sharedSeconds;
  }
}

float VentedShield(const CombatShip& _ship) noexcept
{
  return _ship.heat * SHIELD_PER_VENTED_HEAT;
}

void RewardJam(CombatShip& _ship) noexcept
{
  _ship.abilities.aimPoints = MAX_AIM_POINTS;
}

bool StepShipAbilities(CombatShip& _ship, const BattleCommand& _command, const std::optional<AimTarget>& _target,
                       std::vector<FiredShot>& _fired)
{
  AbilityState& state = _ship.abilities;
  for (float* seconds : {&state.sharedSeconds, &state.ventSeconds, &state.jamSeconds, &state.queuedSeconds})
  {
    *seconds = std::max(0.0F, *seconds - TICK_SECONDS);
  }
  _ship.sinceShotSeconds += TICK_SECONDS;
  Cool(_ship, _ship.sinceShotSeconds > REST_AFTER_SECONDS ? REST_COOLING_PER_SECOND : COOLING_PER_SECOND);

  const bool canReach = FindTargetProblem(_ship, _target) == TargetProblem::None;
  const bool wantsJam = _command.pressedAbility == Ability::Jam || (_command.heldAbilities & BitOf(Ability::Jam)) != 0;
  const bool isJamming = wantsJam && canReach && state.jamSeconds <= 0.0F;
  if (isJamming)
  {
    state.jamSeconds = JAM_COOLDOWN_SECONDS;
    AddHeat(_ship, JAM_HEAT);
  }

  if (_command.pressedAbility != Ability::None && _command.pressedAbility != Ability::Jam)
  {
    state.queued = _command.pressedAbility;
    state.queuedSeconds = QUEUE_SECONDS;
  }
  const Ability chosen = Choose(_ship, _command, canReach);
  if (chosen != Ability::None)
  {
    Use(_ship, chosen, _target, _fired);
    state.queuedSeconds = 0.0F;
  }
  return isJamming;
}

} // namespace Game
