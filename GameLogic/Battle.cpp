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
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

// Every number of the fight. Starting values, meant to be changed while playing.
constexpr float TICK_SECONDS = 1.0F / static_cast<float>(TICKS_PER_SECOND);
constexpr float START_HEADING_RADIANS = -DirectX::XM_PIDIV4; // To the right of the screen.
constexpr XMFLOAT2 RAM_START{360.0F, -240.0F};
constexpr XMFLOAT2 LURKER_START{-190.0F, 330.0F};

constexpr float HULL = 100.0F;
constexpr float SHIELD = 40.0F;
constexpr float SHIELD_PER_SECOND = 5.0F;
constexpr float SHIELD_PAUSE_SECONDS = 4.0F;
constexpr float SLOT_HEALTH = 40.0F;
constexpr float SLOT_DAMAGED_BELOW = 21.0F;
constexpr float ENGINE_OFF_THRUST = 0.25F;
constexpr float ENGINE_DAMAGED_THRUST = 0.5F;
constexpr float ENGINE_OFF_SPEED = 0.45F;
constexpr float ENGINE_DAMAGED_SPEED = 0.7F;

// Heat goes to where gain and cooling meet: 45 on thrust alone, full within seconds when the cannon fires as well.
constexpr float FULL_HEAT = 100.0F;
constexpr float COOLING_PER_SECOND = 0.2F;
constexpr float THRUST_HEAT_PER_SECOND = 9.0F;
constexpr float SHOT_HEAT = 7.0F;
constexpr float HEAVY_SHOT_HEAT = 20.0F;
constexpr float COLD_BELOW = 25.0F;
constexpr float HOT_ABOVE = 70.0F;
constexpr float OVERHEATED_SECONDS = 5.0F;
constexpr float HEAT_AFTER_OVERHEATING = 60.0F;

constexpr float RELOAD_SECONDS = 0.35F;
constexpr float BOLT_UNITS_PER_SECOND = 380.0F;
constexpr float SHOT_DAMAGE = 8.0F;
constexpr float HEAVY_SHOT_DAMAGE = 28.0F;
constexpr float RAIDER_BOLT_DAMAGE = 9.0F;
constexpr float RAM_DAMAGE = 30.0F;
constexpr float DAZED_AFTER_HIT_SECONDS = 2.0F;
constexpr float BOLT_REACH_UNITS = 460.0F; // From the ship. Further away nobody sees it.

// Seen from how far, by how hot. The same rule holds for both sides.
constexpr float SEEN_COLD_UNITS = 110.0F;
constexpr float SEEN_WARM_UNITS = 240.0F;
constexpr float SEEN_HOT_UNITS = 420.0F;
constexpr float TRACE_UNITS = 280.0F;
constexpr float FOCUS_UNITS = 480.0F;
constexpr float FOCUS_SECONDS = 6.0F;
constexpr float FOCUS_HEAT = 20.0F;         // A focused scanner shouts. Looking far away makes you easier to see,
constexpr float FOCUS_HEARD_UNITS = 700.0F; // and every Raider this near hears where you are.

constexpr std::array<float, STATION_COUNT> ORDER_SECONDS{6.0F, 3.0F, 1.5F, 3.0F};
constexpr float PATCH_HULL = 20.0F;
constexpr std::uint32_t DECOY_COUNT = 2;
constexpr float DECOY_SECONDS = 9.0F;
constexpr float DECOY_RADIUS_UNITS = 9.0F;

constexpr float SPARK_UNITS = 5.0F;
constexpr float HIT_UNITS = 9.0F;
constexpr float EXPLOSION_UNITS = 30.0F;
constexpr float BURST_SECONDS = 0.5F;

constexpr std::size_t IndexOf(Station _station) noexcept
{
  return static_cast<std::size_t>(_station);
}

float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
}

SlotState StateOf(float _health) noexcept
{
  if (_health <= 0.0F)
  {
    return SlotState::Off;
  }
  return _health < SLOT_DAMAGED_BELOW ? SlotState::Damaged : SlotState::Working;
}

