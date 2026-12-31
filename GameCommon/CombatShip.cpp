#include "pch.h"

#include "CombatShip.h"

#include "Obstacles.h"

namespace Game
{

using DirectX::FXMVECTOR;
using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Length;
using DirectX::XMVector2Normalize;
using DirectX::XMVector2Orthogonal;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

// Every number of the ship and its guns. Starting values, meant to be changed while playing.
constexpr float SHIELD_PER_SECOND = 5.0F;
constexpr float SHIELD_PAUSE_SECONDS = 4.0F;
// The crew patches the hull by itself, as long as nobody hits it.
constexpr float PATCH_PAUSE_SECONDS = 6.0F;
constexpr float PATCH_PER_SECOND = 2.5F;

// Heat is the one limit on everything that fights. Shooting and dodging both cost it.
constexpr float FULL_HEAT = 100.0F;
constexpr float COOLING_PER_SECOND = 26.0F;
constexpr float COOLING_AFTER_SECONDS = 0.35F; // Without a shot.
constexpr float COOLING_WHILE_FIRING_PER_SECOND = 5.0F;
constexpr float COLD_BELOW = 25.0F;
constexpr float HOT_ABOVE = 70.0F;
constexpr float RECOVERED_BELOW = 25.0F;

constexpr float CANNON_SECONDS = 0.15F;
constexpr float STUTTER_SECONDS = 0.7F; // When overheated. It never stops: a button that does nothing feels broken.
constexpr float CANNON_HEAT = 3.6F;
constexpr float CANNON_DAMAGE = 7.0F;
constexpr float CANNON_UNITS_PER_SECOND = 470.0F;
constexpr float HELP_ARC_RADIANS = 0.2F; // So close to the nose, a shot goes to the Raider instead.

// The gunners fire slower and hit almost always. The ship loses most of this heat between two shots, so it is above all the lance and the
// burst that bring other Raiders.
constexpr float GUNNER_SECONDS = 0.8F;
constexpr float GUNNER_HEAT = 14.0F;
constexpr float GUNNER_DAMAGE = 18.0F;

constexpr float LANCE_SECONDS = 0.9F;
constexpr float LANCE_HEAT = 30.0F;
constexpr float LANCE_DAMAGE = 48.0F;
constexpr float LANCE_WEAKEST = 0.2F; // Let go at once, it still does something.
constexpr float LANCE_UNITS_PER_SECOND = 800.0F;
constexpr float LANCE_TURNING = 0.5F; // The ship turns so much slower while it charges.

constexpr float SLOT_SECONDS = 7.0F;
constexpr float MISSILE_DAMAGE = 30.0F;
constexpr float MISSILE_UNITS_PER_SECOND = 260.0F;

// What the two finds change.
constexpr float RADIATOR_COOLING_PER_SECOND = 44.0F;
constexpr float RADIATOR_COOLING_WHILE_FIRING_PER_SECOND = 13.0F;
constexpr float FLANK_CANNON_SECONDS = 0.19F;
constexpr float FLANK_UNITS = 7.0F;

// With something heavy on board. Just faster than a Ram, so running stays possible. The burst stays as it is, or no mark could be left.
constexpr float LOADED_SPEED = 0.7F;
constexpr float LOADED_THRUST = 0.55F;
constexpr float LOADED_TURNING = 0.75F;

constexpr float BURST_LASTS_SECONDS = 0.2F;
constexpr float BURST_AGAIN_SECONDS = 0.5F;
constexpr float BURST_UNITS_PER_SECOND = 420.0F;
constexpr float BURST_HEAT = 16.0F;

float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
}

void StartBurst(CombatShip& _ship, const FlightInput& _input) noexcept
{
  const XMVECTOR nose = DirectionOf(_ship.flight.headingRadians);
  const float forward = (_input.thrust ? 1.0F : 0.0F) - (_input.brake || _input.reverse ? 1.0F : 0.0F);
  const float aside = (_input.slideRight ? 1.0F : 0.0F) - (_input.slideLeft ? 1.0F : 0.0F);
  // Without a direction it goes backwards, away from what the nose points at.
  const float along = forward == 0.0F && aside == 0.0F ? -1.0F : forward;
  const XMVECTOR wanted = XMVectorMultiplyAdd(nose, XMVectorReplicate(along), XMVectorScale(XMVector2Orthogonal(nose), aside));
  XMStoreFloat2(&_ship.burstVelocity, XMVectorScale(XMVector2Normalize(wanted), BURST_UNITS_PER_SECOND));
  _ship.burstSeconds = BURST_LASTS_SECONDS;
  _ship.sinceBurstSeconds = 0.0F;
  AddHeat(_ship, BURST_HEAT);
}

