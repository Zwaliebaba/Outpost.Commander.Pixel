#include "pch.h"

#include "Alphabet.h"

namespace Neuron
{

  Alphabet MeasureAlphabet(const Image& _picture, const SpriteRect& _first, std::int32_t _spacePixels)
  {
    Alphabet alphabet{.first = _first, .spacePixels = _spacePixels};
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
      const std::int32_t left = _first.x + static_cast<std::int32_t>(i) * _first.width;
      for (std::int32_t y = 0; y < _first.height; ++y)
      {
        for (std::int32_t x = 0; x < _first.width; ++x)
        {
          if (isDrawn(left + x, _first.y + y))
          {
            alphabet.widthPixels[i] = std::max(alphabet.widthPixels[i], x + 1);
            alphabet.capitalPixels = i == CAPITAL ? y + 1 : alphabet.capitalPixels;
          }
        }
      }
    }
    return alphabet;
  }

  std::int32_t TextWidth(const Alphabet& _alphabet, std::string_view _text) noexcept
  {
    std::int32_t width = 0;
    for (const char character : _text)
    {
      const auto glyph = static_cast<std::size_t>(static_cast<unsigned char>(character)) - ' ';
      const bool isGlyph = character > ' ' && glyph < GLYPH_COUNT;
      width += isGlyph ? _alphabet.widthPixels[glyph] + 1 : _alphabet.spacePixels;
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
