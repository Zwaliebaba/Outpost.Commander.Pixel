#include "pch.h"

#include "Sector.h"

namespace Game
{

using DirectX::FXMVECTOR;
using DirectX::XMFLOAT2;
using DirectX::XMVECTOR;
using DirectX::XMVectorRound;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;

namespace
{

constexpr float HALF_SECTOR_UNITS = SECTOR_UNITS / 2.0F;

void SettleAlong(std::int64_t& _sector, float& _position) noexcept
{
  if (_position > HALF_SECTOR_UNITS)
  {
    const bool isLast = _sector == std::numeric_limits<std::int64_t>::max();
    _sector += isLast ? 0 : 1;
    _position = isLast ? HALF_SECTOR_UNITS : _position - SECTOR_UNITS;
  }
  else if (_position < -HALF_SECTOR_UNITS)
  {
    const bool isLast = _sector == std::numeric_limits<std::int64_t>::min();
    _sector -= isLast ? 0 : 1;
    _position = isLast ? -HALF_SECTOR_UNITS : _position + SECTOR_UNITS;
  }
}

/// How many sectors further. Two numbers from both ends of the universe are too far apart for an int64, and then a rough answer will do.
double SectorsBetween(std::int64_t _from, std::int64_t _to) noexcept
{
  const auto apart = static_cast<std::int64_t>(static_cast<std::uint64_t>(_to) - static_cast<std::uint64_t>(_from));
  const bool fits = (apart < 0) == (_to < _from);
  return fits ? static_cast<double>(apart) : static_cast<double>(_to) - static_cast<double>(_from);
}

} // namespace

void SettleIn(Sector& _sector, XMFLOAT2& _position) noexcept
{
  SettleAlong(_sector.x, _position.x);
  SettleAlong(_sector.y, _position.y);
}

XMFLOAT2 PlaceSeenFrom(const Sector& _viewer, const Sector& _sector, const XMFLOAT2& _position) noexcept
{
  if (_viewer == _sector)
  {
    return _position;
  }
  const double x = SectorsBetween(_viewer.x, _sector.x) * SECTOR_UNITS + _position.x;
  const double y = SectorsBetween(_viewer.y, _sector.y) * SECTOR_UNITS + _position.y;
  // Shorter, but in the same direction.
  const double shrink = std::min(1.0, FARTHEST_UNITS / std::max({std::abs(x), std::abs(y), 1.0}));
  return {static_cast<float>(x * shrink), static_cast<float>(y * shrink)};
}

XMVECTOR XM_CALLCONV ShortestWay(FXMVECTOR _from, FXMVECTOR _to) noexcept
{
  const XMVECTOR way = XMVectorSubtract(_to, _from);
  return XMVectorSubtract(way, XMVectorScale(XMVectorRound(XMVectorScale(way, 1.0F / SECTOR_UNITS)), SECTOR_UNITS));
}

} // namespace Game
