#pragma once

#include "BattleMessages.h"

#include <DirectXMath.h>

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace Game
{

  /// What a commander has flown past in the region, for the map (ADR-027). Only the client keeps it: it is a memory of what was on the screen,
  /// and nothing in the game depends on it.
  ///
  /// It is divided the way the region is seen on the screen, so that what was in the picture is what gets light.
  class ExploredRegion
  {
  public:
    static constexpr std::size_t CELL_COUNT = 144;    // To each side.
    static constexpr float CELL_WIDTH_PIXELS = 36.0F; // Pixels of the picture in flight.
    static constexpr float CELL_HEIGHT_PIXELS = 18.0F;
    /// From the middle of the region to where the map ends. It is the same to all sides, so its edge never tells where something is.
    static constexpr float HALF_WIDTH_PIXELS = CELL_WIDTH_PIXELS * static_cast<float>(CELL_COUNT) / 2.0F;

    using Row = std::bitset<CELL_COUNT>; // The first bit is on the left.

    /// Remembers what is around the ship. Call once per frame.
    void Step(const BattleSnapshot& _state) noexcept;
    /// A place in the region.
    [[nodiscard]] bool Has(const DirectX::XMFLOAT2& _place) const noexcept;
    /// From the top of the screen to the bottom.
    [[nodiscard]] const std::array<Row, CELL_COUNT>& Rows() const noexcept
    {
      return m_rows;
    }
    [[nodiscard]] bool operator==(const ExploredRegion&) const = default;

    /// The JSON text that is kept until the next time.
    [[nodiscard]] std::string ToText() const;
    /// Nothing when it is no such text.
    [[nodiscard]] static std::optional<ExploredRegion> FromText(std::string_view _text);

  private:
    std::array<Row, CELL_COUNT> m_rows{};
  };

  /// Where a place in the region is in the picture in flight, in pixels from the middle of the region.
  [[nodiscard]] DirectX::XMFLOAT2 PictureOf(const DirectX::XMFLOAT2& _place) noexcept;
  /// Where the ship is, in the sector of the region.
  [[nodiscard]] DirectX::XMFLOAT2 ShipInRegion(const BattleSnapshot& _state) noexcept;

} // namespace Game
