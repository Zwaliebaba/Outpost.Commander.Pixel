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

  inline constexpr std::size_t ASCII_GLYPH_COUNT = 95;    // 32 to 126.
  inline constexpr std::size_t ACCENTED_GLYPH_COUNT = 96; // U+00A0 to U+00FF, the letters of Western Europe.
  inline constexpr std::size_t GLYPH_COUNT = ASCII_GLYPH_COUNT + ACCENTED_GLYPH_COUNT;

  /// Where the letters of one size are in their texture. There are two rows, and the cells of each follow to the right.
  struct GlyphRows
  {
    SpriteRect ascii;            // The cell of the space.
    SpriteRect accented;         // That of U+00A0. It is higher, with the marks above the capitals.
    std::int32_t risePixels = 0; // The rows of that cell above the capitals.
  };

  /// The letters of one size, drawn in a texture (ADR-010).
  struct Alphabet
  {
    GlyphRows rows;
    std::int32_t spacePixels = 0;
    std::int32_t capitalPixels = 0;                      // The height of a capital, from the top of its cell.
    std::array<std::int32_t, GLYPH_COUNT> widthPixels{}; // Without the empty column behind it. 0 for a glyph that was not drawn.
  };

  /// Reads from the picture how wide every glyph is.
  [[nodiscard]] Alphabet MeasureAlphabet(const Image& _picture, const GlyphRows& _rows, std::int32_t _spacePixels);
  /// Without regard to how wide the glyph is.
  [[nodiscard]] SpriteRect CellOf(const GlyphRows& _rows, std::size_t _glyph) noexcept;
  /// Takes the first character off a text in UTF-8, and says which glyph it is. 0 is the space, and also a character without a glyph.
  [[nodiscard]] std::size_t TakeGlyph(std::string_view& _text) noexcept;
  /// Whether every character of the text was drawn. Whoever writes a text in a new language has to know that.
  [[nodiscard]] bool CanWrite(const Alphabet& _alphabet, std::string_view _text) noexcept;
  [[nodiscard]] std::int32_t TextWidth(const Alphabet& _alphabet, std::string_view _text) noexcept;
  /// Breaks a text into lines that are no wider than this, between its words.
  [[nodiscard]] std::vector<std::string_view> WrapText(const Alphabet& _alphabet, std::string_view _text, std::int32_t _widthPixels);

} // namespace Neuron
