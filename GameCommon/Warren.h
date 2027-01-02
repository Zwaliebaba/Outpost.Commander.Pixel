#pragma once

#include "FlightModel.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <array>
#include <cstdint>
#include <vector>

namespace Game
{

  /// The place where the Raiders hide (Design/23-Where-To.md): a knot of rocks above home on the screen, too dense to fly through, with two
  /// ways into it. Both end at the key that they stole.
  inline constexpr DirectX::XMFLOAT2 WARREN_PLACE{-340.0F, -880.0F};
  inline constexpr float WARREN_UNITS = 330.0F; // No rock of it is further away from its middle.
  /// From here somebody sees what it is, and both ways into it.
  inline constexpr float WARREN_SEEN_UNITS = 430.0F;

  /// The ways in, as seen by somebody who comes from home.
  enum class WarrenWay : std::uint8_t
  {
    Left, // Wide, with a guard that flies its round.
    Right // Narrow, and somebody waits in it.
  };
  inline constexpr std::size_t WARREN_WAY_COUNT = 2;

  /// A place in the Warren: so far to the right of its middle, and so far up the screen.
  [[nodiscard]] constexpr DirectX::XMFLOAT2 WarrenPlace(float _rightUnits, float _upUnits) noexcept
  {
    constexpr float DIAGONAL = 0.70710678F;
    return {WARREN_PLACE.x + (_rightUnits - _upUnits) * DIAGONAL, WARREN_PLACE.y - (_rightUnits + _upUnits) * DIAGONAL};
  }

  /// Near here two Raiders fly their rounds, on the way from home to the wreck. One of them can show the way.
  inline constexpr DirectX::XMFLOAT2 PATROL_PLACE{330.0F, -195.0F};
  /// When nobody looks for the Warren or the courier any more, they keep so far from home that nobody can fight them from the dock.
  inline constexpr DirectX::XMFLOAT2 FAR_PATROL_PLACE{510.0F, -335.0F};

  /// The key of Commander Halden. Nothing else floats there.
  inline constexpr DirectX::XMFLOAT2 KEY_PLACE = WarrenPlace(0.0F, 130.0F);

  /// Where each way begins, turns twice, and ends.
  inline constexpr std::array<std::array<DirectX::XMFLOAT2, 4>, WARREN_WAY_COUNT> WARREN_WAYS{{
    {WarrenPlace(-130.0F, -290.0F), WarrenPlace(-200.0F, -40.0F), WarrenPlace(-160.0F, 110.0F), KEY_PLACE},
    {WarrenPlace(130.0F, -290.0F), WarrenPlace(190.0F, -60.0F), WarrenPlace(170.0F, 100.0F), KEY_PLACE},
  }};
  /// Half of how wide each way is.
  inline constexpr std::array<float, WARREN_WAY_COUNT> WARREN_WAY_UNITS{85.0F, 34.0F};
  inline constexpr float HOARD_UNITS = 85.0F; // How much is free around the key.

  /// Around the key stands a wall, across both ways (Design/29-Five-Hours.md): the middle of each part of it.
  inline constexpr std::array<DirectX::XMFLOAT2, WARREN_WAY_COUNT> WALL_PLACES{WarrenPlace(-99.0F, 117.5F), WarrenPlace(91.0F, 114.0F)};
  /// So near, somebody inside sees that there is no way through, and what is behind it.
  inline constexpr float WALL_SEEN_UNITS = 115.0F;

  enum class WarrenPart : std::uint8_t
  {
    Outside,
    LeftWay,
    RightWay,
    Hoard
  };
  [[nodiscard]] WarrenPart WarrenPartAt(const DirectX::XMFLOAT2& _place) noexcept;
  [[nodiscard]] float UnitsFromWarren(const DirectX::XMFLOAT2& _place) noexcept;

  /// Where to go first on the way from one place to another, when one of them is in the Warren. In a straight line there is only rock.
  [[nodiscard]] DirectX::XMFLOAT2 NextOnWay(const DirectX::XMFLOAT2& _here, const DirectX::XMFLOAT2& _goal) noexcept;

  /// Clears the place, and puts the rocks of the Warren there.
  void AddWarren(std::vector<Rock>& _rocks);

  /// The rocks of the wall. They are none of the region, because each commander breaks their own: they stop a ship, and neither a shot nor
  /// a look. Only the heavy ship goes through, and it takes both parts of the wall with it.
  [[nodiscard]] std::vector<Rock> BuildWall();
  /// Whether a ship there leans against it.
  [[nodiscard]] bool IsAtWall(const DirectX::XMFLOAT2& _place, float _radiusUnits) noexcept;

} // namespace Game
