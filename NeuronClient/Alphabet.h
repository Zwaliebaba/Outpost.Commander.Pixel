#pragma once

#include "Image.h"
#include "Sprite.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace Neuron
{

  inline constexpr std::size_t GLYPH_COUNT = 95; // ASCII 32 to 126.

  /// The letters of one size, drawn in a texture (ADR-010).
  struct Alphabet
  {
    SpriteRect first; // The cell of the first glyph. The others follow to the right.
    std::int32_t spacePixels = 0;
    std::int32_t capitalPixels = 0;                      // The height of a capital, from the top of its cell.
    std::array<std::int32_t, GLYPH_COUNT> widthPixels{}; // Without the empty column behind it. 0 for a glyph that was not drawn.
  };

  /// Reads from the picture how wide every glyph is.
  [[nodiscard]] Alphabet MeasureAlphabet(const Image& _picture, const SpriteRect& _first, std::int32_t _spacePixels);
  [[nodiscard]] std::int32_t TextWidth(const Alphabet& _alphabet, std::string_view _text) noexcept;
  /// Breaks a text into lines that are no wider than this, between its words.
  [[nodiscard]] std::vector<std::string_view> WrapText(const Alphabet& _alphabet, std::string_view _text, std::int32_t _widthPixels);

} // namespace Neuron
