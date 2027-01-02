#include "pch.h"

#include "Courier.h"

#include "Obstacles.h"

using namespace DirectX;

namespace Game
{

  void Tow(Courier& _courier, const XMFLOAT2& _ship, std::span<const Rock> _rocks) noexcept
  {
    constexpr float RADIUS_UNITS = 11.0F;
    constexpr float TURN_PER_TICK = 0.03F; // It is heavy, so it comes around slowly.
    constexpr float LONGEST = 1.5F;        // So much further the cable gives, before the crew works the courier free.
    const XMVECTOR ship = XMLoadFloat2(&_ship);
    const XMVECTOR apart = XMVectorSubtract(ship, XMLoadFloat2(&_courier.position));
    const float distance = XMVectorGetX(XMVector2Length(apart));
    if (distance <= CABLE_UNITS)
    {
      return;
    }
    _courier.headingRadians = XMScalarModAngle(_courier.headingRadians + TurnTowards(_courier.headingRadians, apart) * TURN_PER_TICK);
    ShipState pulled{.position = {}, .velocity = {}, .headingRadians = _courier.headingRadians};
    const XMVECTOR wanted = XMVectorSubtract(ship, XMVectorScale(apart, CABLE_UNITS / distance));
    XMStoreFloat2(&pulled.position, wanted);
    PushOutOfRocks(pulled, _courier.position, RADIUS_UNITS, _rocks);
    const float left = XMVectorGetX(XMVector2Length(XMVectorSubtract(ship, XMLoadFloat2(&pulled.position))));
    if (left > CABLE_UNITS * LONGEST)
    {
      XMStoreFloat2(&pulled.position, wanted);
    }
    _courier.position = pulled.position;
  }

  void ClearWrecks(std::vector<Rock>& _rocks)
  {
    std::erase_if(_rocks,
                  [](const Rock& _rock)
                  {
                    const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&_rock.position), XMLoadFloat2(&WRECKS_PLACE));
                    return XMVectorGetX(XMVector2Length(apart)) < WRECKS_CLEAR_UNITS + _rock.radiusUnits;
                  });
  }

} // namespace Game
