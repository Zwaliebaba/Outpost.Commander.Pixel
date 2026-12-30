#include "pch.h"

#include "Salvage.h"

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVector2Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

namespace
{

float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
}

bool IsSlow(const ShipState& _ship) noexcept
{
  return XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.velocity))) < WORK_SPEED_UNITS_PER_SECOND;
}

} // namespace

std::size_t FindInReach(const ShipState& _ship, std::span<const Find, FIND_COUNT> _finds) noexcept
{
  std::size_t best = FIND_COUNT;
  float bestDistance = WORK_REACH_UNITS;
  for (std::size_t i = 0; i < FIND_COUNT; ++i)
  {
    const float distance = DistanceBetween(_ship.position, _finds[i].position);
    if (_finds[i].state == FindState::Floating && distance < bestDistance)
    {
      best = i;
      bestDistance = distance;
    }
  }
  return best;
}

bool IsAtDock(const ShipState& _ship) noexcept
{
  return IsSlow(_ship) && DistanceBetween(_ship.position, DOCK_PLACE) < DOCK_RADIUS_UNITS;
}

std::size_t CarriedFind(std::span<const Find, FIND_COUNT> _finds) noexcept
{
  const auto carried = std::ranges::find(_finds, FindState::Carried, &Find::state);
  return static_cast<std::size_t>(carried - _finds.begin());
}

} // namespace Game
