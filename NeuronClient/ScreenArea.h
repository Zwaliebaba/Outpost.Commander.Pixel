#pragma once

#include <DirectXMath.h>

#include <cstdint>

namespace Neuron
{

  /// A rectangle of the scene, in whole pixels. What can be clicked is drawn and tested with the same one.
  struct ScreenArea
  {
    DirectX::XMINT2 topLeft{};
    DirectX::XMINT2 size{};

    [[nodiscard]] constexpr std::int32_t Right() const noexcept // The first column beside it.
    {
      return topLeft.x + size.x;
    }
    [[nodiscard]] constexpr std::int32_t Bottom() const noexcept // The first row below it.
    {
      return topLeft.y + size.y;
    }
    [[nodiscard]] constexpr DirectX::XMINT2 Middle() const noexcept
    {
      return {topLeft.x + size.x / 2, topLeft.y + size.y / 2};
    }
    [[nodiscard]] constexpr bool Contains(const DirectX::XMINT2& _pixel) const noexcept
    {
      return _pixel.x >= topLeft.x && _pixel.y >= topLeft.y && _pixel.x < Right() && _pixel.y < Bottom();
    }
  };

} // namespace Neuron
