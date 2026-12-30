#include "pch.h"

#include "Raider.h"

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
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

constexpr float TICK_SECONDS = 1.0F / static_cast<float>(TICKS_PER_SECOND);
constexpr float RAM_HULL = 96.0F;
constexpr float LURKER_HULL = 56.0F;
constexpr float WARM_AFTER_THRUST_SECONDS = 2.0F;
constexpr float WARM_AFTER_SHOT_SECONDS = 4.0F;
constexpr float ARRIVED_UNITS = 40.0F;

constexpr float CHARGE_RANGE_UNITS = 230.0F;
constexpr float CHARGE_ARC_RADIANS = 0.3F;
constexpr float CHARGE_UNITS_PER_SECOND = 330.0F;
constexpr float WIND_UP_SECONDS = 1.0F; // The warning. Shorter than this, nobody can answer it.
constexpr float CHARGE_SECONDS = 1.1F;
constexpr float DAZED_AFTER_CHARGE_SECONDS = 2.0F;
constexpr float DAZED_AFTER_ROCK_SECONDS = 2.8F;
constexpr float ROCK_DAMAGE = 16.0F;
constexpr std::array<XMFLOAT2, 4> PATROL{{{360.0F, -240.0F}, {470.0F, 230.0F}, {-60.0F, 430.0F}, {-330.0F, -120.0F}}};

constexpr float LURKER_RANGE_UNITS = 170.0F;
constexpr float LURKER_ARC_RADIANS = 0.12F;
constexpr float REST_SECONDS = 2.5F;
constexpr float MOVE_ON_SECONDS = 12.0F;
constexpr float GIVE_UP_SECONDS = 6.0F;
constexpr float HIDE_LIMIT_SECONDS = 7.0F;
constexpr float SHOT_INTERVAL_SECONDS = 0.28F;
constexpr int SHOTS_PER_ATTACK = 5;
constexpr float HIDING_ROCK_RADIUS_UNITS = 15.0F; // Smaller ones hide nothing.
constexpr float HIDING_GAP_UNITS = 20.0F;

FlightTuning TuningOf(RaiderKind _kind) noexcept
{
  FlightTuning tuning;
  tuning.gripPerSecond = 3.0F;
  tuning.maxSpeedUnitsPerSecond = _kind == RaiderKind::Ram ? 105.0F : 135.0F; // Both slower than the Wren, so leaving is always possible.
  tuning.turnRadiansPerSecond = _kind == RaiderKind::Ram ? 1.6F : 2.6F;
  return tuning;
}

float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
}

FlightInput TurnOnly(float _turnRadians) noexcept
{
  constexpr float DEAD_ZONE_RADIANS = 0.04F;
  return {.thrust = false, .brake = true, .turnLeft = _turnRadians<-DEAD_ZONE_RADIANS, .turnRight = _turnRadians> DEAD_ZONE_RADIANS};
}

/// Where to aim so that a bolt or a charge meets the target.
XMVECTOR LeadOf(const ShipState& _ship, const RaiderSenses& _senses, float _speedUnitsPerSecond) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&_ship.position);
  const XMVECTOR target = XMLoadFloat2(&_senses.targetPosition);
  const float seconds = DistanceBetween(here, target) / _speedUnitsPerSecond;
  return XMVectorSubtract(XMVectorMultiplyAdd(XMLoadFloat2(&_senses.targetVelocity), XMVectorReplicate(seconds), target), here);
}

} // namespace

Raider::Raider(RaiderKind _kind, const XMFLOAT2& _position)
  : m_kind(_kind),
    m_tuning(TuningOf(_kind)),
    m_hull(_kind == RaiderKind::Ram ? RAM_HULL : LURKER_HULL)
{
  m_ship.position = _position;
  m_ship.headingRadians = DirectX::XM_PI;
}

float Raider::HullFraction() const noexcept
{
  return std::max(m_hull, 0.0F) / (m_kind == RaiderKind::Ram ? RAM_HULL : LURKER_HULL);
}

bool XM_CALLCONV Raider::IsArmoredAgainst(FXMVECTOR _from) const noexcept
{
  const XMVECTOR toShooter = XMVectorSubtract(_from, XMLoadFloat2(&m_ship.position));
  return m_kind == RaiderKind::Ram && std::abs(TurnTowards(m_ship.headingRadians, toShooter)) < ARMOR_HALF_ARC_RADIANS;
}

void Raider::Hurt(float _damage, const XMFLOAT2& _shooter) noexcept
{
  m_hull -= _damage;
  Hear(_shooter);
}

void Raider::Hear(const XMFLOAT2& _source) noexcept
{
  m_memory = _source;
  m_hasMemory = true;
}