bool HasAnyKey(const BattleCommand& _command) noexcept
{
  const FlightInput& input = _command.input;
  const bool hasOrder = std::ranges::any_of(_command.orders, [](bool _isOrdered) { return _isOrdered; });
  return hasOrder || input.thrust || input.brake || input.turnLeft || input.turnRight || _command.nextTarget || _command.toggleFire;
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
  m_tracks = {};
  m_bolts.clear();
  m_bursts.clear();
  m_outcome = Outcome::Waiting;
  m_elapsedSeconds = 0.0F;
  m_ship = {};
  m_ship.headingRadians = START_HEADING_RADIANS;
  m_hull = HULL;
  m_shield = SHIELD;
  m_heat = 0.0F;
  m_cannonHealth = SLOT_HEALTH;
  m_engineHealth = SLOT_HEALTH;
  m_overheatedSeconds = 0.0F;
  m_sinceHurtSeconds = SHIELD_PAUSE_SECONDS;
  m_reloadSeconds = 0.0F;
  m_isHoldingFire = false;
  m_isHeavyShotReady = false;
  m_isSeen = false;
  m_markedIndex = RAIDER_COUNT;
  m_orderSeconds.fill(-1.0F);
  m_focusSeconds = 0.0F;
  m_decoyCount = DECOY_COUNT;
  m_decoySeconds = 0.0F;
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
  StepOrders(_command);
  m_isSeen = false;
  for (Raider& raider : m_raiders)
  {
    if (raider.IsAlive())
    {
      StepRaider(raider);
    }
  }
  UpdateTracks();
  MarkTarget(_command.nextTarget);
  m_isHoldingFire = m_isHoldingFire != _command.toggleFire;
  StepCannon();
  StepBolts();

  if (m_hull <= 0.0F)
  {
    m_outcome = Outcome::Lost;
    m_bursts.push_back({m_ship.position, EXPLOSION_UNITS, 0.0F});
  }
  else if (std::ranges::none_of(m_raiders, &Raider::IsAlive))
  {
    m_outcome = Outcome::Won;
  }
}

void Battle::FlyShip(const FlightInput& _input)
{
  FlightTuning tuning;
  const SlotState engine = StateOf(m_engineHealth);
  if (engine != SlotState::Working)
  {
    tuning.thrustUnitsPerSecondSquared *= engine == SlotState::Off ? ENGINE_OFF_THRUST : ENGINE_DAMAGED_THRUST;
    tuning.maxSpeedUnitsPerSecond *= engine == SlotState::Off ? ENGINE_OFF_SPEED : ENGINE_DAMAGED_SPEED;
  }
  StepFlight(m_ship, _input, tuning, TICK_SECONDS);
  PushOutOfRocks(m_ship, SHIP_RADIUS_UNITS, m_rocks);

  m_heat += (m_ship.isThrusting ? THRUST_HEAT_PER_SECOND : 0.0F) * TICK_SECONDS;
  m_heat -= m_heat * COOLING_PER_SECOND * TICK_SECONDS;
  if (m_overheatedSeconds > 0.0F)
  {
    m_overheatedSeconds -= TICK_SECONDS;
    m_heat = std::max(m_heat, HEAT_AFTER_OVERHEATING); // It stays warm until the cannon is back.
  }
  m_sinceHurtSeconds += TICK_SECONDS;
  if (m_sinceHurtSeconds > SHIELD_PAUSE_SECONDS)
  {
    m_shield = std::min(SHIELD, m_shield + SHIELD_PER_SECOND * TICK_SECONDS);
  }
}

void Battle::StepOrders(const BattleCommand& _command)
{
  m_focusSeconds = std::max(0.0F, m_focusSeconds - TICK_SECONDS);
  m_decoySeconds = std::max(0.0F, m_decoySeconds - TICK_SECONDS);
  for (std::size_t i = 0; i < STATION_COUNT; ++i)
  {
    if (_command.orders[i])
    {
      const bool isPossible = i != IndexOf(Station::Cargo) || m_decoyCount > 0;
      m_orderSeconds[i] = m_orderSeconds[i] < 0.0F && isPossible ? 0.0F : -1.0F;
    }
    if (m_orderSeconds[i] < 0.0F)
    {
      continue;
    }
    m_orderSeconds[i] += TICK_SECONDS;
    if (m_orderSeconds[i] >= ORDER_SECONDS[i])
    {
      m_orderSeconds[i] = -1.0F;
      FinishOrder(static_cast<Station>(i));
    }
  }
}