/// To where it will be. The commander points, the gunner does the rest.
XMVECTOR LeadOn(const ShipState& _flight, const AimTarget& _target, float _unitsPerSecond) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&_flight.position);
  const XMVECTOR there = XMLoadFloat2(&_target.position);
  const float seconds = DistanceBetween(here, there) / _unitsPerSecond;
  const XMVECTOR meeting = XMVectorMultiplyAdd(XMLoadFloat2(&_target.velocity), XMVectorReplicate(seconds), there);
  return XMVectorSubtract(meeting, here);
}

/// The nose, or the Raider that is almost in front of it.
XMVECTOR AimAlongNose(const ShipState& _flight, std::span<const AimTarget> _targets, float _unitsPerSecond) noexcept
{
  XMVECTOR best = DirectionOf(_flight.headingRadians);
  float bestTurn = HELP_ARC_RADIANS;
  for (const AimTarget& target : _targets)
  {
    const XMVECTOR direction = LeadOn(_flight, target, _unitsPerSecond);
    const float turn = std::abs(TurnTowards(_flight.headingRadians, direction));
    if (turn < bestTurn)
    {
      bestTurn = turn;
      best = XMVector2Normalize(direction);
    }
  }
  return best;
}

FiredShot XM_CALLCONV Fire(const CombatShip& _ship, ShotKind _kind, FXMVECTOR _direction, float _damage) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&_ship.flight.position);
  float unitsPerSecond = CANNON_UNITS_PER_SECOND;
  if (_kind != ShotKind::Cannon)
  {
    unitsPerSecond = _kind == ShotKind::Lance ? LANCE_UNITS_PER_SECOND : MISSILE_UNITS_PER_SECOND;
  }
  FiredShot fired;
  fired.shot.kind = _kind;
  fired.damage = _damage;
  const float aside = _kind == ShotKind::Cannon && _ship.hasScanner ? FLANK_UNITS : 0.0F;
  const XMVECTOR gun = XMVectorMultiplyAdd(XMVector2Orthogonal(_direction), XMVectorReplicate(aside), here);
  XMStoreFloat2(&fired.shot.position, XMVectorMultiplyAdd(_direction, XMVectorReplicate(CombatShip::RADIUS_UNITS), gun));
  XMStoreFloat2(&fired.shot.velocity, XMVectorScale(_direction, unitsPerSecond));
  return fired;
}

/// The heat, the special slot and the lance. Returns true when the lance keeps the cannon from firing.
bool StepHeavyGuns(CombatShip& _ship, const BattleCommand& _command, std::span<const AimTarget> _targets, std::vector<FiredShot>& _fired)
{
  _ship.sinceShotSeconds += TICK_SECONDS;
  const float restCooling = _ship.hasRadiator ? RADIATOR_COOLING_PER_SECOND : COOLING_PER_SECOND;
  const float fireCooling = _ship.hasRadiator ? RADIATOR_COOLING_WHILE_FIRING_PER_SECOND : COOLING_WHILE_FIRING_PER_SECOND;
  Cool(_ship, _ship.sinceShotSeconds > COOLING_AFTER_SECONDS ? restCooling : fireCooling);

  _ship.slotSeconds = std::max(0.0F, _ship.slotSeconds - TICK_SECONDS);
  if (_command.useSlot && _ship.slotSeconds <= 0.0F)
  {
    _ship.slotSeconds = SLOT_SECONDS;
    _fired.push_back(Fire(_ship, ShotKind::Missile, DirectionOf(_ship.flight.headingRadians), MISSILE_DAMAGE));
  }

  _ship.cannonSeconds = std::max(0.0F, _ship.cannonSeconds - TICK_SECONDS);
  if (_command.chargeLance)
  {
    _ship.lanceSeconds = std::min(LANCE_SECONDS, _ship.lanceSeconds + TICK_SECONDS);
    return true;
  }
  if (_ship.lanceSeconds > 0.0F)
  {
    const float charge = std::max(_ship.lanceSeconds / LANCE_SECONDS, LANCE_WEAKEST);
    _ship.lanceSeconds = 0.0F;
    _ship.sinceShotSeconds = 0.0F;
    _fired.push_back(
      Fire(_ship, ShotKind::Lance, AimAlongNose(_ship.flight, _targets, LANCE_UNITS_PER_SECOND), LANCE_DAMAGE * charge * charge));
    AddHeat(_ship, LANCE_HEAT * charge);
    return true;
  }
  return false;
}