void Raider::EndCharge(float _dazedSeconds) noexcept
{
  m_mode = Mode::Dazed;
  m_modeSeconds = _dazedSeconds;
  XMStoreFloat2(&m_ship.velocity, XMVectorScale(XMLoadFloat2(&m_ship.velocity), 0.2F));
}

void Raider::Enter(Mode _mode) noexcept
{
  m_mode = _mode;
  m_modeSeconds = 0.0F;
}

bool Raider::Step(const RaiderSenses& _senses, std::span<const Rock> _rocks)
{
  if (_senses.isTargetSeen)
  {
    m_memory = _senses.targetPosition;
    m_hasMemory = true;
  }
  m_warmSeconds = std::max(0.0F, m_warmSeconds - TICK_SECONDS);

  bool fires = false;
  const FlightInput input = m_kind == RaiderKind::Ram ? StepRam(_senses, _rocks) : StepLurker(_senses, _rocks, fires);
  if (m_mode == Mode::Charge)
  {
    // A charge is a straight line. Whoever steps aside is safe, and the rocks are not.
    const XMVECTOR velocity = XMVectorScale(DirectionOf(m_ship.headingRadians), CHARGE_UNITS_PER_SECOND);
    XMStoreFloat2(&m_ship.velocity, velocity);
    XMStoreFloat2(&m_ship.position, XMVectorMultiplyAdd(velocity, XMVectorReplicate(TICK_SECONDS), XMLoadFloat2(&m_ship.position)));
    m_ship.isThrusting = true;
  }
  else
  {
    StepFlight(m_ship, input, m_tuning, TICK_SECONDS);
  }
  const bool hasTouchedRock = PushOutOfRocks(m_ship, RADIUS_UNITS, _rocks);
  if (hasTouchedRock && m_mode == Mode::Charge)
  {
    m_hull -= ROCK_DAMAGE;
    EndCharge(DAZED_AFTER_ROCK_SECONDS);
  }

  if (m_ship.isThrusting)
  {
    m_warmSeconds = std::max(m_warmSeconds, WARM_AFTER_THRUST_SECONDS);
  }
  if (fires)
  {
    m_warmSeconds = WARM_AFTER_SHOT_SECONDS;
  }
  return fires;
}

FlightInput Raider::StepRam(const RaiderSenses& _senses, std::span<const Rock> _rocks) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  switch (m_mode)
  {
  case Mode::WindUp:
  {
    m_modeSeconds += TICK_SECONDS;
    if (m_modeSeconds >= WIND_UP_SECONDS)
    {
      Enter(Mode::Charge);
      return {};
    }
    // It follows you while it winds up, but stops a moment before the charge. That moment is yours.
    constexpr float LOCKED_SECONDS = 0.45F;
    const bool isLocked = !_senses.isTargetSeen || m_modeSeconds > WIND_UP_SECONDS - LOCKED_SECONDS;
    return TurnOnly(isLocked ? 0.0F : TurnTowards(m_ship.headingRadians, LeadOf(m_ship, _senses, CHARGE_UNITS_PER_SECOND)));
  }
  case Mode::Charge:
    m_modeSeconds += TICK_SECONDS;
    if (m_modeSeconds >= CHARGE_SECONDS)
    {
      EndCharge(DAZED_AFTER_CHARGE_SECONDS);
    }
    return {};
  case Mode::Dazed:
    m_modeSeconds -= TICK_SECONDS;
    if (m_modeSeconds <= 0.0F)
    {
      Enter(Mode::Search);
    }
    return {.thrust = false, .brake = true, .turnLeft = false, .turnRight = false};
  default:
    break;
  }

  if (_senses.isTargetSeen)
  {
    const XMVECTOR target = XMLoadFloat2(&_senses.targetPosition);
    const float turn = TurnTowards(m_ship.headingRadians, XMVectorSubtract(target, here));
    if (DistanceBetween(here, target) < CHARGE_RANGE_UNITS && std::abs(turn) < CHARGE_ARC_RADIANS)
    {
      Enter(Mode::WindUp);
      return TurnOnly(0.0F);
    }
    return SteerTowards(m_ship, target, _rocks);
  }
  const XMFLOAT2& goal = m_hasMemory ? m_memory : PATROL[m_patrolIndex];
  if (DistanceBetween(here, XMLoadFloat2(&goal)) < ARRIVED_UNITS)
  {
    m_patrolIndex = m_hasMemory ? m_patrolIndex : (m_patrolIndex + 1) % PATROL.size();
    m_hasMemory = false;
  }
  return SteerTowards(m_ship, XMLoadFloat2(&goal), _rocks);
}

