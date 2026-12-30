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

// Heat goes to where gain and cooling meet: 45 on thrust alone.
constexpr float FULL_HEAT = 100.0F;
constexpr float COOLING_PER_SECOND = 0.2F;
constexpr float THRUST_HEAT_PER_SECOND = 9.0F;
constexpr float COLD_BELOW = 25.0F;
constexpr float HOT_ABOVE = 70.0F;

struct WeaponRule
{
  float cooldownSeconds;
  float heat;
  float damage;
  float unitsPerSecond;
};
constexpr std::array<WeaponRule, WEAPON_COUNT> WEAPONS{{
  {0.35F, 4.0F, 8.0F, 430.0F},
  {3.0F, 14.0F, 32.0F, 700.0F},
  {6.0F, 8.0F, 30.0F, 260.0F},
  {8.0F, 3.0F, 45.0F, 0.0F},
}};
constexpr float BETWEEN_SHOTS_SECONDS = 0.15F; // So that holding every key is not one big shot.
constexpr float ARMOR_GLANCE = 0.25F;          // What a cannon shot still does on armor.
constexpr float SHOT_RADIUS_UNITS = 4.0F;
constexpr float SHOT_REACH_UNITS = 460.0F; // From the ship. Further away nobody sees it.
constexpr float MISSILE_TURN_RADIANS_PER_SECOND = 4.0F;
constexpr float MISSILE_RADIUS_UNITS = 3.0F;
constexpr float MISSILE_SECONDS = 4.0F;
constexpr float DAZED_BY_MISSILE_SECONDS = 2.0F;
constexpr float MINE_ARMED_SECONDS = 0.4F;
constexpr float MINE_SECONDS = 25.0F;
constexpr float MINE_REACH_UNITS = 26.0F;

constexpr float RAIDER_SHOT_DAMAGE = 10.0F;
constexpr float RAM_DAMAGE = 30.0F;
constexpr float DAZED_AFTER_HIT_SECONDS = 2.0F;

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

constexpr std::size_t IndexOf(Weapon _weapon) noexcept
{
  return static_cast<std::size_t>(_weapon);
}

ShotKind KindOf(Weapon _weapon) noexcept
{
  switch (_weapon)
  {
  case Weapon::Lance:
    return ShotKind::Lance;
  case Weapon::Missile:
    return ShotKind::Missile;
  default:
    return ShotKind::Cannon;
  }
}

float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
}

bool HasAnyKey(const BattleCommand& _command) noexcept
{
  const FlightInput& input = _command.input;
  const bool isFiring = std::ranges::any_of(_command.fire, [](bool _isHeld) { return _isHeld; });
  return isFiring || _command.lockNext || input.thrust || input.brake || input.turnLeft || input.turnRight;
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
  m_mines.clear();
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
  m_lockedIndex = RAIDER_COUNT;
  m_cooldownSeconds.fill(0.0F);
  m_sinceShotSeconds = BETWEEN_SHOTS_SECONDS;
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
  FlyShip(_command.input);
  m_isSeen = false;
  for (Raider& raider : m_raiders)
  {
    if (raider.IsAlive())
    {
      StepRaider(raider);
    }
  }
  UpdateTracks();
  UpdateLock(_command);
  StepGuns(_command);
  StepShots();
  StepMines();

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

void Battle::FlyShip(const FlightInput& _input)
{
  StepFlight(m_ship, _input, FlightTuning{}, TICK_SECONDS);
  PushOutOfRocks(m_ship, SHIP_RADIUS_UNITS, m_rocks);

  m_heat += (m_ship.isThrusting ? THRUST_HEAT_PER_SECOND : 0.0F) * TICK_SECONDS;
  m_heat -= m_heat * COOLING_PER_SECOND * TICK_SECONDS;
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

void Battle::UpdateLock(const BattleCommand& _command) noexcept
{
  if (m_lockedIndex < RAIDER_COUNT)
  {
    const ContactState state = m_tracks[m_lockedIndex].state;
    if (state == ContactState::Unknown || state == ContactState::Destroyed)
    {
      m_lockedIndex = RAIDER_COUNT;
    }
  }
  if (_command.lockNext)
  {
    const std::size_t first = m_lockedIndex < RAIDER_COUNT ? m_lockedIndex + 1 : 0;
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const std::size_t index = (first + i) % RAIDER_COUNT;
      if (IsSeen(index))
      {
        m_lockedIndex = index;
        break;
      }
    }
  }

  // A click takes the nearest one in sight to the click. A gun key without a target in sight takes the nearest one to the ship: a
  // key must never do nothing while there is something to hit.
  const bool wantsToFire = std::ranges::any_of(_command.fire, [](bool _isHeld) { return _isHeld; });
  const bool hasTarget = m_lockedIndex < RAIDER_COUNT && IsSeen(m_lockedIndex);
  if (!_command.lockNearest && (hasTarget || !wantsToFire))
  {
    return;
  }
  const XMVECTOR place = XMLoadFloat2(_command.lockNearest ? &_command.lockPosition : &m_ship.position);
  float bestDistance = std::numeric_limits<float>::max();
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const float distance = DistanceBetween(place, XMLoadFloat2(&m_raiders[i].Ship().position));
    if (IsSeen(i) && distance < bestDistance)
    {
      m_lockedIndex = i;
      bestDistance = distance;
    }
  }
}