FlightTuning TuningOf(const CombatShip& _ship) noexcept
{
  FlightTuning tuning;
  if (_ship.isLoaded)
  {
    tuning.maxSpeedUnitsPerSecond *= LOADED_SPEED;
    tuning.reverseUnitsPerSecond *= LOADED_SPEED;
    tuning.slideUnitsPerSecond *= LOADED_SPEED;
    tuning.thrustUnitsPerSecondSquared *= LOADED_THRUST;
    tuning.slideUnitsPerSecondSquared *= LOADED_THRUST;
    tuning.turnRadiansPerSecond *= LOADED_TURNING;
  }
  return tuning;
}

} // namespace

void AddHeat(CombatShip& _ship, float _heat) noexcept
{
  _ship.heat = std::min(FULL_HEAT, _ship.heat + _heat);
  _ship.isOverheated = _ship.isOverheated || _ship.heat >= FULL_HEAT;
}

void Cool(CombatShip& _ship, float _heatPerSecond) noexcept
{
  _ship.heat = std::max(0.0F, _ship.heat - _heatPerSecond * TICK_SECONDS);
  _ship.isOverheated = _ship.isOverheated && _ship.heat > RECOVERED_BELOW;
}

void StepShipFlight(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _rocks) noexcept
{
  constexpr float TOO_CLOSE_UNITS = 6.0F; // The mouse is on the ship itself, which says nothing about a direction.
  FlightInput input = _command.input;
  if (_command.work)
  {
    input = {.brake = true};
  }
  const XMVECTOR toMouse = XMVectorSubtract(XMLoadFloat2(&_command.aimPosition), XMLoadFloat2(&_ship.flight.position));
  const bool hasDirection = XMVectorGetX(XMVector2Length(toMouse)) > TOO_CLOSE_UNITS;
  input.turn = hasDirection ? TurnFor(TurnTowards(_ship.flight.headingRadians, toMouse)) : 0.0F;
  input.turn *= _ship.lanceSeconds > 0.0F ? LANCE_TURNING : 1.0F;

  _ship.sinceBurstSeconds += TICK_SECONDS;
  if (_command.burst && _ship.sinceBurstSeconds >= BURST_AGAIN_SECONDS)
  {
    StartBurst(_ship, _command.input);
  }
  StepFlight(_ship.flight, input, TuningOf(_ship), TICK_SECONDS);
  if (_ship.burstSeconds > 0.0F)
  {
    _ship.burstSeconds -= TICK_SECONDS;
    const XMVECTOR extra = XMVectorSubtract(XMLoadFloat2(&_ship.burstVelocity), XMLoadFloat2(&_ship.flight.velocity));
    XMStoreFloat2(&_ship.flight.position,
                  XMVectorMultiplyAdd(extra, XMVectorReplicate(TICK_SECONDS), XMLoadFloat2(&_ship.flight.position)));
    _ship.flight.velocity = _ship.burstVelocity;
  }
  PushOutOfRocks(_ship.flight, CombatShip::RADIUS_UNITS, _rocks);

  _ship.sinceHurtSeconds += TICK_SECONDS;
  if (_ship.sinceHurtSeconds > SHIELD_PAUSE_SECONDS)
  {
    _ship.shield = std::min(CombatShip::FULL_SHIELD, _ship.shield + SHIELD_PER_SECOND * TICK_SECONDS);
  }
  if (_ship.sinceHurtSeconds > PATCH_PAUSE_SECONDS)
  {
    _ship.hull = std::min(CombatShip::FULL_HULL, _ship.hull + PATCH_PER_SECOND * TICK_SECONDS);
  }
}

