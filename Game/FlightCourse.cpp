#include "pch.h"

#include "FlightCourse.h"

#include "SpriteSheet.h"

namespace Game
{

namespace
{

constexpr float ORBIT_RADIANS_PER_SECOND = 0.6F;
constexpr float START_HEADING_RADIANS = -std::numbers::pi_v<float> / 4.0F; // To the right of the screen.
constexpr float BOUNCE = 0.4F;

constexpr std::array<Beacon, FlightCourse::BEACON_COUNT> BEACONS{{
  {{260.0F, -230.0F}, 0.0F},
  {{560.0F, -120.0F}, 0.0F},
  {{640.0F, 260.0F}, 45.0F},
  {{330.0F, 420.0F}, 0.0F},
  {{-60.0F, 610.0F}, 60.0F},
  {{-420.0F, 380.0F}, 0.0F},
  {{-470.0F, -90.0F}, 60.0F},
  {{-120.0F, -330.0F}, 75.0F},
}};

/// A small generator with a fixed seed, so that every run meets the same rocks and times can be compared.
class RockDice
{
public:
  [[nodiscard]] float Between(float _low, float _high) noexcept
  {
    m_state = m_state * 1664525U + 1013904223U;
    return _low + (_high - _low) * (static_cast<float>(m_state >> 8U) / 16777216.0F);
  }

private:
  std::uint32_t m_state = 20261230U;
};

} // namespace

FlightCourse::FlightCourse()
{
  PlaceRocks();
  Restart();
}

void FlightCourse::PlaceRocks()
{
  constexpr std::uint32_t ATTEMPTS = 900;
  constexpr std::size_t ROCK_COUNT = 110;
  constexpr float FIELD_UNITS = 900.0F;
  constexpr float GAP_UNITS = 34.0F; // Wide enough for the Wren, narrow enough to notice.
  constexpr float START_CLEAR_UNITS = 90.0F;
  constexpr float BEACON_CLEAR_UNITS = 40.0F;

  RockDice dice;
  for (std::uint32_t attempt = 0; attempt < ATTEMPTS && m_rocks.size() < ROCK_COUNT; ++attempt)
  {
    const Vector2 position{dice.Between(-FIELD_UNITS, FIELD_UNITS), dice.Between(-FIELD_UNITS, FIELD_UNITS)};
    const auto sprite = static_cast<std::uint32_t>(dice.Between(0.0F, static_cast<float>(ROCK_SPRITE_COUNT) - 0.01F));
    const float radius = ROCK_RADIUS_UNITS[sprite / ROCK_VARIANTS_PER_SIZE];

    const bool isBlocked =
      Length(position) < START_CLEAR_UNITS + radius ||
      std::ranges::any_of(BEACONS, [&](const Beacon& _beacon)
                          { return Length(position - _beacon.anchor) < _beacon.orbitUnits + BEACON_CLEAR_UNITS + radius; }) ||
      std::ranges::any_of(m_rocks,
                          [&](const Rock& _rock) { return Length(position - _rock.position) < _rock.radiusUnits + radius + GAP_UNITS; });
    if (!isBlocked)
    {
      m_rocks.push_back({position, radius, sprite});
    }
  }
}

void FlightCourse::Restart() noexcept
{
  m_ship = {};
  m_ship.headingRadians = START_HEADING_RADIANS;
  m_scannedCount = 0;
  m_isScanning = false;
  m_isTouchingRock = false;
  m_scanSeconds = 0.0F;
  m_elapsedSeconds = 0.0F;
  m_orbitSeconds = 0.0F;
  m_hitCount = 0;
}

void FlightCourse::SwitchSteering() noexcept
{
  m_steering = m_steering == SteeringMode::Ship ? SteeringMode::Screen : SteeringMode::Ship;
  Restart();
}

Vector2 FlightCourse::BeaconPosition(std::size_t _index) const noexcept
{
  const Beacon& beacon = BEACONS[_index];
  return beacon.anchor + DirectionOf(m_orbitSeconds * ORBIT_RADIANS_PER_SECOND) * beacon.orbitUnits;
}

void FlightCourse::Step(const FlightInput& _input, float _stepSeconds) noexcept
{
  m_orbitSeconds += _stepSeconds;
  StepFlight(m_ship, _input, m_steering, m_tuning, _stepSeconds);
  Collide();

  // The clock starts with the first key, not with the window.
  const bool isSteering = _input.up || _input.down || _input.left || _input.right;
  if (!IsFinished() && (m_elapsedSeconds > 0.0F || isSteering))
  {
    m_elapsedSeconds += _stepSeconds;
    Scan(_stepSeconds);
  }
}

void FlightCourse::Collide() noexcept
{
  bool isTouching = false;
  for (const Rock& rock : m_rocks)
  {
    const Vector2 offset = m_ship.position - rock.position;
    const float distance = Length(offset);
    const float reach = rock.radiusUnits + SHIP_RADIUS_UNITS;
    if (distance >= reach || distance <= 0.0F)
    {
      continue;
    }
    isTouching = true;
    const Vector2 away = offset * (1.0F / distance);
    m_ship.position = rock.position + away * reach;
    const float inward = Dot(m_ship.velocity, away);
    if (inward < 0.0F)
    {
      m_ship.velocity = m_ship.velocity - away * (inward * (1.0F + BOUNCE));
    }
  }
  if (isTouching && !m_isTouchingRock && !IsFinished())
  {
    ++m_hitCount; // Sliding along a rock is one hit, not a hundred.
  }
  m_isTouchingRock = isTouching;
}

void FlightCourse::Scan(float _stepSeconds) noexcept
{
  const Vector2 toBeacon = BeaconPosition(m_scannedCount) - m_ship.position;
  const float error = AngleBetween(m_ship.headingRadians, std::atan2(toBeacon.y, toBeacon.x));
  m_isScanning = Length(toBeacon) <= SCAN_RANGE_UNITS && std::abs(error) <= SCAN_HALF_ARC_RADIANS;
  m_scanSeconds = m_isScanning ? m_scanSeconds + _stepSeconds : std::max(0.0F, m_scanSeconds - _stepSeconds);
  if (m_scanSeconds < SCAN_SECONDS)
  {
    return;
  }
  m_scanSeconds = 0.0F;
  m_isScanning = false;
  ++m_scannedCount;
  if (IsFinished())
  {
    float& best = m_bestSeconds[static_cast<std::size_t>(m_steering)];
    best = best > 0.0F ? std::min(best, m_elapsedSeconds) : m_elapsedSeconds;
  }
}

} // namespace Game
