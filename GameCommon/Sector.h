#pragma once

#include <DirectXMath.h>

#include <cstdint>

namespace Game
{

  /// The universe is divided into squares, and a ship is always told as its square and the place inside it. A float alone gets too coarse to
  /// fly with after about a million units. Inside a square it is as exact everywhere as it is at home.
  ///
  /// This is a name for a square and not a vector: nothing calculates with it but the functions below.
  struct Sector
  {
    std::int64_t x = 0;
    std::int64_t y = 0;

    friend bool operator==(const Sector&, const Sector&) = default;
  };

  /// The side of a square. A power of two, so that going from one to the next loses nothing, and a multiple of the cells of the grid.
  inline constexpr float SECTOR_UNITS = 65536.0F;

  /// Further away than this, a place is only told by its direction.
  inline constexpr float FARTHEST_UNITS = 4000000.0F;

  /// Goes on in the next square when a place has left its own. The middle of a square is zero. The universe ends at the last square.
  void SettleIn(Sector& _sector, DirectX::XMFLOAT2& _position) noexcept;

  /// A place in one sector as somebody in another one sees it. In the same sector it is the place itself, to the last bit.
  [[nodiscard]] DirectX::XMFLOAT2 PlaceSeenFrom(const Sector& _viewer, const Sector& _sector, const DirectX::XMFLOAT2& _position) noexcept;

  /// The way from one place to another when nobody says in which sector either is, but both are known to be close to each other.
  [[nodiscard]] DirectX::XMVECTOR XM_CALLCONV ShortestWay(DirectX::FXMVECTOR _from, DirectX::FXMVECTOR _to) noexcept;

} // namespace Game
