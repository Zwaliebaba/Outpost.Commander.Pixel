#include "pch.h"

#include "Obstacles.h"

namespace Game
{

using DirectX::FXMVECTOR;
using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMScalarModAngle;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Dot;
using DirectX::XMVector2Length;
using DirectX::XMVector2LengthSq;
using DirectX::XMVector2Normalize;
using DirectX::XMVector2Orthogonal;
using DirectX::XMVectorAdd;
using DirectX::XMVectorGetX;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorReplicate;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

const Rock* XM_CALLCONV FindRockBetween(FXMVECTOR _from, FXMVECTOR _to, std::span<const Rock> _rocks) noexcept
{
  const XMVECTOR line = XMVectorSubtract(_to, _from);
  const float lengthSq = std::max(XMVectorGetX(XMVector2LengthSq(line)), 1.0F);
  const Rock* nearest = nullptr;
  float nearestAlong = 1.0F;
  for (const Rock& rock : _rocks)
  {
    const XMVECTOR center = XMLoadFloat2(&rock.position);
    const float along = std::clamp(XMVectorGetX(XMVector2Dot(XMVectorSubtract(center, _from), line)) / lengthSq, 0.0F, 1.0F);
    const XMVECTOR closest = XMVectorMultiplyAdd(line, XMVectorReplicate(along), _from);
    const float distanceSq = XMVectorGetX(XMVector2LengthSq(XMVectorSubtract(center, closest)));
    if (distanceSq < rock.radiusUnits * rock.radiusUnits && along <= nearestAlong)
    {
      nearest = &rock;
      nearestAlong = along;
    }
  }
  return nearest;
}

float XM_CALLCONV ReachUntilRock(FXMVECTOR _from, FXMVECTOR _direction, float _radiusUnits, float _reachUnits,
                                 std::span<const Rock> _rocks) noexcept
{
  float reach = _reachUnits;
  for (const Rock& rock : _rocks)
  {
    const XMVECTOR offset = XMVectorSubtract(XMLoadFloat2(&rock.position), _from);
    const float along = XMVectorGetX(XMVector2Dot(offset, _direction));
    const float asideSq = XMVectorGetX(XMVector2LengthSq(offset)) - along * along;
    const float touch = rock.radiusUnits + _radiusUnits;
    if (along > 0.0F && asideSq < touch * touch)
    {
      reach = std::min(reach, std::max(0.0F, along - std::sqrt(touch * touch - asideSq)));
    }
  }
  return reach;
}

bool PushOutOfRocks(ShipState& _ship, float _radiusUnits, std::span<const Rock> _rocks) noexcept
{
  constexpr float BOUNCE = 0.4F;
  XMVECTOR position = XMLoadFloat2(&_ship.position);
  XMVECTOR velocity = XMLoadFloat2(&_ship.velocity);
  bool isTouching = false;
  for (const Rock& rock : _rocks)
  {
    const XMVECTOR center = XMLoadFloat2(&rock.position);
    const XMVECTOR offset = XMVectorSubtract(position, center);
    const float distance = XMVectorGetX(XMVector2Length(offset));
    const float reach = rock.radiusUnits + _radiusUnits;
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
  XMStoreFloat2(&_ship.position, position);
  XMStoreFloat2(&_ship.velocity, velocity);
  return isTouching;
}

float XM_CALLCONV TurnTowards(float _headingRadians, FXMVECTOR _direction) noexcept
{
  XMFLOAT2 direction;
  XMStoreFloat2(&direction, _direction);
  return XMScalarModAngle(std::atan2(direction.y, direction.x) - _headingRadians);
}

XMVECTOR XM_CALLCONV DirectionAround(FXMVECTOR _here, FXMVECTOR _goal, float _radiusUnits, std::span<const Rock> _rocks) noexcept
{
  constexpr float CLOSE_UNITS = 45.0F;
  constexpr float PUSH = 0.9F;
  constexpr float SIDESTEP = 0.6F; // Or it stops head-on in front of a rock.
  XMVECTOR wanted = XMVector2Normalize(XMVectorSubtract(_goal, _here));
  for (const Rock& rock : _rocks)
  {
    const XMVECTOR offset = XMVectorSubtract(_here, XMLoadFloat2(&rock.position));
    const float gap = XMVectorGetX(XMVector2Length(offset)) - rock.radiusUnits - _radiusUnits;
    if (gap < CLOSE_UNITS)
    {
      const XMVECTOR away = XMVector2Normalize(offset);
      const XMVECTOR push = XMVectorMultiplyAdd(XMVector2Orthogonal(away), XMVectorReplicate(SIDESTEP), away);
      wanted = XMVectorAdd(wanted, XMVectorScale(push, PUSH * (1.0F - std::max(gap, 0.0F) / CLOSE_UNITS)));
    }
  }
  return wanted;
}

FlightInput XM_CALLCONV SteerTowards(const ShipState& _ship, FXMVECTOR _goal, std::span<const Rock> _rocks) noexcept
{
  constexpr float SHIP_UNITS = 13.0F;
  constexpr float THRUST_ARC_RADIANS = 0.8F;
  const XMVECTOR wanted = DirectionAround(XMLoadFloat2(&_ship.position), _goal, SHIP_UNITS, _rocks);
  const float turn = TurnTowards(_ship.headingRadians, wanted);
  FlightInput input;
  input.thrust = std::abs(turn) < THRUST_ARC_RADIANS;
  input.turn = TurnFor(turn);
  return input;
}

} // namespace Game