void Battle::FinishOrder(Station _station)
{
  switch (_station)
  {
  case Station::Repair:
    // In flight a slot comes back to damaged, never to working. With no slot off, the crew patches the hull.
    if (m_engineHealth <= 0.0F)
    {
      m_engineHealth = SLOT_DAMAGED_BELOW - 1.0F;
    }
    else if (m_cannonHealth <= 0.0F)
    {
      m_cannonHealth = SLOT_DAMAGED_BELOW - 1.0F;
    }
    else
    {
      m_hull = std::min(HULL, m_hull + PATCH_HULL);
    }
    break;
  case Station::Weapons:
    m_isHeavyShotReady = true;
    break;
  case Station::Cargo:
    --m_decoyCount;
    m_decoySeconds = DECOY_SECONDS;
    m_decoyPosition = m_ship.position;
    break;
  case Station::Scanner:
    m_focusSeconds = FOCUS_SECONDS;
    m_heat = std::min(FULL_HEAT, m_heat + FOCUS_HEAT);
    for (Raider& raider : m_raiders)
    {
      if (DistanceBetween(XMLoadFloat2(&raider.Ship().position), XMLoadFloat2(&m_ship.position)) < FOCUS_HEARD_UNITS)
      {
        raider.Hear(m_ship.position);
      }
    }
    break;
  }
}

HeatState Battle::Heat() const noexcept
{
  if (m_overheatedSeconds > 0.0F)
  {
    return HeatState::Overheated;
  }
  if (m_heat >= HOT_ABOVE)
  {
    return HeatState::Hot;
  }
  return m_heat < COLD_BELOW ? HeatState::Cold : HeatState::Warm;
}

RaiderSenses Battle::SensesOf(const Raider& _raider) const noexcept
{
  // The decoy burns hotter than any ship, so it always wins.
  const XMVECTOR eye = XMLoadFloat2(&_raider.Ship().position);
  const XMVECTOR decoy = XMLoadFloat2(&m_decoyPosition);
  if (m_decoySeconds > 0.0F && DistanceBetween(eye, decoy) < SEEN_HOT_UNITS && FindRockBetween(eye, decoy, m_rocks) == nullptr)
  {
    return {.isTargetSeen = true, .targetPosition = m_decoyPosition, .targetVelocity = {}};
  }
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
  const bool isLured =
    m_decoySeconds > 0.0F && senses.targetPosition.x == m_decoyPosition.x && senses.targetPosition.y == m_decoyPosition.y;
  m_isSeen = m_isSeen || (senses.isTargetSeen && !isLured);
  if (_raider.Step(senses, m_rocks))
  {
    const XMVECTOR nose = DirectionOf(_raider.Ship().headingRadians);
    Bolt bolt{.position = {}, .velocity = {}, .isHostile = true, .isHeavy = false};
    XMStoreFloat2(&bolt.position,
                  XMVectorMultiplyAdd(nose, XMVectorReplicate(Raider::RADIUS_UNITS), XMLoadFloat2(&_raider.Ship().position)));
    XMStoreFloat2(&bolt.velocity, XMVectorScale(nose, Raider::BOLT_UNITS_PER_SECOND));
    m_bolts.push_back(bolt);
  }
  if (!_raider.IsAlive()) // It charged into a rock once too often.
  {
    m_bursts.push_back({_raider.Ship().position, EXPLOSION_UNITS, 0.0F});
    return;
  }

  const XMVECTOR there = XMLoadFloat2(&_raider.Ship().position);
  if (m_decoySeconds > 0.0F && _raider.IsCharging() &&
      DistanceBetween(there, XMLoadFloat2(&m_decoyPosition)) < Raider::RADIUS_UNITS + DECOY_RADIUS_UNITS)
  {
    m_decoySeconds = 0.0F;
    m_bursts.push_back({m_decoyPosition, HIT_UNITS, 0.0F});
  }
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
    HurtShip(RAM_DAMAGE, _raider.Ship().position);
    _raider.EndCharge(DAZED_AFTER_HIT_SECONDS);
    m_bursts.push_back({m_ship.position, HIT_UNITS, 0.0F});
  }
}

