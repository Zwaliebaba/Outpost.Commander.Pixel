#include "pch.h"

#include "FlightCourse.h"

namespace Game
{

using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2AngleBetweenVectors;
using DirectX::XMVector2Dot;
using DirectX::XMVector2Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

constexpr float TICK_SECONDS = 1.0F / static_cast<float>(TICKS_PER_SECOND);
constexpr float ORBIT_RADIANS_PER_SECOND = 0.6F;
constexpr float START_HEADING_RADIANS = -DirectX::XM_PIDIV4; // To the right of the screen.
constexpr float BOUNCE = 0.4F;

} // namespace

FlightCourse::FlightCourse()
  : m_rocks(BuildRockField())
{
  Restart();
}

void FlightCourse::Restart() noexcept
{
  m_ship = {};
  m_ship.headingRadians = START_HEADING_RADIANS;
  m_scannedCount = 0;
  m_hitCount = 0;
  m_isScanning = false;
  m_isTouchingRock = false;
  m_scanSeconds = 0.0F;
  m_elapsedSeconds = 0.0F;
  m_orbitSeconds = 0.0F;
}

XMVECTOR FlightCourse::BeaconPosition(std::size_t _index) const noexcept
{
  const BeaconOrbit& orbit = BeaconOrbits()[_index];
  return XMVectorMultiplyAdd(DirectionOf(m_orbitSeconds * ORBIT_RADIANS_PER_SECOND), XMVectorReplicate(orbit.radiusUnits),
                             XMLoadFloat2(&orbit.center));
}

FlightSnapshot FlightCourse::Snapshot() const noexcept
{
  FlightSnapshot snapshot;
  snapshot.ship = m_ship;
  for (std::size_t i = 0; i < BEACON_COUNT; ++i)
  {
    XMStoreFloat2(&snapshot.beaconPositions[i], BeaconPosition(i));
  }
  snapshot.scannedCount = m_scannedCount;
  snapshot.hitCount = m_hitCount;
  snapshot.isScanning = m_isScanning;
  snapshot.scanFraction = m_scanSeconds / SCAN_SECONDS;
  snapshot.elapsedSeconds = m_elapsedSeconds;
  snapshot.bestSeconds = m_bestSeconds;
  return snapshot;
}

void FlightCourse::Step(const FlightCommand& _command) noexcept
{
  if (_command.restart)
  {
    Restart();
  }
  m_orbitSeconds += TICK_SECONDS;
  StepFlight(m_ship, _command.input, m_tuning, TICK_SECONDS);
  Collide();

  // The clock starts with the first key, not with the window.
  const FlightInput& input = _command.input;
  const bool isSteering = input.thrust || input.brake || input.turnLeft || input.turnRight;
  if (!IsFinished() && (m_elapsedSeconds > 0.0F || isSteering))
  {
    m_elapsedSeconds += TICK_SECONDS;
    Scan();
  }
}

void FlightCourse::Collide() noexcept
{
  XMVECTOR position = XMLoadFloat2(&m_ship.position);
  XMVECTOR velocity = XMLoadFloat2(&m_ship.velocity);
  bool isTouching = false;
  for (const Rock& rock : m_rocks)
  {
    const XMVECTOR center = XMLoadFloat2(&rock.position);
    const XMVECTOR offset = XMVectorSubtract(position, center);
    const float distance = XMVectorGetX(XMVector2Length(offset));
    const float reach = rock.radiusUnits + SHIP_RADIUS_UNITS;
    if (distance >= reach || distance <= 0.0F)
    {
      continue;
    }
    isTouching = true;
    const XMVECTOR away = XMVectorScale(offset, 1.0F / distance);
    position = XMVectorMultiplyAdd(away, XMVectorReplicate(reach), center);
    const float inward = XMVectorGetX(XMVector2Dot(velocity, away));
    if (inward < 0.0F)
    {
      velocity = XMVectorSubtract(velocity, XMVectorScale(away, inward * (1.0F + BOUNCE)));
    }
  }
  XMStoreFloat2(&m_ship.position, position);
  XMStoreFloat2(&m_ship.velocity, velocity);
  if (isTouching && !m_isTouchingRock && !IsFinished())
  {
    ++m_hitCount; // Sliding along a rock is one hit, not a hundred.
  }
  m_isTouchingRock = isTouching;
}

void FlightCourse::Scan() noexcept
{
  const XMVECTOR toBeacon = XMVectorSubtract(BeaconPosition(m_scannedCount), XMLoadFloat2(&m_ship.position));
  const float distance = XMVectorGetX(XMVector2Length(toBeacon));
  const float angle = XMVectorGetX(XMVector2AngleBetweenVectors(DirectionOf(m_ship.headingRadians), toBeacon));
  m_isScanning = distance <= SCAN_RANGE_UNITS && angle <= SCAN_HALF_ARC_RADIANS;
  m_scanSeconds = m_isScanning ? m_scanSeconds + TICK_SECONDS : std::max(0.0F, m_scanSeconds - TICK_SECONDS);
  if (m_scanSeconds < SCAN_SECONDS)
  {
    return;
  }
  m_scanSeconds = 0.0F;
  m_isScanning = false;
  ++m_scannedCount;
  if (IsFinished())
  {
    m_bestSeconds = m_bestSeconds > 0.0F ? std::min(m_bestSeconds, m_elapsedSeconds) : m_elapsedSeconds;
  }
}

} // namespace Game