LockState Battle::Lock() const noexcept
{
  if (m_lockedIndex >= RAIDER_COUNT)
  {
    return LockState::None;
  }
  if (!IsSeen(m_lockedIndex))
  {
    return LockState::NotSeen;
  }
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  const XMVECTOR there = XMLoadFloat2(&m_raiders[m_lockedIndex].Ship().position);
  return FindRockBetween(here, there, m_rocks) != nullptr ? LockState::RockInTheWay : LockState::Clear;
}

void Battle::StepGuns(const BattleCommand& _command)
{
  m_sinceShotSeconds += TICK_SECONDS;
  const bool hasTarget = m_lockedIndex < RAIDER_COUNT && IsSeen(m_lockedIndex);
  // The slowest gun first. Whoever holds two keys wants the strong one as soon as it is ready.
  for (std::size_t i = WEAPON_COUNT; i-- > 0;)
  {
    m_cooldownSeconds[i] = std::max(0.0F, m_cooldownSeconds[i] - TICK_SECONDS);
    const auto weapon = static_cast<Weapon>(i);
    const bool isReady = m_cooldownSeconds[i] <= 0.0F && m_sinceShotSeconds >= BETWEEN_SHOTS_SECONDS;
    if (_command.fire[i] && isReady && (hasTarget || weapon == Weapon::Mine))
    {
      Fire(weapon);
    }
  }
}