void Battle::HurtShip(float _damage, const XMFLOAT2& _from) noexcept
{
  m_sinceHurtSeconds = 0.0F;
  const float absorbed = std::min(m_shield, _damage);
  m_shield -= absorbed;
  const float rest = _damage - absorbed;
  m_hull -= rest;

  // The slot on the side that was hit goes down with the hull.
  const XMVECTOR toSource = XMVectorSubtract(XMLoadFloat2(&_from), XMLoadFloat2(&m_ship.position));
  const float side = std::abs(TurnTowards(m_ship.headingRadians, toSource));
  if (side < DirectX::XM_PIDIV4)
  {
    m_cannonHealth = std::max(0.0F, m_cannonHealth - rest);
  }
  else if (side > DirectX::XM_PI - DirectX::XM_PIDIV4)
  {
    m_engineHealth = std::max(0.0F, m_engineHealth - rest);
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
    const Rock* rock = FindRockBetween(here, there, m_rocks);
    const bool isInSight = rock == nullptr && distance < (raider.IsCold() ? SEEN_COLD_UNITS : SEEN_HOT_UNITS);
    if (isInSight || (m_focusSeconds > 0.0F && distance < FOCUS_UNITS))
    {
      track = {.state = ContactState::Seen, .position = raider.Ship().position, .isIdentified = true, .hasPosition = true};
      continue;
    }
    if (rock != nullptr && !raider.IsCold() && distance < TRACE_UNITS)
    {
      track.state = ContactState::Trace;
      track.position = rock->position;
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

void Battle::MarkTarget(bool _wantsNext)
{
  const auto canMark = [this](std::size_t _index)
  { return m_tracks[_index].state != ContactState::Unknown && m_tracks[_index].state != ContactState::Destroyed; };
  if (m_markedIndex < RAIDER_COUNT && !canMark(m_markedIndex))
  {
    m_markedIndex = RAIDER_COUNT;
  }
  if (m_markedIndex < RAIDER_COUNT && !_wantsNext)
  {
    return;
  }
  const std::size_t first = m_markedIndex < RAIDER_COUNT ? m_markedIndex + 1 : 0;
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const std::size_t index = (first + i) % RAIDER_COUNT;
    if (canMark(index))
    {
      m_markedIndex = index;
      return;
    }
  }
}

XMVECTOR Battle::CannonDirection(const Raider& _target) const noexcept
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  const XMVECTOR there = XMLoadFloat2(&_target.Ship().position);
  const float seconds = DistanceBetween(here, there) / BOLT_UNITS_PER_SECOND;
  const XMVECTOR meeting = XMVectorMultiplyAdd(XMLoadFloat2(&_target.Ship().velocity), XMVectorReplicate(seconds), there);
  return XMVector2Normalize(XMVectorSubtract(meeting, here));
}

AimState Battle::Aim() const noexcept
{
  if (StateOf(m_cannonHealth) == SlotState::Off || m_overheatedSeconds > 0.0F)
  {
    return AimState::CannonOff;
  }
  if (m_markedIndex >= RAIDER_COUNT)
  {
    return AimState::NoTarget;
  }
  if (m_tracks[m_markedIndex].state != ContactState::Seen)
  {
    return AimState::NotSeen;
  }
  const Raider& target = m_raiders[m_markedIndex];
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  const XMVECTOR there = XMLoadFloat2(&target.Ship().position);
  if (DistanceBetween(here, there) > CANNON_RANGE_UNITS)
  {
    return AimState::OutOfRange;
  }
  if (std::abs(TurnTowards(m_ship.headingRadians, CannonDirection(target))) > CANNON_HALF_ARC_RADIANS)
  {
    return AimState::OutOfArc;
  }
  if (FindRockBetween(here, there, m_rocks) != nullptr)
  {
    return AimState::Blocked;
  }
  if (m_isHoldingFire)
  {
    return AimState::HoldingFire;
  }
  return target.IsArmoredAgainst(here) ? AimState::Armored : AimState::OnTarget;
}

void Battle::StepCannon()
{
  m_reloadSeconds = std::max(0.0F, m_reloadSeconds - TICK_SECONDS);
  const AimState aim = Aim();
  const bool isAiming = m_orderSeconds[IndexOf(Station::Weapons)] >= 0.0F; // The gunner cannot do two things at once.
  if (m_reloadSeconds > 0.0F || isAiming || (aim != AimState::OnTarget && aim != AimState::Armored))
  {
    return;
  }
  // The heavy shot waits for a side it can hurt. A commander who gave three seconds for it should not lose it on armor.
  if (m_isHeavyShotReady && aim == AimState::Armored)
  {
    return;
  }

  const XMVECTOR direction = CannonDirection(m_raiders[m_markedIndex]);
  Bolt bolt{.position = {}, .velocity = {}, .isHostile = false, .isHeavy = m_isHeavyShotReady};
  XMStoreFloat2(&bolt.position, XMVectorMultiplyAdd(direction, XMVectorReplicate(SHIP_RADIUS_UNITS), XMLoadFloat2(&m_ship.position)));
  XMStoreFloat2(&bolt.velocity, XMVectorScale(direction, BOLT_UNITS_PER_SECOND));
  m_bolts.push_back(bolt);

  m_heat += m_isHeavyShotReady ? HEAVY_SHOT_HEAT : SHOT_HEAT;
  m_isHeavyShotReady = false;
  m_reloadSeconds = StateOf(m_cannonHealth) == SlotState::Damaged ? 2.0F * RELOAD_SECONDS : RELOAD_SECONDS;
  if (m_heat >= FULL_HEAT)
  {
    m_heat = FULL_HEAT;
    m_overheatedSeconds = OVERHEATED_SECONDS;
  }
}

bool Battle::HitWithBolt(const Bolt& _bolt)
{
  const XMVECTOR position = XMLoadFloat2(&_bolt.position);
  for (const Rock& rock : m_rocks)
  {
    if (DistanceBetween(position, XMLoadFloat2(&rock.position)) < rock.radiusUnits)
    {
      m_bursts.push_back({_bolt.position, SPARK_UNITS, 0.0F});
      return true;
    }
  }
  if (_bolt.isHostile)
  {
    if (m_decoySeconds > 0.0F && DistanceBetween(position, XMLoadFloat2(&m_decoyPosition)) < DECOY_RADIUS_UNITS)
    {
      m_decoySeconds = 0.0F;
      m_bursts.push_back({m_decoyPosition, HIT_UNITS, 0.0F});
      return true;
    }
    if (DistanceBetween(position, XMLoadFloat2(&m_ship.position)) >= SHIP_RADIUS_UNITS)
    {
      return false;
    }
    HurtShip(RAIDER_BOLT_DAMAGE, _bolt.position);
    m_bursts.push_back({_bolt.position, HIT_UNITS, 0.0F});
    return true;
  }
  for (Raider& raider : m_raiders)
  {
    if (!raider.IsAlive() || DistanceBetween(position, XMLoadFloat2(&raider.Ship().position)) >= Raider::RADIUS_UNITS)
    {
      continue;
    }
    // Where the bolt came from decides, not where it ended up.
    const XMVECTOR source = XMVectorSubtract(position, XMLoadFloat2(&_bolt.velocity));
    const bool isStopped = raider.IsArmoredAgainst(source);
    const float shotDamage = _bolt.isHeavy ? HEAVY_SHOT_DAMAGE : SHOT_DAMAGE;
    raider.Hurt(isStopped ? 0.0F : shotDamage, m_ship.position);
    m_bursts.push_back({_bolt.position, isStopped ? SPARK_UNITS : HIT_UNITS, 0.0F});
    if (!raider.IsAlive())
    {
      m_bursts.push_back({raider.Ship().position, EXPLOSION_UNITS, 0.0F});
    }
    return true;
  }
  return false;
}

void Battle::StepBolts()
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  std::erase_if(m_bolts,
                [&](Bolt& _bolt)
                {
                  const XMVECTOR step = XMVectorScale(XMLoadFloat2(&_bolt.velocity), TICK_SECONDS);
                  XMStoreFloat2(&_bolt.position, XMVectorAdd(XMLoadFloat2(&_bolt.position), step));
                  return HitWithBolt(_bolt) || DistanceBetween(XMLoadFloat2(&_bolt.position), here) > BOLT_REACH_UNITS;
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
  snapshot.cannon = StateOf(m_cannonHealth);
  snapshot.engine = StateOf(m_engineHealth);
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
  snapshot.markedIndex = m_markedIndex;
  snapshot.aim = Aim();
  snapshot.isHeavyShotReady = m_isHeavyShotReady;
  for (std::size_t i = 0; i < STATION_COUNT; ++i)
  {
    snapshot.orderFractions[i] = std::max(0.0F, m_orderSeconds[i]) / ORDER_SECONDS[i];
  }
  snapshot.focusSeconds = m_focusSeconds;
  snapshot.decoyCount = m_decoyCount;
  snapshot.isDecoyOut = m_decoySeconds > 0.0F;
  snapshot.decoyPosition = m_decoyPosition;
  snapshot.bolts = m_bolts;
  snapshot.bursts = m_bursts;
  return snapshot;
}

} // namespace Game
