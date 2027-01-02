#pragma once

#include <DirectXMath.h>

#include <array>
#include <cstdint>
#include <vector>

namespace Game
{

  inline constexpr std::uint32_t ROCK_VARIANTS_PER_SIZE = 3;
  inline constexpr std::array<float, 3> ROCK_RADIUS_UNITS{26.0F, 17.0F, 9.0F};
  inline constexpr std::uint32_t ROCK_SHAPE_COUNT = ROCK_VARIANTS_PER_SIZE * static_cast<std::uint32_t>(ROCK_RADIUS_UNITS.size());

  struct Rock
  {
    DirectX::XMFLOAT2 position{};
    float radiusUnits = 0.0F;
    std::uint32_t shapeIndex = 0;
    bool isIce = false;  // There is one, and the workshop needs it (Design/27-A-Ship-From-Scrap.md).
    bool isHull = false; // No rock, but a part of the station or of a wreck (Solids.h). It stops ships, and hides nobody.
  };

  /// The rocks of the region. They never move, so client and server each build them, and no snapshot has to carry them.
  [[nodiscard]] std::vector<Rock> BuildRockField();

} // namespace Game
