#pragma once

#include "FlightModel.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Game
{

  /// Three wrecks in the dark part of the region, straight on the way from home to Earth (Design/26-The-Courier.md). One of them is the
  /// courier that got away.
  inline constexpr DirectX::XMFLOAT2 WRECKS_PLACE{175.0F, -1175.0F};
  inline constexpr float WRECKS_CLEAR_UNITS = 230.0F; // No rock is nearer to their middle, or nobody could compare them.
  inline constexpr float WRECKS_SEEN_UNITS = 300.0F;  // From here all three are in the picture, or nearly so.

  enum class DriftingWreck : std::uint8_t
  {
    Courier, // It was under power when it was hit, so it still flies straight.
    Wren,
    Ram
  };
  inline constexpr std::size_t DRIFTING_WRECK_COUNT = 3;
  inline constexpr std::array<DirectX::XMFLOAT2, DRIFTING_WRECK_COUNT> DRIFTING_WRECK_PLACES{
    {{WRECKS_PLACE.x - 55.0F, WRECKS_PLACE.y + 115.0F},
     {WRECKS_PLACE.x + 23.0F, WRECKS_PLACE.y - 127.0F},
     {WRECKS_PLACE.x + 164.0F, WRECKS_PLACE.y - 40.0F}}};

  /// Towards Earth, of length one.
  inline constexpr DirectX::XMFLOAT2 EARTH_DIRECTION{0.147F, -0.989F};

  enum class CourierState : std::uint8_t
  {
    Nowhere, // In the hangar, or on its way to Earth.
    Adrift,  // At its place among the wrecks, or where somebody let it go. It waits there.
    Towed,
    Leaving // For Earth, and still in sight.
  };

  /// The courier as one commander sees it. Everybody has their own story, so everybody has their own.
  struct Courier
  {
    CourierState state = CourierState::Adrift;
    DirectX::XMFLOAT2 position = DRIFTING_WRECK_PLACES[0];
    float headingRadians = -1.42F; // Towards Earth.
  };

  inline constexpr float COURIER_RADIUS_UNITS = 11.0F;
  inline constexpr float CABLE_UNITS = 85.0F;
  inline constexpr float HARBOR_UNITS = 200.0F; // So near to home the cable stays on, and whatever is this near comes inside.

  /// Plays one tick on the cable. It follows the ship and slides along rocks.
  void Tow(Courier& _courier, const DirectX::XMFLOAT2& _ship, std::span<const Rock> _rocks) noexcept;

  /// Clears the place around the wrecks.
  void ClearWrecks(std::vector<Rock>& _rocks);

} // namespace Game
