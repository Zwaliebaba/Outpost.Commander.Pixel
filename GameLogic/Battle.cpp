#include "pch.h"

#include "Battle.h"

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
using DirectX::XMVectorAdd;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiply;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorRound;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

// Every number of the fight. Starting values, meant to be changed while playing.
constexpr float TICK_SECONDS = 1.0F / static_cast<float>(TICKS_PER_SECOND);
constexpr float START_HEADING_RADIANS = -DirectX::XM_PIDIV4; // To the right of the screen.
constexpr XMFLOAT2 RAM_START{360.0F, -240.0F};
constexpr XMFLOAT2 LURKER_START{-190.0F, 330.0F};
constexpr XMFLOAT2 SECOND_LURKER_START{-420.0F, -300.0F};

constexpr float HULL = 100.0F;
constexpr float SHIELD = 40.0F;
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

constexpr float LANCE_SECONDS = 0.9F;
constexpr float LANCE_HEAT = 30.0F;
constexpr float LANCE_DAMAGE = 48.0F;
constexpr float LANCE_WEAKEST = 0.2F; // Let go at once, it still does something.
constexpr float LANCE_UNITS_PER_SECOND = 800.0F;
constexpr float LANCE_PUSH_UNITS_PER_SECOND = 90.0F;
constexpr float LANCE_TURNING = 0.5F; // The ship turns so much slower while it charges.

constexpr float SLOT_SECONDS = 7.0F;
constexpr float MISSILE_DAMAGE = 30.0F;
constexpr float MISSILE_UNITS_PER_SECOND = 260.0F;
constexpr float MISSILE_TURN_RADIANS_PER_SECOND = 4.0F;
constexpr float MISSILE_RADIUS_UNITS = 3.0F;
constexpr float MISSILE_SECONDS = 4.0F;
constexpr float DAZED_BY_MISSILE_SECONDS = 2.0F;

constexpr float BURST_LASTS_SECONDS = 0.2F;
constexpr float BURST_AGAIN_SECONDS = 0.5F;
constexpr float BURST_UNITS_PER_SECOND = 420.0F;
constexpr float BURST_HEAT = 16.0F;

constexpr float ARMOR_GLANCE = 0.25F; // What a cannon shot still does on armor.
constexpr float OPEN_FACTOR = 1.6F;   // What a hit on an open Raider counts for.
constexpr float SHOT_RADIUS_UNITS = 5.0F;
constexpr float SHOT_REACH_UNITS = 460.0F; // From the ship. Further away nobody sees it.

constexpr float RAIDER_SHOT_DAMAGE = 12.0F;
constexpr float RAIDER_SHOT_SECONDS = 1.3F;
constexpr float RAM_DAMAGE = 45.0F;
constexpr float DAZED_AFTER_HIT_SECONDS = 1.5F;
// Two attacks may overlap, but never begin together. Otherwise no answer is right.
constexpr std::ptrdiff_t ATTACKERS_AT_ONCE = 2;
constexpr float BETWEEN_ATTACKS_SECONDS = 0.8F;

// Seen from how far, by how hot. The same rule holds for both sides.
constexpr float SEEN_COLD_UNITS = 110.0F;
constexpr float SEEN_WARM_UNITS = 240.0F;
constexpr float SEEN_HOT_UNITS = 420.0F;
constexpr float TRACE_UNITS = 700.0F;
constexpr float TRACE_CELL_UNITS = 80.0F; // How roughly a warm Raider is placed that nobody sees.

constexpr float SPARK_UNITS = 5.0F;
constexpr float HIT_UNITS = 9.0F;
constexpr float EXPLOSION_UNITS = 30.0F;
constexpr float BURST_SECONDS = 0.5F;

float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
}

bool HasAnyKey(const BattleCommand& _command) noexcept
{
  const FlightInput& input = _command.input;
  return _command.fire || _command.chargeLance || _command.burst || _command.useSlot || input.thrust || input.brake || input.slideLeft ||
         input.slideRight;
}

