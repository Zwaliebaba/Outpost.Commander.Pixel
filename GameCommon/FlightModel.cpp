#include "pch.h"

#include "FlightModel.h"

namespace Game
{

using DirectX::XMLoadFloat2;
using DirectX::XMScalarModAngle;
using DirectX::XMScalarSinCos;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2ClampLength;
using DirectX::XMVector2Dot;
using DirectX::XMVector2Orthogonal;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSet;

namespace
{

float MoveTowards(float _value, float _target, float _maxStep) noexcept
{
  return _value + std::clamp(_target - _value, -_maxStep, _maxStep);
}

} // namespace

XMVECTOR DirectionOf(float _headingRadians) noexcept
{
  float sine = 0.0F;
  float cosine = 0.0F;
  XMScalarSinCos(&sine, &cosine, _headingRadians);
  return XMVectorSet(cosine, sine, 0.0F, 0.0F);
}

float TurnFor(float _radians) noexcept
{
  constexpr float SLOW_DOWN_RADIANS = 0.5F; // From here on it turns slower, or it would swing past.
  return std::clamp(_radians / SLOW_DOWN_RADIANS, -1.0F, 1.0F);
}

void StepFlight(ShipState& _ship, const FlightInput& _input, const FlightTuning& _tuning, float _stepSeconds) noexcept
{
  const float turn = std::clamp(_input.turn, -1.0F, 1.0F);
  const float slide = (_input.slideRight ? 1.0F : 0.0F) - (_input.slideLeft ? 1.0F : 0.0F);
  _ship.turnRateRadiansPerSecond = MoveTowards(_ship.turnRateRadiansPerSecond, turn * _tuning.turnRadiansPerSecond,
                                               _tuning.turnAccelerationRadiansPerSecondSquared * _stepSeconds);
  _ship.headingRadians = XMScalarModAngle(_ship.headingRadians + _ship.turnRateRadiansPerSecond * _stepSeconds);
  _ship.isThrusting = _input.thrust && !_input.brake && !_input.reverse;

  // Split the speed into along the nose and sideways: the engine works on the first, grip on the second.
  const XMVECTOR nose = DirectionOf(_ship.headingRadians);
  const XMVECTOR side = XMVector2Orthogonal(nose);
  const XMVECTOR before = XMLoadFloat2(&_ship.velocity);
  float forward = XMVectorGetX(XMVector2Dot(before, nose));
  float sideways = XMVectorGetX(XMVector2Dot(before, side));
  if (slide != 0.0F)
  {
    sideways = MoveTowards(sideways, slide * _tuning.slideUnitsPerSecond, _tuning.slideUnitsPerSecondSquared * _stepSeconds);
  }
  else
  {
    sideways *= std::exp(-_tuning.gripPerSecond * _stepSeconds);
  }
  if (_ship.isThrusting)
  {
    forward = std::max(forward, std::min(forward + _tuning.thrustUnitsPerSecondSquared * _stepSeconds, _tuning.maxSpeedUnitsPerSecond));
  }
  else if (_input.brake || _input.reverse)
  {
    forward = MoveTowards(forward, _input.brake ? 0.0F : -_tuning.reverseUnitsPerSecond, _tuning.brakeUnitsPerSecondSquared * _stepSeconds);
    sideways = MoveTowards(sideways, 0.0F, _tuning.brakeUnitsPerSecondSquared * _stepSeconds);
  }
  else
  {
    forward *= std::exp(-_tuning.dragPerSecond * _stepSeconds);
  }

  const XMVECTOR wanted = XMVectorMultiplyAdd(nose, XMVectorReplicate(forward), XMVectorScale(side, sideways));
  const XMVECTOR velocity = XMVector2ClampLength(wanted, 0.0F, _tuning.maxSpeedUnitsPerSecond);
  XMStoreFloat2(&_ship.velocity, velocity);
  XMStoreFloat2(&_ship.position, XMVectorMultiplyAdd(velocity, XMVectorReplicate(_stepSeconds), XMLoadFloat2(&_ship.position)));
}

} // namespace Game
