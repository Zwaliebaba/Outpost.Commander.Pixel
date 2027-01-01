#pragma once

#include <DirectXMath.h>

namespace Game
{

  /// What the player holds down.
  struct FlightInput
  {
    bool thrust = false;
    bool brake = false;
    bool reverse = false;   // Brakes, and then flies backwards.
    bool slideLeft = false; // Sideways, without turning.
    bool slideRight = false;
    float turn = 0.0F; // From -1, all the way to the left, to 1.
  };

  /// Every number that decides how the Wren feels. Starting values, meant to be changed while playing.
  struct FlightTuning
  {
    float maxSpeedUnitsPerSecond = 170.0F;
    float thrustUnitsPerSecondSquared = 170.0F;
    float brakeUnitsPerSecondSquared = 220.0F;
    float reverseUnitsPerSecond = 70.0F; // Slower than any Raider, so it buys time and no safety.
    float turnRadiansPerSecond = 5.5F;
    float turnAccelerationRadiansPerSecondSquared = 45.0F;
    /// How fast sideways drift dies out. High feels like a car, low like ice.
    float gripPerSecond = 2.0F;
    float slideUnitsPerSecond = 140.0F;
    float slideUnitsPerSecondSquared = 480.0F;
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

  /// How far to push the turn so that the nose swings by so many radians and stops there.
  [[nodiscard]] float TurnFor(float _radians) noexcept;

  /// The unit vector along a heading.
  [[nodiscard]] DirectX::XMVECTOR DirectionOf(float _headingRadians) noexcept;

} // namespace Game