/// Turns a vector by at most so much towards another one.
XMVECTOR XM_CALLCONV TurnedTowards(FXMVECTOR _velocity, FXMVECTOR _wanted, float _maxRadians) noexcept
{
  XMFLOAT2 velocity;
  XMStoreFloat2(&velocity, _velocity);
  const float heading = std::atan2(velocity.y, velocity.x);
  const float turn = std::clamp(TurnTowards(heading, _wanted), -_maxRadians, _maxRadians);
  return XMVectorMultiply(DirectionOf(heading + turn), XMVector2Length(_velocity));
}

} // namespace

Battle::Battle()
  : m_rocks(BuildRockField())
{
  Restart();
}

void Battle::Restart()
{
  m_raiders.clear();
  m_raiders.emplace_back(RaiderKind::Ram, RAM_START);
  m_raiders.emplace_back(RaiderKind::Lurker, LURKER_START);
  m_raiders.emplace_back(RaiderKind::Lurker, SECOND_LURKER_START);
  m_tracks = {};
  m_shots.clear();
  m_bursts.clear();
  m_outcome = Outcome::Waiting;
  m_elapsedSeconds = 0.0F;
  m_ship = {};
  m_ship.headingRadians = START_HEADING_RADIANS;
  m_hull = HULL;
  m_shield = SHIELD;
  m_heat = 0.0F;
  m_sinceHurtSeconds = PATCH_PAUSE_SECONDS;
  m_isSeen = false;
  m_isOverheated = false;
  m_cannonSeconds = 0.0F;
  m_sinceShotSeconds = COOLING_AFTER_SECONDS;
  m_lanceSeconds = 0.0F;
  m_slotSeconds = 0.0F;
  m_burstSeconds = 0.0F;
  m_sinceBurstSeconds = BURST_AGAIN_SECONDS;
  m_sinceAttackSeconds = BETWEEN_ATTACKS_SECONDS;
}

void Battle::Step(const BattleCommand& _command)
{
  if (_command.restart)
  {
    Restart();
  }
  if (m_outcome == Outcome::Waiting && HasAnyKey(_command))
  {
    m_outcome = Outcome::Fighting;
  }
  StepBursts();
  if (m_outcome != Outcome::Fighting)
  {
    return;
  }

  m_elapsedSeconds += TICK_SECONDS;
  FlyShip(_command);
  m_isSeen = false;
  m_sinceAttackSeconds += TICK_SECONDS;
  for (Raider& raider : m_raiders)
  {
    if (raider.IsAlive())
    {
      StepRaider(raider);
    }
  }
  UpdateTracks();
  StepGuns(_command);
  StepShots();

  if (m_hull <= 0.0F)
  {
    m_outcome = Outcome::Lost;
    m_bursts.push_back({m_ship.position, EXPLOSION_UNITS, 0.0F});
  }
  else if (std::ranges::none_of(m_raiders, &Raider::IsAlive))
  {
    m_outcome = Outcome::Won;
    UpdateTracks(); // No tick follows that would tell the last one is gone.
  }
}

void Battle::StartBurst(const FlightInput& _input) noexcept
{
  const XMVECTOR nose = DirectionOf(m_ship.headingRadians);
  const float forward = (_input.thrust ? 1.0F : 0.0F) - (_input.brake ? 1.0F : 0.0F);
  const float aside = (_input.slideRight ? 1.0F : 0.0F) - (_input.slideLeft ? 1.0F : 0.0F);
  // Without a direction it goes backwards, away from what the nose points at.
  const float along = forward == 0.0F && aside == 0.0F ? -1.0F : forward;
  const XMVECTOR wanted = XMVectorMultiplyAdd(nose, XMVectorReplicate(along), XMVectorScale(XMVector2Orthogonal(nose), aside));
  XMStoreFloat2(&m_burstVelocity, XMVectorScale(XMVector2Normalize(wanted), BURST_UNITS_PER_SECOND));
  m_burstSeconds = BURST_LASTS_SECONDS;
  m_sinceBurstSeconds = 0.0F;
  AddHeat(BURST_HEAT);
}