void Battle::Fire(Weapon _weapon)
{
  const WeaponRule& rule = WEAPONS[IndexOf(_weapon)];
  m_cooldownSeconds[IndexOf(_weapon)] = rule.cooldownSeconds;
  m_sinceShotSeconds = 0.0F;
  m_heat = std::min(FULL_HEAT, m_heat + rule.heat);
  if (_weapon == Weapon::Mine)
  {
    m_mines.push_back({m_ship.position, 0.0F});
    return;
  }

  // The guns aim at where the target will be. Flying well is the commander's part, this is the gunner's.
  const ShipState& target = m_raiders[m_lockedIndex].Ship();
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  const XMVECTOR there = XMLoadFloat2(&target.position);
  const float seconds = DistanceBetween(here, there) / rule.unitsPerSecond;
  const XMVECTOR meeting = XMVectorMultiplyAdd(XMLoadFloat2(&target.velocity), XMVectorReplicate(seconds), there);
  const XMVECTOR direction = XMVector2Normalize(XMVectorSubtract(meeting, here));
  LiveShot live;
  live.shot.kind = KindOf(_weapon);
  live.targetIndex = _weapon == Weapon::Missile ? m_lockedIndex : RAIDER_COUNT;
  XMStoreFloat2(&live.shot.position, XMVectorMultiplyAdd(direction, XMVectorReplicate(SHIP_RADIUS_UNITS), here));
  XMStoreFloat2(&live.shot.velocity, XMVectorScale(direction, rule.unitsPerSecond));
  m_shots.push_back(live);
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
  if (_raider.Step(senses, m_rocks))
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
    _raider.EndCharge(DAZED_AFTER_HIT_SECONDS);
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

bool Battle::Hit(const Shot& _shot)
{
  const XMVECTOR position = XMLoadFloat2(&_shot.position);
  for (const Rock& rock : m_rocks)
  {
    if (DistanceBetween(position, XMLoadFloat2(&rock.position)) < rock.radiusUnits)
    {
      m_bursts.push_back({_shot.position, SPARK_UNITS, 0.0F});
      return true;
    }
  }
  if (_shot.kind == ShotKind::Raider)
  {
    if (DistanceBetween(position, XMLoadFloat2(&m_ship.position)) >= SHIP_RADIUS_UNITS)
    {
      return false;
    }
    HurtShip(RAIDER_SHOT_DAMAGE);
    m_bursts.push_back({_shot.position, HIT_UNITS, 0.0F});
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
    const XMVECTOR source = XMVectorSubtract(position, XMLoadFloat2(&_shot.velocity));
    const bool isGlancing = _shot.kind == ShotKind::Cannon && raider.IsArmoredAgainst(source);
    Weapon weapon = Weapon::Cannon;
    if (_shot.kind != ShotKind::Cannon)
    {
      weapon = _shot.kind == ShotKind::Lance ? Weapon::Lance : Weapon::Missile;
    }
    m_bursts.push_back({_shot.position, isGlancing ? SPARK_UNITS : HIT_UNITS, 0.0F});
    if (weapon == Weapon::Missile && (raider.IsWindingUp() || raider.IsCharging()))
    {
      raider.EndCharge(DAZED_BY_MISSILE_SECONDS);
    }
    HurtRaider(raider, WEAPONS[IndexOf(weapon)].damage * (isGlancing ? ARMOR_GLANCE : 1.0F));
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
                  return isSpent || Hit(shot) || DistanceBetween(XMLoadFloat2(&shot.position), here) > SHOT_REACH_UNITS;
                });
}

void Battle::StepMines()
{
  std::erase_if(m_mines,
                [&](Mine& _mine)
                {
                  _mine.ageSeconds += TICK_SECONDS;
                  for (Raider& raider : m_raiders)
                  {
                    const float distance = DistanceBetween(XMLoadFloat2(&_mine.position), XMLoadFloat2(&raider.Ship().position));
                    if (raider.IsAlive() && _mine.ageSeconds > MINE_ARMED_SECONDS && distance < MINE_REACH_UNITS)
                    {
                      m_bursts.push_back({_mine.position, EXPLOSION_UNITS, 0.0F});
                      HurtRaider(raider, WEAPONS[IndexOf(Weapon::Mine)].damage);
                      return true;
                    }
                  }
                  return _mine.ageSeconds > MINE_SECONDS;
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
      contact.isCharging = raider.IsWindingUp() || raider.IsCharging();
    }
  }
  snapshot.lockedIndex = m_lockedIndex;
  snapshot.lock = Lock();
  for (std::size_t i = 0; i < WEAPON_COUNT; ++i)
  {
    snapshot.cooldownFractions[i] = m_cooldownSeconds[i] / WEAPONS[i].cooldownSeconds;
  }
  for (const LiveShot& live : m_shots)
  {
    snapshot.shots.push_back(live.shot);
  }
  snapshot.mines = m_mines;
  snapshot.bursts = m_bursts;
  return snapshot;
}

} // namespace Game
