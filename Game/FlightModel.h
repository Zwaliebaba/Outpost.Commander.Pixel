#pragma once

#include "Vector2.h"

#include <cstdint>

namespace Game
{

/// The two ways of steering under test (Design/04-Combat.md, Controls).
enum class SteeringMode : std::uint8_t
{
  Ship,  // Left and right turn the ship, forward thrusts.
  Screen // The keys give a direction on the screen; the ship turns towards it and flies there.
};

/// What the player holds down. What it means depends on the steering mode.
struct FlightInput
{
  bool up = false;
  bool down = false;
  bool left = false;
  bool right = false;
  bool coast = false; // Screen steering only: turn towards the direction without thrust.
};

/// Every number that decides how the Wren feels. Starting values, meant to be changed while playing.
struct FlightTuning
{
  float maxSpeedUnitsPerSecond = 170.0F;
  float thrustUnitsPerSecondSquared = 170.0F;
  float brakeUnitsPerSecondSquared = 220.0F;
  float turnRadiansPerSecond = 2.7F;
  float turnAccelerationRadiansPerSecondSquared = 16.0F;
  /// How fast sideways drift dies out. High feels like a car, low like ice.
  float gripPerSecond = 1.5F;
  /// How fast forward speed dies out without thrust.
  float dragPerSecond = 0.25F;
};

struct ShipState
{
  Vector2 position;
  Vector2 velocity;
  float headingRadians = 0.0F;
  float turnRateRadiansPerSecond = 0.0F;
  bool isThrusting = false;
};

/// The difference between two angles, by the shortest way round: between minus pi and pi.
[[nodiscard]] float AngleBetween(float _fromRadians, float _toRadians) noexcept;

/// Moves the ship one step forward in time.
void StepFlight(ShipState& _ship, const FlightInput& _input, SteeringMode _mode, const FlightTuning& _tuning, float _stepSeconds) noexcept;

} // namespace Game