void Battle::FlyShip(const BattleCommand& _command)
{
  constexpr float TOO_CLOSE_UNITS = 6.0F; // The mouse is on the ship itself, which says nothing about a direction.
  FlightInput input = _command.input;
  const XMVECTOR toMouse = XMVectorSubtract(XMLoadFloat2(&_command.aimPosition), XMLoadFloat2(&m_ship.position));
  const bool hasDirection = XMVectorGetX(XMVector2Length(toMouse)) > TOO_CLOSE_UNITS;
  input.turn = hasDirection ? TurnFor(TurnTowards(m_ship.headingRadians, toMouse)) : 0.0F;
  input.turn *= m_lanceSeconds > 0.0F ? LANCE_TURNING : 1.0F;

  m_sinceBurstSeconds += TICK_SECONDS;
  if (_command.burst && m_sinceBurstSeconds >= BURST_AGAIN_SECONDS)
  {
    StartBurst(_command.input);
  }
  StepFlight(m_ship, input, FlightTuning{}, TICK_SECONDS);
  if (m_burstSeconds > 0.0F)
  {
    m_burstSeconds -= TICK_SECONDS;
    const XMVECTOR extra = XMVectorSubtract(XMLoadFloat2(&m_burstVelocity), XMLoadFloat2(&m_ship.velocity));
    XMStoreFloat2(&m_ship.position, XMVectorMultiplyAdd(extra, XMVectorReplicate(TICK_SECONDS), XMLoadFloat2(&m_ship.position)));
    m_ship.velocity = m_burstVelocity;
  }
  PushOutOfRocks(m_ship, SHIP_RADIUS_UNITS, m_rocks);

  m_sinceHurtSeconds += TICK_SECONDS;
  if (m_sinceHurtSeconds > SHIELD_PAUSE_SECONDS)
  {
    m_shield = std::min(SHIELD, m_shield + SHIELD_PER_SECOND * TICK_SECONDS);
  }
  if (m_sinceHurtSeconds > PATCH_PAUSE_SECONDS)
  {
    m_hull = std::min(HULL, m_hull + PATCH_PER_SECOND * TICK_SECONDS);
  }
}

void Battle::AddHeat(float _heat) noexcept
{
  m_heat = std::min(FULL_HEAT, m_heat + _heat);
  m_isOverheated = m_isOverheated || m_heat >= FULL_HEAT;
}

void Battle::StepGuns(const BattleCommand& _command)
{
  m_sinceShotSeconds += TICK_SECONDS;
  const float cooling = m_sinceShotSeconds > COOLING_AFTER_SECONDS ? COOLING_PER_SECOND : COOLING_WHILE_FIRING_PER_SECOND;
  m_heat = std::max(0.0F, m_heat - cooling * TICK_SECONDS);
  m_isOverheated = m_isOverheated && m_heat > RECOVERED_BELOW;

  m_slotSeconds = std::max(0.0F, m_slotSeconds - TICK_SECONDS);
  if (_command.useSlot && m_slotSeconds <= 0.0F)
  {
    m_slotSeconds = SLOT_SECONDS;
    LaunchMissile(_command.aimPosition);
  }

  m_cannonSeconds = std::max(0.0F, m_cannonSeconds - TICK_SECONDS);
  if (_command.chargeLance)
  {
    m_lanceSeconds = std::min(LANCE_SECONDS, m_lanceSeconds + TICK_SECONDS);
    return;
  }
  if (m_lanceSeconds > 0.0F)
  {
    const float charge = std::max(m_lanceSeconds / LANCE_SECONDS, LANCE_WEAKEST);
    m_lanceSeconds = 0.0F;
    m_sinceShotSeconds = 0.0F;
    Fire(ShotKind::Lance, AimAlongNose(LANCE_UNITS_PER_SECOND), LANCE_DAMAGE * charge * charge);
    AddHeat(LANCE_HEAT * charge);
    return;
  }
  if (_command.fire && m_cannonSeconds <= 0.0F)
  {
    m_cannonSeconds = m_isOverheated ? STUTTER_SECONDS : CANNON_SECONDS;
    m_sinceShotSeconds = 0.0F;
    Fire(ShotKind::Cannon, AimAlongNose(CANNON_UNITS_PER_SECOND), CANNON_DAMAGE);
    AddHeat(m_isOverheated ? 0.0F : CANNON_HEAT);
  }
}

