#include "pch.h"

#include "Obstacles.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    constexpr float SQUEEZE_UNITS = 1.5F; // As long as it slides along two rocks it may touch both.

    /// Whether the middle of a rock lies in the rectangle between two corners, made wider by its radius and this much. Most rocks are far
    /// away, and everybody asks about all of them in every tick, so this comes before anything that costs more.
    bool IsNearBox(const Rock& _rock, const XMFLOAT2& _a, const XMFLOAT2& _b, float _extraUnits) noexcept
    {
      const float reach = _rock.radiusUnits + _extraUnits;
      return _rock.position.x > std::min(_a.x, _b.x) - reach && _rock.position.x < std::max(_a.x, _b.x) + reach &&
             _rock.position.y > std::min(_a.y, _b.y) - reach && _rock.position.y < std::max(_a.y, _b.y) + reach;
    }

    float XM_CALLCONV DepthInRocks(FXMVECTOR _place, float _radiusUnits, std::span<const Rock> _rocks) noexcept
    {
      XMFLOAT2 place;
      XMStoreFloat2(&place, _place);
      float deepest = 0.0F;
      for (const Rock& rock : _rocks)
      {
        if (!IsNearBox(rock, place, place, _radiusUnits))
        {
          continue;
        }
        const float distance = XMVectorGetX(XMVector2Length(XMVectorSubtract(_place, XMLoadFloat2(&rock.position))));
        deepest = std::max(deepest, rock.radiusUnits + _radiusUnits - distance);
      }
      return deepest;
    }

  } // namespace

  const Rock* XM_CALLCONV FindRockBetween(FXMVECTOR _from, FXMVECTOR _to, std::span<const Rock> _rocks) noexcept
  {
    const XMVECTOR line = XMVectorSubtract(_to, _from);
    const float lengthSq = std::max(XMVectorGetX(XMVector2LengthSq(line)), 1.0F);
    XMFLOAT2 from;
    XMFLOAT2 to;
    XMStoreFloat2(&from, _from);
    XMStoreFloat2(&to, _to);
    const Rock* nearest = nullptr;
    float nearestAlong = 1.0F;
    for (const Rock& rock : _rocks)
    {
      if (!IsNearBox(rock, from, to, 0.0F))
      {
        continue;
      }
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

  void XM_CALLCONV ShoveTo(ShipState& _ship, FXMVECTOR _place, float _radiusUnits, std::span<const Rock> _rocks) noexcept
  {
    if (DepthInRocks(_place, _radiusUnits, _rocks) <= SQUEEZE_UNITS)
    {
      XMStoreFloat2(&_ship.position, _place);
    }
  }

  bool PushOutOfRocks(ShipState& _ship, const XMFLOAT2& _before, float _radiusUnits, std::span<const Rock> _rocks) noexcept
  {
    constexpr float BOUNCE = 0.4F;
    XMVECTOR position = XMLoadFloat2(&_ship.position);
    XMVECTOR velocity = XMLoadFloat2(&_ship.velocity);
    XMFLOAT2 here = _ship.position;
    bool isTouching = false;
    for (const Rock& rock : _rocks)
    {
      if (!IsNearBox(rock, here, here, _radiusUnits))
      {
        continue;
      }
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
      XMStoreFloat2(&here, position);
      const float inward = XMVectorGetX(XMVector2Dot(velocity, away));
      if (inward < 0.0F)
      {
        velocity = XMVectorSubtract(velocity, XMVectorScale(away, inward * (1.0F + BOUNCE)));
      }
    }
    // Out of one rock may be into the next. Pushed back and forth like that, a ship would go through a gap that it does not fit in.
    if (isTouching &&
        DepthInRocks(position, _radiusUnits, _rocks) > std::max(SQUEEZE_UNITS, DepthInRocks(XMLoadFloat2(&_before), _radiusUnits, _rocks)))
    {
      position = XMLoadFloat2(&_before);
      velocity = XMVectorZero();
    }
    XMStoreFloat2(&_ship.position, position);
    XMStoreFloat2(&_ship.velocity, velocity);
    return isTouching;
  }

  void KeepOff(ShipState& _ship, const XMFLOAT2& _before, float _radiusUnits, std::span<const Body> _bodies,
               std::span<const Rock> _rocks) noexcept
  {
    constexpr float APART_UNITS = 0.5F; // In one tick, for two that are inside each other.
    constexpr float SAME_PLACE_UNITS = 0.01F;
    for (const Body& body : _bodies)
    {
      const XMVECTOR there = XMLoadFloat2(&body.position);
      const XMVECTOR offset = XMVectorSubtract(XMLoadFloat2(&_ship.position), there);
      const float distance = XMVectorGetX(XMVector2Length(offset));
      const float touch = _radiusUnits + body.radiusUnits;
      if (distance >= touch || (body.isPushedAside && _ship.isThrusting))
      {
        continue;
      }
      const float distanceBefore = XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_before), there)));
      const float wanted = std::min(touch, std::max(distance, distanceBefore) + APART_UNITS);
      const XMVECTOR away =
        distance > SAME_PLACE_UNITS ? XMVectorScale(offset, 1.0F / distance) : XMVectorNegate(DirectionOf(_ship.headingRadians));
      const XMVECTOR place = XMVectorMultiplyAdd(away, XMVectorReplicate(wanted), there);
      if (DepthInRocks(place, _radiusUnits, _rocks) <= SQUEEZE_UNITS)
      {
        XMStoreFloat2(&_ship.position, place);
      }
      else if (distanceBefore > distance)
      {
        _ship.position = _before; // There is a rock beside it, so it does not get past.
      }
      const XMVECTOR velocity = XMLoadFloat2(&_ship.velocity);
      const float inward = XMVectorGetX(XMVector2Dot(velocity, away));
      if (inward < 0.0F && distanceBefore > distance)
      {
        XMStoreFloat2(&_ship.velocity, XMVectorSubtract(velocity, XMVectorScale(away, inward)));
      }
    }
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
    XMFLOAT2 here;
    XMStoreFloat2(&here, _here);
    XMVECTOR wanted = XMVector2Normalize(XMVectorSubtract(_goal, _here));
    for (const Rock& rock : _rocks)
    {
      if (!IsNearBox(rock, here, here, _radiusUnits + CLOSE_UNITS))
      {
        continue;
      }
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
