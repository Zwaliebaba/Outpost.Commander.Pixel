#include "pch.h"

#include "Alphabet.h"

namespace Neuron
{

  Alphabet MeasureAlphabet(const Image& _picture, const GlyphRows& _rows, std::int32_t _spacePixels)
  {
    Alphabet alphabet{.rows = _rows, .spacePixels = _spacePixels};
    constexpr std::size_t TEXEL_BYTES = 4;
    constexpr std::size_t ALPHA_BYTE = 3;
    constexpr std::size_t CAPITAL = 'H' - ' ';
    const auto isDrawn = [&](std::int32_t _x, std::int32_t _y)
    {
      const std::size_t texel = static_cast<std::size_t>(_y) * _picture.widthPixels + static_cast<std::size_t>(_x);
      return _picture.bytes.at(texel * TEXEL_BYTES + ALPHA_BYTE) != std::byte{0};
    };
    // The first cell is the space. It is solid white, for bars, and has no width of its own.
    for (std::size_t i = 1; i < GLYPH_COUNT; ++i)
    {
      const SpriteRect cell = CellOf(_rows, i);
      for (std::int32_t y = 0; y < cell.height; ++y)
      {
        for (std::int32_t x = 0; x < cell.width; ++x)
        {
          if (isDrawn(cell.x + x, cell.y + y))
          {
            alphabet.widthPixels[i] = std::max(alphabet.widthPixels[i], x + 1);
            alphabet.capitalPixels = i == CAPITAL ? y + 1 : alphabet.capitalPixels;
          }
        }
      }
    }
    return alphabet;
  }

  SpriteRect CellOf(const GlyphRows& _rows, std::size_t _glyph) noexcept
  {
    const bool isAscii = _glyph < ASCII_GLYPH_COUNT;
    SpriteRect cell = isAscii ? _rows.ascii : _rows.accented;
    cell.x += static_cast<std::int32_t>(isAscii ? _glyph : _glyph - ASCII_GLYPH_COUNT) * cell.width;
    return cell;
  }

  std::size_t TakeGlyph(std::string_view& _text) noexcept
  {
    constexpr unsigned FIRST_ACCENTED = 0xA0;
    const auto byteAt = [&_text](std::size_t _index) { return static_cast<unsigned>(static_cast<unsigned char>(_text[_index])); };
    const unsigned first = byteAt(0);
    std::size_t length = 1;
    while (length < _text.size() && (byteAt(length) & 0xC0U) == 0x80U) // The bytes that go on with the same character.
    {
      ++length;
    }
    // U+0080 to U+00FF are two bytes, and the first one is C2 or C3.
    const bool isShort = length == 2 && (first == 0xC2U || first == 0xC3U);
    const unsigned character = isShort ? ((first & 0x03U) << 6U) | (byteAt(1) & 0x3FU) : first;
    const bool isKnown = isShort || length == 1;
    _text.remove_prefix(length);
    if (isKnown && character >= ' ' && character - ' ' < ASCII_GLYPH_COUNT)
    {
      return character - ' ';
    }
    return isShort && character >= FIRST_ACCENTED ? ASCII_GLYPH_COUNT + character - FIRST_ACCENTED : 0;
  }

  bool CanWrite(const Alphabet& _alphabet, std::string_view _text) noexcept
  {
    while (!_text.empty())
    {
      const bool isSpace = _text.front() == ' ';
      if (_alphabet.widthPixels[TakeGlyph(_text)] == 0 && !isSpace)
      {
        return false;
      }
    }
    return true;
  }

  std::int32_t TextWidth(const Alphabet& _alphabet, std::string_view _text) noexcept
  {
    std::int32_t width = 0;
    while (!_text.empty())
    {
      const std::size_t glyph = TakeGlyph(_text);
      width += glyph > 0 ? _alphabet.widthPixels[glyph] + 1 : _alphabet.spacePixels;
    }
    return std::max(width - 1, 0); // No empty column behind the last one.
  }

  std::vector<std::string_view> WrapText(const Alphabet& _alphabet, std::string_view _text, std::int32_t _widthPixels)
  {
    std::vector<std::string_view> lines;
    while (!_text.empty())
    {
      std::size_t length = _text.size();
      while (TextWidth(_alphabet, _text.substr(0, length)) > _widthPixels)
      {
        const std::size_t space = _text.substr(0, length).rfind(' ');
        if (space == std::string_view::npos)
        {
          break; // One word that is too long. It has to go somewhere.
        }
        length = space;
      }
      lines.push_back(_text.substr(0, length));
      _text.remove_prefix(std::min(length + 1, _text.size()));
    }
    return lines;
  }

} // namespace Neuron