XMVECTOR Battle::AimAlongNose(float _unitsPerSecond) const noexcept
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  XMVECTOR best = DirectionOf(m_ship.headingRadians);
  float bestTurn = HELP_ARC_RADIANS;
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    if (!IsSeen(i))
    {
      continue;
    }
    // To where it will be. The commander points, the gunner does the rest.
    const ShipState& target = m_raiders[i].Ship();
    const XMVECTOR there = XMLoadFloat2(&target.position);
    const float seconds = DistanceBetween(here, there) / _unitsPerSecond;
    const XMVECTOR meeting = XMVectorMultiplyAdd(XMLoadFloat2(&target.velocity), XMVectorReplicate(seconds), there);
    const XMVECTOR direction = XMVectorSubtract(meeting, here);
    const float turn = std::abs(TurnTowards(m_ship.headingRadians, direction));
    if (turn < bestTurn)
    {
      bestTurn = turn;
      best = XMVector2Normalize(direction);
    }
  }
  return best;
}

void XM_CALLCONV Battle::Fire(ShotKind _kind, FXMVECTOR _direction, float _damage)
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  float unitsPerSecond = CANNON_UNITS_PER_SECOND;
  if (_kind != ShotKind::Cannon)
  {
    unitsPerSecond = _kind == ShotKind::Lance ? LANCE_UNITS_PER_SECOND : MISSILE_UNITS_PER_SECOND;
  }
  LiveShot live;
  live.shot.kind = _kind;
  live.damage = _damage;
  XMStoreFloat2(&live.shot.position, XMVectorMultiplyAdd(_direction, XMVectorReplicate(SHIP_RADIUS_UNITS), here));
  XMStoreFloat2(&live.shot.velocity, XMVectorScale(_direction, unitsPerSecond));
  m_shots.push_back(live);
}

void Battle::LaunchMissile(const XMFLOAT2& _aimPosition)
{
  // It follows the Raider in sight that is nearest to the mouse. Without one it flies straight on.
  std::size_t best = RAIDER_COUNT;
  float bestDistance = std::numeric_limits<float>::max();
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const float distance = DistanceBetween(XMLoadFloat2(&_aimPosition), XMLoadFloat2(&m_raiders[i].Ship().position));
    if (IsSeen(i) && distance < bestDistance)
    {
      best = i;
      bestDistance = distance;
    }
  }
  Fire(ShotKind::Missile, DirectionOf(m_ship.headingRadians), MISSILE_DAMAGE);
  m_shots.back().targetIndex = best;
}

HeatState Battle::Heat() const noexcept
{
  if (m_heat >= HOT_ABOVE)
  {
    return HeatState::Hot;
  }
  return m_heat < COLD_BELOW ? HeatState::Cold : HeatState::Warm;
}

RaiderSenses Battle::SensesOf(const Raider& _raider) const noexcept
{
  const XMVECTOR eye = XMLoadFloat2(&_raider.Ship().position);
  const HeatState heat = Heat();
  float range = heat == HeatState::Warm ? SEEN_WARM_UNITS : SEEN_HOT_UNITS;
  if (heat == HeatState::Cold)
  {
    range = SEEN_COLD_UNITS;
  }
  const XMVECTOR ship = XMLoadFloat2(&m_ship.position);
  const bool isSeen = DistanceBetween(eye, ship) < range && FindRockBetween(eye, ship, m_rocks) == nullptr;
  return isSeen ? RaiderSenses{.isTargetSeen = true, .targetPosition = m_ship.position, .targetVelocity = m_ship.velocity} : RaiderSenses{};
}

