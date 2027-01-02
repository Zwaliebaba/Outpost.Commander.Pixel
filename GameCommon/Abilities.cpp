#include "pch.h"

#include "Abilities.h"

#include "Obstacles.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    // Every number of the action bar that nobody else needs. Starting values, meant to be changed while playing.
    constexpr float OVERHEATED_FACTOR = 2.0F; // On the cannon and on the shared cooldown. They never fall silent.
    constexpr float QUEUE_SECONDS = 0.4F;     // A press may come this much too early.

    constexpr float CANNON_SECONDS = 1.0F;
    constexpr float FLANK_CANNON_FACTOR = 1.25F; // With a scanner on the nose.
    constexpr float FLANK_UNITS = 7.0F;
    constexpr float CANNON_DAMAGE = 12.0F;
    constexpr float CANNON_HEAT = 9.0F;
    // By aim points. Much more than twice as good with twice as many, so waiting for the third one pays.
    constexpr std::array<float, MAX_AIM_POINTS + 1> LANCE_DAMAGE{6.0F, 18.0F, 46.0F, 92.0F};
    constexpr float LANCE_HEAT = 24.0F;
    constexpr float BURNER_DAMAGE = 4.0F;
    constexpr float BURNER_HEAT = 14.0F;
    constexpr float JAM_HEAT = 15.0F; // The price of a jam at nothing.
    constexpr float SHIELD_PER_VENTED_HEAT = 0.4F;

    constexpr float RADIATOR_CANNON_FACTOR = 0.8F; // A cool barrel loads faster.
    constexpr float SHORT_CANNON_DAMAGE = 1.4F;
    constexpr float SHORT_CANNON_REACH_UNITS = 140.0F;

    constexpr float COOLING_PER_SECOND = 6.0F;
    constexpr float REST_COOLING_PER_SECOND = 26.0F;
    constexpr float HEAT_STORE_COOLING_FACTOR = 0.6F; // What it keeps inside has to go somewhere.
    constexpr float RADIATOR_COOLING_PER_SECOND = 9.0F;
    constexpr float RADIATOR_REST_COOLING_PER_SECOND = 44.0F;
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
      const float aside = _kind == ShotKind::Cannon && _ship.fitted.Has(FindKind::Scanner) ? FLANK_UNITS : 0.0F;
      const XMVECTOR gun = XMVectorMultiplyAdd(XMVector2Orthogonal(direction), XMVectorReplicate(aside), here);
      XMStoreFloat2(&fired.shot.position, XMVectorMultiplyAdd(direction, XMVectorReplicate(CombatShip::RADIUS_UNITS), gun));
      XMStoreFloat2(&fired.shot.velocity, XMVectorScale(direction, _unitsPerSecond));
      return fired;
    }

    void Use(CombatShip& _ship, Ability _ability, const std::optional<AimTarget>& _target, std::vector<FiredShot>& _fired)
    {
      AbilityState& state = _ship.abilities;
      state.last = _ability;
      state.sharedSeconds = SharedCooldownSeconds(_ship);
      _ship.cannonSeconds = std::max(_ship.cannonSeconds, state.sharedSeconds); // The same crew does it, so the cannon waits.
      if (_ability == Ability::Vent)
      {
        _ship.shield = std::min(_ship.FullShield(), _ship.shield + VentedShield(_ship));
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
      if (_ability == Ability::Lance)
      {
        const float damage = LANCE_DAMAGE[std::min(state.aimPoints, MAX_AIM_POINTS)] * SkillFactor(_ship.progress, Skill::Lance);
        _fired.push_back(ShotAt(_ship, *_target, ShotKind::Lance, LANCE_UNITS_PER_SECOND, damage));
        state.aimPoints = 0;
        AddHeat(_ship, LANCE_HEAT);
      }
      else
      {
        const float damage = BURNER_DAMAGE * SkillFactor(_ship.progress, Skill::Burner);
        _fired.push_back(ShotAt(_ship, *_target, ShotKind::Burner, BURNER_UNITS_PER_SECOND, damage));
        AddHeat(_ship, BURNER_HEAT);
      }
    }

    void FireCannon(CombatShip& _ship, const AimTarget& _target, std::vector<FiredShot>& _fired)
    {
      AbilityState& state = _ship.abilities;
      _fired.push_back(ShotAt(_ship, _target, ShotKind::Cannon, CANNON_UNITS_PER_SECOND, CannonDamage(_ship)));
      _ship.cannonSeconds = CannonSeconds(_ship);
      _ship.sinceShotSeconds = 0.0F;
      state.last = Ability::Cannon;
      state.aimPoints = std::min<std::uint8_t>(MAX_AIM_POINTS, static_cast<std::uint8_t>(state.aimPoints + 1));
      AddHeat(_ship, CANNON_HEAT);
    }

  } // namespace

  float ReachUnits(const CombatShip& _ship, Ability _ability) noexcept
  {
    return _ability == Ability::Cannon && _ship.fitted.Has(FindKind::ShortCannon) ? SHORT_CANNON_REACH_UNITS : GUN_REACH_UNITS;
  }

  TargetProblem FindTargetProblem(const CombatShip& _ship, Ability _ability, const std::optional<AimTarget>& _target) noexcept
  {
    if (!_target.has_value())
    {
      return TargetProblem::NoTarget;
    }
    const XMVECTOR offset = XMVectorSubtract(XMLoadFloat2(&_target->position), XMLoadFloat2(&_ship.flight.position));
    if (XMVectorGetX(XMVector2Length(offset)) > ReachUnits(_ship, _ability))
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
    case Ability::Cannon:
      return _ship.cannonSeconds;
    case Ability::Jam:
      return state.jamSeconds;
    case Ability::Vent:
      return std::max(state.sharedSeconds, state.ventSeconds);
    default:
      return state.sharedSeconds;
    }
  }

  float CannonDamage(const CombatShip& _ship) noexcept
  {
    return CANNON_DAMAGE * SkillFactor(_ship.progress, Skill::Cannon) *
           (_ship.fitted.Has(FindKind::ShortCannon) ? SHORT_CANNON_DAMAGE : 1.0F);
  }

  float CannonSeconds(const CombatShip& _ship) noexcept
  {
    return CANNON_SECONDS * (_ship.fitted.Has(FindKind::Scanner) ? FLANK_CANNON_FACTOR : 1.0F) *
           (_ship.fitted.Has(FindKind::Radiator) ? RADIATOR_CANNON_FACTOR : 1.0F) * (_ship.isOverheated ? OVERHEATED_FACTOR : 1.0F);
  }

  float SharedCooldownSeconds(const CombatShip& _ship) noexcept
  {
    return SHARED_COOLDOWN_SECONDS * (_ship.isOverheated ? OVERHEATED_FACTOR : 1.0F);
  }

  float VentedShield(const CombatShip& _ship) noexcept
  {
    // As a part of the whole shield, so a stronger one is not harder to fill.
    return _ship.heat * SHIELD_PER_VENTED_HEAT * SkillFactor(_ship.progress, Skill::Vent) * SkillFactor(_ship.progress, Skill::Shields);
  }

  void RewardJam(CombatShip& _ship) noexcept
  {
    _ship.abilities.aimPoints = MAX_AIM_POINTS;
  }

  bool StepShipAbilities(CombatShip& _ship, const BattleCommand& _command, const std::optional<AimTarget>& _target,
                         std::vector<FiredShot>& _fired)
  {
    if (_ship.isPod)
    {
      return false;
    }
    AbilityState& state = _ship.abilities;
    for (float* seconds : {&state.sharedSeconds, &state.ventSeconds, &state.jamSeconds, &state.queuedSeconds, &_ship.cannonSeconds})
    {
      *seconds = std::max(0.0F, *seconds - TICK_SECONDS);
    }
    _ship.sinceShotSeconds += TICK_SECONDS;
    const bool hasRadiator = _ship.fitted.Has(FindKind::Radiator);
    const float cooling = hasRadiator ? RADIATOR_COOLING_PER_SECOND : COOLING_PER_SECOND;
    const float restCooling = hasRadiator ? RADIATOR_REST_COOLING_PER_SECOND : REST_COOLING_PER_SECOND;
    const float factor = _ship.fitted.Has(FindKind::HeatStore) ? HEAT_STORE_COOLING_FACTOR : 1.0F;
    if (!_ship.IsPulling(_command)) // Under load the engine only gets warmer.
    {
      Cool(_ship, factor * (_ship.sinceShotSeconds > REST_AFTER_SECONDS ? restCooling : cooling));
    }

    const TargetProblem problem = FindTargetProblem(_ship, Ability::Lance, _target); // The same for all but the cannon.
    const bool canReach = problem == TargetProblem::None;
    const bool isJamming =
      _command.pressedAbility == Ability::Jam && (canReach || problem == TargetProblem::BesideNose) && state.jamSeconds <= 0.0F;
    if (isJamming)
    {
      state.jamSeconds = JAM_COOLDOWN_SECONDS;
      AddHeat(_ship, JAM_HEAT);
    }

    if (_command.pressedAbility == Ability::Lance || _command.pressedAbility == Ability::Burner || _command.pressedAbility == Ability::Vent)
    {
      state.queued = _command.pressedAbility;
      state.queuedSeconds = QUEUE_SECONDS;
    }
    if (state.queuedSeconds > 0.0F && (state.queued == Ability::Vent || canReach) && WaitSeconds(_ship, state.queued) <= 0.0F)
    {
      Use(_ship, state.queued, _target, _fired);
      state.queuedSeconds = 0.0F;
    }
    if (_command.fire && _target.has_value() && FindTargetProblem(_ship, Ability::Cannon, _target) == TargetProblem::None &&
        _ship.cannonSeconds <= 0.0F)
    {
      FireCannon(_ship, *_target, _fired);
    }
    return isJamming;
  }

} // namespace Game
