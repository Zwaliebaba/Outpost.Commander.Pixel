#pragma once

#include <cstdint>

namespace Neuron
{

  /// A rectangle in a texture, in pixels.
  struct SpriteRect
  {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
  };

  /// Multiplies the sprite's own color.
  struct Tint
  {
    std::uint8_t red = 255;
    std::uint8_t green = 255;
    std::uint8_t blue = 255;
    std::uint8_t alpha = 255;
  };

  /// One sprite on the scene, as the GPU reads it. Positions are whole pixels, so nothing ever lands between two of them.
  struct Sprite
  {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
    SpriteRect source;
    Tint tint;
    std::uint32_t textureIndex = 0;
    std::uint32_t slice = 0;
    /// 0: the texture has the colors. 1 and up: it holds material and light (ADR-008), and the palette with this number has the color.
    std::uint32_t palette = 0;
  };
  static_assert(sizeof(Sprite) == 48);

} // namespace Neuron