void Battle::StepRaider(Raider& _raider)
{
  const RaiderSenses senses = SensesOf(_raider);
  m_isSeen = m_isSeen || senses.isTargetSeen;
  const auto attackerCount = std::ranges::count_if(m_raiders, [](const Raider& _r) { return _r.IsAlive() && _r.IsAttacking(); });
  const bool wasAttacking = _raider.IsAttacking();
  const bool mayAttack = attackerCount < ATTACKERS_AT_ONCE && m_sinceAttackSeconds > BETWEEN_ATTACKS_SECONDS;
  const bool fires = _raider.Step(senses, m_rocks, mayAttack);
  m_sinceAttackSeconds = _raider.IsAttacking() && !wasAttacking ? 0.0F : m_sinceAttackSeconds;
  if (fires)
  {
    const XMVECTOR nose = DirectionOf(_raider.Ship().headingRadians);
    LiveShot live;
    live.shot.kind = ShotKind::Raider;
    XMStoreFloat2(&live.shot.position,
                  XMVectorMultiplyAdd(nose, XMVectorReplicate(Raider::RADIUS_UNITS), XMLoadFloat2(&_raider.Ship().position)));
    XMStoreFloat2(&live.shot.velocity, XMVectorScale(nose, Raider::BOLT_UNITS_PER_SECOND));
    m_shots.push_back(live);
  }
  if (!_raider.IsAlive()) // It charged into a rock once too often.
  {
    m_bursts.push_back({_raider.Ship().position, EXPLOSION_UNITS, 0.0F});
    return;
  }

  const XMVECTOR there = XMLoadFloat2(&_raider.Ship().position);
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  if (DistanceBetween(here, there) >= SHIP_RADIUS_UNITS + Raider::RADIUS_UNITS)
  {
    return;
  }
  const XMVECTOR away = XMVector2Normalize(XMVectorSubtract(here, there));
  XMStoreFloat2(&m_ship.position, XMVectorMultiplyAdd(away, XMVectorReplicate(SHIP_RADIUS_UNITS + Raider::RADIUS_UNITS), there));
  if (_raider.IsCharging())
  {
    constexpr float KNOCK_UNITS_PER_SECOND = 130.0F;
    XMStoreFloat2(&m_ship.velocity, XMVectorScale(away, KNOCK_UNITS_PER_SECOND));
    HurtShip(RAM_DAMAGE);
    _raider.Daze(DAZED_AFTER_HIT_SECONDS);
    m_bursts.push_back({m_ship.position, HIT_UNITS, 0.0F});
  }
}

void Battle::HurtShip(float _damage) noexcept
{
  m_sinceHurtSeconds = 0.0F;
  const float absorbed = std::min(m_shield, _damage);
  m_shield -= absorbed;
  m_hull -= _damage - absorbed;
}

void Battle::HurtRaider(Raider& _raider, float _damage)
{
  _raider.Hurt(_damage, m_ship.position);
  if (!_raider.IsAlive())
  {
    m_bursts.push_back({_raider.Ship().position, EXPLOSION_UNITS, 0.0F});
  }
}

