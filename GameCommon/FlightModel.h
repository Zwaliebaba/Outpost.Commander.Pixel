#pragma once

#include <DirectXMath.h>

namespace Game
{

/// What the player holds down.
struct FlightInput
{
  bool thrust = false;
  bool brake = false;
  bool turnLeft = false;
  bool turnRight = false;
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
  float gripPerSecond = 2.0F;
  /// How fast forward speed dies out without thrust.
  float dragPerSecond = 0.25F;
};

/// Everything flies at one level, so two coordinates are enough. One unit along X or Y is one pixel across the screen.
struct ShipState
{
  DirectX::XMFLOAT2 position{};
  DirectX::XMFLOAT2 velocity{};
  float headingRadians = 0.0F; // Grows from X towards Y, which is clockwise on the screen.
  float turnRateRadiansPerSecond = 0.0F;
  bool isThrusting = false;
};

/// Moves the ship one step forward in time. The server decides with it; a client that is far away can predict with it.
void StepFlight(ShipState& _ship, const FlightInput& _input, const FlightTuning& _tuning, float _stepSeconds) noexcept;

/// The unit vector along a heading.
[[nodiscard]] DirectX::XMVECTOR DirectionOf(float _headingRadians) noexcept;

} // namespace Game