void StepShipGuns(CombatShip& _ship, const BattleCommand& _command, std::span<const AimTarget> _targets, std::vector<FiredShot>& _fired)
{
  if (StepHeavyGuns(_ship, _command, _targets, _fired))
  {
    return;
  }
  if (_command.fire && _ship.cannonSeconds <= 0.0F)
  {
    const float loadSeconds = _ship.hasScanner ? FLANK_CANNON_SECONDS : CANNON_SECONDS;
    _ship.cannonSeconds = _ship.isOverheated ? STUTTER_SECONDS : loadSeconds;
    _ship.sinceShotSeconds = 0.0F;
    _fired.push_back(Fire(_ship, ShotKind::Cannon, AimAlongNose(_ship.flight, _targets, CANNON_UNITS_PER_SECOND), CANNON_DAMAGE));
    AddHeat(_ship, _ship.isOverheated ? 0.0F : CANNON_HEAT);
  }
}

GunBearing BearingOf(const ShipState& _ship, const XMFLOAT2& _place) noexcept
{
  const XMVECTOR offset = XMVectorSubtract(XMLoadFloat2(&_place), XMLoadFloat2(&_ship.position));
  if (XMVectorGetX(XMVector2Length(offset)) > GUNNER_REACH_UNITS)
  {
    return GunBearing::TooFar;
  }
  return std::abs(TurnTowards(_ship.headingRadians, offset)) > GUNNER_HALF_ARC_RADIANS ? GunBearing::OutsideArc : GunBearing::Ready;
}

void StepShipGunners(CombatShip& _ship, const BattleCommand& _command, const std::optional<AimTarget>& _target,
                     std::vector<FiredShot>& _fired)
{
  if (!_command.fire)
  {
    _ship.lanceSeconds = 0.0F; // Safe guns let nothing go, also not what was already charged.
  }
  BattleCommand command = _command;
  command.chargeLance = _command.chargeLance && _command.fire;
  const std::span<const AimTarget> targets = _target.has_value() ? std::span<const AimTarget>(&*_target, 1) : std::span<const AimTarget>{};
  if (StepHeavyGuns(_ship, command, targets, _fired) || !_command.fire || !_target.has_value() || _ship.cannonSeconds > 0.0F ||
      BearingOf(_ship.flight, _target->position) != GunBearing::Ready)
  {
    return;
  }
  constexpr float FLANK_FACTOR = FLANK_CANNON_SECONDS / CANNON_SECONDS;
  const float loadSeconds = GUNNER_SECONDS * (_ship.hasScanner ? FLANK_FACTOR : 1.0F);
  _ship.cannonSeconds = _ship.isOverheated ? 2.0F * loadSeconds : loadSeconds;
  _ship.sinceShotSeconds = 0.0F;
  const XMVECTOR direction = XMVector2Normalize(LeadOn(_ship.flight, *_target, CANNON_UNITS_PER_SECOND));
  _fired.push_back(Fire(_ship, ShotKind::Cannon, direction, GUNNER_DAMAGE));
  AddHeat(_ship, _ship.isOverheated ? 0.0F : GUNNER_HEAT);
}

bool HasAnyKey(const BattleCommand& _command) noexcept
{
  const FlightInput& input = _command.input;
  return _command.heldAbilities != 0 || _command.pressedAbility != Ability::None || _command.fire || _command.chargeLance ||
         _command.burst || _command.useSlot || input.thrust || input.brake || input.reverse || input.slideLeft || input.slideRight;
}

float CombatShip::HullFraction() const noexcept
{
  return std::max(hull, 0.0F) / FULL_HULL;
}

float CombatShip::ShieldFraction() const noexcept
{
  return shield / FULL_SHIELD;
}

float CombatShip::HeatFraction() const noexcept
{
  return heat / FULL_HEAT;
}

float CombatShip::LanceFraction() const noexcept
{
  return lanceSeconds / LANCE_SECONDS;
}

float CombatShip::SlotFraction() const noexcept
{
  return 1.0F - slotSeconds / SLOT_SECONDS;
}

HeatState CombatShip::Heat() const noexcept
{
  if (heat >= HOT_ABOVE)
  {
    return HeatState::Hot;
  }
  return heat < COLD_BELOW ? HeatState::Cold : HeatState::Warm;
}

} // namespace Game