void Battle::UpdateTracks()
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const Raider& raider = m_raiders[i];
    Track& track = m_tracks[i];
    if (!raider.IsAlive())
    {
      track.state = ContactState::Destroyed;
      continue;
    }
    const XMVECTOR there = XMLoadFloat2(&raider.Ship().position);
    const float distance = DistanceBetween(here, there);
    const Rock* rock = FindRockBetween(there, here, m_rocks); // The one next to the Raider, not the one next to the ship.
    const bool isInSight = rock == nullptr && distance < (raider.IsCold() ? SEEN_COLD_UNITS : SEEN_HOT_UNITS);
    if (isInSight)
    {
      track = {.state = ContactState::Seen, .position = raider.Ship().position, .isIdentified = true, .hasPosition = true};
      continue;
    }
    if (!raider.IsCold() && distance < TRACE_UNITS)
    {
      // Warm things show through rocks and from far away, but only roughly: as the rock they are behind, or as a place nearby.
      const XMVECTOR rough = XMVectorScale(XMVectorRound(XMVectorScale(there, 1.0F / TRACE_CELL_UNITS)), TRACE_CELL_UNITS);
      track.state = ContactState::Trace;
      XMStoreFloat2(&track.position, rock != nullptr ? XMLoadFloat2(&rock->position) : rough);
      track.hasPosition = true;
      continue;
    }
    // Nothing now. The chart keeps the last place, until the commander can see that it is empty.
    const XMVECTOR last = XMLoadFloat2(&track.position);
    const bool isEmpty = DistanceBetween(here, last) < SEEN_COLD_UNITS && FindRockBetween(here, last, m_rocks) == nullptr;
    track.hasPosition = track.hasPosition && !isEmpty;
    track.state = track.hasPosition ? ContactState::LastKnown : ContactState::Unknown;
  }
}

void Battle::GuideMissile(LiveShot& _missile) const noexcept
{
  if (_missile.targetIndex >= RAIDER_COUNT || !m_raiders[_missile.targetIndex].IsAlive())
  {
    return;
  }
  const XMVECTOR here = XMLoadFloat2(&_missile.shot.position);
  const XMVECTOR there = XMLoadFloat2(&m_raiders[_missile.targetIndex].Ship().position);
  const XMVECTOR wanted = DirectionAround(here, there, MISSILE_RADIUS_UNITS, m_rocks);
  const XMVECTOR velocity = XMLoadFloat2(&_missile.shot.velocity);
  XMStoreFloat2(&_missile.shot.velocity, TurnedTowards(velocity, wanted, MISSILE_TURN_RADIANS_PER_SECOND * TICK_SECONDS));
}

bool Battle::Hit(const LiveShot& _live)
{
  const Shot& shot = _live.shot;
  const XMVECTOR position = XMLoadFloat2(&shot.position);
  for (const Rock& rock : m_rocks)
  {
    if (DistanceBetween(position, XMLoadFloat2(&rock.position)) < rock.radiusUnits)
    {
      m_bursts.push_back({shot.position, SPARK_UNITS, 0.0F});
      return true;
    }
  }
  if (shot.kind == ShotKind::Raider)
  {
    if (DistanceBetween(position, XMLoadFloat2(&m_ship.position)) >= SHIP_RADIUS_UNITS)
    {
      return false;
    }
    HurtShip(RAIDER_SHOT_DAMAGE);
    m_bursts.push_back({shot.position, HIT_UNITS, 0.0F});
    return true;
  }
  for (Raider& raider : m_raiders)
  {
    const float distance = DistanceBetween(position, XMLoadFloat2(&raider.Ship().position));
    if (!raider.IsAlive() || distance >= Raider::RADIUS_UNITS + SHOT_RADIUS_UNITS)
    {
      continue;
    }
    // Where the shot came from decides about armor, not where it ended up.
    const XMVECTOR source = XMVectorSubtract(position, XMLoadFloat2(&shot.velocity));
    const bool isGlancing = shot.kind == ShotKind::Cannon && raider.IsArmoredAgainst(source);
    const float factor = (isGlancing ? ARMOR_GLANCE : 1.0F) * (raider.IsOpen() ? OPEN_FACTOR : 1.0F);
    const bool isHeavy = shot.kind != ShotKind::Cannon;
    m_bursts.push_back({shot.position, isGlancing ? SPARK_UNITS : HIT_UNITS * (isHeavy ? 2.0F : 1.0F), 0.0F});
    if (shot.kind == ShotKind::Missile && raider.IsAttacking())
    {
      raider.Daze(DAZED_BY_MISSILE_SECONDS);
    }
    if (shot.kind == ShotKind::Lance)
    {
      raider.Push(XMVectorScale(XMVector2Normalize(XMLoadFloat2(&shot.velocity)), LANCE_PUSH_UNITS_PER_SECOND));
    }
    HurtRaider(raider, _live.damage * factor);
    return true;
  }
  return false;
}

