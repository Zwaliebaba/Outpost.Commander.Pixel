#include "pch.h"

#include "FlightModel.h"

namespace Game
{

namespace
{

constexpr float FULL_TURN_RADIANS = 2.0F * std::numbers::pi_v<float>;

/// Screen steering thrusts only once the nose points roughly the right way, so a reversal is a turn and not a wide arc.
constexpr float THRUST_ALIGNMENT = 0.5F;

float MoveTowards(float _value, float _target, float _maxStep) noexcept
{
  return _value + std::clamp(_target - _value, -_maxStep, _maxStep);
}

float SignOf(bool _positive, bool _negative) noexcept
{
  return (_positive ? 1.0F : 0.0F) - (_negative ? 1.0F : 0.0F);
}

} // namespace

float AngleBetween(float _fromRadians, float _toRadians) noexcept
{
  return std::remainder(_toRadians - _fromRadians, FULL_TURN_RADIANS);
}

void StepFlight(ShipState& _ship, const FlightInput& _input, SteeringMode _mode, const FlightTuning& _tuning, float _stepSeconds) noexcept
{
  float wantedTurnRate = 0.0F;
  bool thrust = false;
  bool brake = false;
  const float across = SignOf(_input.right, _input.left);
  const float along = SignOf(_input.down, _input.up);
  if (_mode == SteeringMode::Ship)
  {
    wantedTurnRate = across * _tuning.turnRadiansPerSecond;
    thrust = _input.up && !_input.down;
    brake = _input.down;
  }
  else if (across != 0.0F || along != 0.0F)
  {
    const Vector2 wanted = ScreenToWorld({across, along});
    const float error = AngleBetween(_ship.headingRadians, std::atan2(wanted.y, wanted.x));
    // The fastest rate from which the ship can still stop turning in time, so it settles without swinging past.
    const float stoppable = std::sqrt(2.0F * _tuning.turnAccelerationRadiansPerSecondSquared * 0.6F * std::abs(error));
    wantedTurnRate = std::copysign(std::min({stoppable, _tuning.turnRadiansPerSecond, std::abs(error) / _stepSeconds}), error);
    thrust = !_input.coast && std::cos(error) > THRUST_ALIGNMENT;
  }

  _ship.turnRateRadiansPerSecond =
    MoveTowards(_ship.turnRateRadiansPerSecond, wantedTurnRate, _tuning.turnAccelerationRadiansPerSecondSquared * _stepSeconds);
  _ship.headingRadians = std::remainder(_ship.headingRadians + _ship.turnRateRadiansPerSecond * _stepSeconds, FULL_TURN_RADIANS);
  _ship.isThrusting = thrust;

  // Split the speed into along the nose and sideways: the engine works on the first, grip on the second.
  const Vector2 nose = DirectionOf(_ship.headingRadians);
  const Vector2 side{-nose.y, nose.x};
  float forward = Dot(_ship.velocity, nose);
  float sideways = Dot(_ship.velocity, side) * std::exp(-_tuning.gripPerSecond * _stepSeconds);
  if (thrust)
  {
    forward = std::max(forward, std::min(forward + _tuning.thrustUnitsPerSecondSquared * _stepSeconds, _tuning.maxSpeedUnitsPerSecond));
  }
  else if (brake)
  {
    forward = MoveTowards(forward, 0.0F, _tuning.brakeUnitsPerSecondSquared * _stepSeconds);
    sideways = MoveTowards(sideways, 0.0F, _tuning.brakeUnitsPerSecondSquared * _stepSeconds);
  }
  else
  {
    forward *= std::exp(-_tuning.dragPerSecond * _stepSeconds);
  }
  _ship.velocity = nose * forward + side * sideways;
  const float speed = Length(_ship.velocity);
  if (speed > _tuning.maxSpeedUnitsPerSecond)
  {
    _ship.velocity = _ship.velocity * (_tuning.maxSpeedUnitsPerSecond / speed);
  }
  _ship.position = _ship.position + _ship.velocity * _stepSeconds;
}

} // namespace Game