void Raider::ChooseRock(std::span<const Rock> _rocks) noexcept
{
  // Near itself, and about a shot away from where it last knew the target. Never the same rock twice in a row.
  float bestScore = 0.0F;
  std::size_t best = _rocks.size();
  for (std::size_t i = 0; i < _rocks.size(); ++i)
  {
    if (_rocks[i].radiusUnits < HIDING_ROCK_RADIUS_UNITS || (m_hasRock && i == m_rockIndex))
    {
      continue;
    }
    const XMVECTOR center = XMLoadFloat2(&_rocks[i].position);
    float score = DistanceBetween(center, XMLoadFloat2(&m_ship.position));
    const XMFLOAT2& interest = m_hasMemory ? m_memory : PATROL[m_patrolIndex];
    score += std::abs(DistanceBetween(center, XMLoadFloat2(&interest)) - LURKER_RANGE_UNITS);
    if (best == _rocks.size() || score < bestScore)
    {
      best = i;
      bestScore = score;
    }
  }
  m_hasRock = best < _rocks.size();
  m_rockIndex = m_hasRock ? best : 0;
}

FlightInput Raider::StepBehindRock(std::span<const Rock> _rocks) const noexcept
{
  if (!m_hasRock)
  {
    return TurnOnly(0.0F);
  }
  // Behind means: with the rock between itself and where the target was last.
  const Rock& rock = _rocks[m_rockIndex];
  const XMVECTOR center = XMLoadFloat2(&rock.position);
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  const XMVECTOR away = XMVector2Normalize(XMVectorSubtract(center, XMLoadFloat2(&m_memory)));
  const XMVECTOR spot = XMVectorMultiplyAdd(away, XMVectorReplicate(rock.radiusUnits + RADIUS_UNITS + HIDING_GAP_UNITS), center);
  constexpr float CLOSE_ENOUGH_UNITS = 22.0F;
  if (DistanceBetween(here, spot) < CLOSE_ENOUGH_UNITS)
  {
    return TurnOnly(TurnTowards(m_ship.headingRadians, XMVectorSubtract(XMLoadFloat2(&m_memory), here)));
  }
  return SteerTowards(m_ship, spot, _rocks);
}

FlightInput Raider::StepLurker(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool& _fires) noexcept
{
  const XMVECTOR here = XMLoadFloat2(&m_ship.position);
  m_modeSeconds += TICK_SECONDS;
  m_shotSeconds = std::max(0.0F, m_shotSeconds - TICK_SECONDS);
  if (!m_hasRock)
  {
    ChooseRock(_rocks);
  }

  if (m_mode == Mode::Hide)
  {
    // The rest starts when it has cooled down, so a commander who follows its heat keeps it from resting.
    const bool isRested = IsCold() && m_modeSeconds > REST_SECONDS;
    if (isRested || m_modeSeconds > HIDE_LIMIT_SECONDS)
    {
      Enter(m_hasMemory ? Mode::Attack : Mode::Search);
      m_shotsLeft = SHOTS_PER_ATTACK;
    }
    return StepBehindRock(_rocks);
  }

  if (m_mode != Mode::Attack)
  {
    if (_senses.isTargetSeen || m_hasMemory)
    {
      Enter(Mode::Attack);
      m_shotsLeft = SHOTS_PER_ATTACK;
    }
    else if (m_modeSeconds > MOVE_ON_SECONDS)
    {
      // Nobody came. It moves on, and is warm on the way, or a commander who waits as well would wait forever.
      m_patrolIndex = (m_patrolIndex + 1) % PATROL.size();
      ChooseRock(_rocks);
      Enter(Mode::Search);
    }
    return StepBehindRock(_rocks);
  }

  if (m_shotsLeft == 0 || m_modeSeconds > GIVE_UP_SECONDS)
  {
    m_hasMemory = m_hasMemory && (_senses.isTargetSeen || m_shotsLeft == 0);
    ChooseRock(_rocks);
    Enter(Mode::Hide);
    return StepBehindRock(_rocks);
  }
  if (!_senses.isTargetSeen || DistanceBetween(here, XMLoadFloat2(&_senses.targetPosition)) > LURKER_RANGE_UNITS)
  {
    return SteerTowards(m_ship, XMLoadFloat2(&m_memory), _rocks);
  }
  const float turn = TurnTowards(m_ship.headingRadians, LeadOf(m_ship, _senses, BOLT_UNITS_PER_SECOND));
  if (std::abs(turn) < LURKER_ARC_RADIANS && m_shotSeconds <= 0.0F)
  {
    _fires = true;
    m_shotSeconds = SHOT_INTERVAL_SECONDS;
    --m_shotsLeft;
  }
  return TurnOnly(turn);
}

} // namespace Game