void Battle::StepShots()
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  std::erase_if(m_shots,
                [&](LiveShot& _live)
                {
                  GuideMissile(_live);
                  Shot& shot = _live.shot;
                  const XMVECTOR step = XMVectorScale(XMLoadFloat2(&shot.velocity), TICK_SECONDS);
                  XMStoreFloat2(&shot.position, XMVectorAdd(XMLoadFloat2(&shot.position), step));
                  shot.ageSeconds += TICK_SECONDS;
                  const bool isSpent = shot.kind == ShotKind::Missile && shot.ageSeconds > MISSILE_SECONDS;
                  const bool isOver = shot.kind == ShotKind::Raider && shot.ageSeconds > RAIDER_SHOT_SECONDS;
                  return isSpent || isOver || Hit(_live) || DistanceBetween(XMLoadFloat2(&shot.position), here) > SHOT_REACH_UNITS;
                });
}

void Battle::StepBursts()
{
  std::erase_if(m_bursts,
                [](Burst& _burst)
                {
                  _burst.ageSeconds += TICK_SECONDS;
                  return _burst.ageSeconds > BURST_SECONDS;
                });
}

BattleSnapshot Battle::Snapshot() const
{
  BattleSnapshot snapshot;
  snapshot.outcome = m_outcome;
  snapshot.elapsedSeconds = m_elapsedSeconds;
  snapshot.ship = m_ship;
  snapshot.hullFraction = std::max(m_hull, 0.0F) / HULL;
  snapshot.shieldFraction = m_shield / SHIELD;
  snapshot.heatFraction = m_heat / FULL_HEAT;
  snapshot.heatState = Heat();
  snapshot.isSeen = m_isSeen;
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const Track& track = m_tracks[i];
    Contact& contact = snapshot.contacts[i];
    contact.state = track.state;
    if (track.isIdentified || track.state == ContactState::Destroyed)
    {
      contact.kind = m_raiders[i].Kind();
    }
    if (track.state != ContactState::Unknown)
    {
      contact.position = track.position;
    }
    if (track.state == ContactState::Seen)
    {
      const Raider& raider = m_raiders[i];
      contact.headingRadians = raider.Ship().headingRadians;
      contact.hullFraction = raider.HullFraction();
      contact.isThrusting = raider.Ship().isThrusting;
      contact.isOpen = raider.IsOpen();
      contact.sinceHitSeconds = raider.SinceHitSeconds();
    }
  }
  snapshot.isOverheated = m_isOverheated;
  snapshot.lanceFraction = m_lanceSeconds / LANCE_SECONDS;
  snapshot.slotFraction = 1.0F - m_slotSeconds / SLOT_SECONDS;
  snapshot.sinceHurtSeconds = m_sinceHurtSeconds;
  for (const Raider& raider : m_raiders)
  {
    // Also of a Raider that is out of sight. What hits you must have been announced.
    const std::optional<DangerMark> mark = raider.IsAlive() ? raider.Danger(m_rocks) : std::nullopt;
    if (mark.has_value())
    {
      snapshot.marks.push_back(*mark);
    }
  }
  for (const LiveShot& live : m_shots)
  {
    snapshot.shots.push_back(live.shot);
  }
  snapshot.bursts = m_bursts;
  return snapshot;
}

} // namespace Game
