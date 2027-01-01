#include "pch.h"

#include "Canvas.h"

namespace Game
{

  using DirectX::XMINT2;
  using Neuron::SpriteRect;
  using Neuron::Tint;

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

  Canvas::Canvas(const GameTextures& _textures)
    : m_large(MeasureAlphabet(_textures.images[static_cast<std::size_t>(TextureId::Interface)], LARGE_GLYPH_FIRST, 3)),
      m_small(MeasureAlphabet(_textures.images[static_cast<std::size_t>(TextureId::Interface)], SMALL_GLYPH_FIRST, 2))
  {
    for (std::size_t i = 0; i < TEXTURE_COUNT; ++i)
    {
      const Neuron::Image& image = _textures.images[i];
      m_pictureSizes[i] = {static_cast<std::int32_t>(image.widthPixels), static_cast<std::int32_t>(image.heightPixels)};
    }
  }

  void Canvas::AddPicture(TextureId _texture, std::uint32_t _slice, const XMINT2& _topLeft, Tint _tint)
  {
    const XMINT2& size = m_pictureSizes[static_cast<std::size_t>(_texture)];
    const std::size_t before = m_sprites.size();
    Add({0, 0, size.x, size.y}, _topLeft, _tint);
    if (m_sprites.size() > before)
    {
      Neuron::Sprite& sprite = m_sprites.back();
      sprite.textureIndex = static_cast<std::uint32_t>(_texture);
      sprite.slice = _slice;
      sprite.isSurface = DescribeTexture(_texture).isSurface ? 1U : 0U;
    }
  }

  void Canvas::AddPart(TextureId _texture, std::uint32_t _slice, const SpriteRect& _source, const XMINT2& _topLeft, std::int32_t _scale)
  {
    m_sprites.push_back({.x = _topLeft.x,
                         .y = _topLeft.y,
                         .width = _source.width * _scale,
                         .height = _source.height * _scale,
                         .source = _source,
                         .tint = {},
                         .textureIndex = static_cast<std::uint32_t>(_texture),
                         .slice = _slice,
                         .isSurface = DescribeTexture(_texture).isSurface ? 1U : 0U});
  }

  void Canvas::Add(const SpriteRect& _source, const XMINT2& _topLeft, Tint _tint)
  {
    const bool isVisible =
      _topLeft.x < SCREEN_WIDTH && _topLeft.y < SCREEN_HEIGHT && _topLeft.x + _source.width > 0 && _topLeft.y + _source.height > 0;
    if (isVisible)
    {
      m_sprites.push_back({_topLeft.x, _topLeft.y, _source.width, _source.height, _source, _tint});
    }
  }

  void Canvas::AddCentered(const SpriteRect& _source, const XMINT2& _center, Tint _tint)
  {
    Add(_source, {_center.x - _source.width / 2, _center.y - _source.height / 2}, _tint);
  }

  void Canvas::AddBar(const XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Tint _tint)
  {
    if (_width > 0)
    {
      m_sprites.push_back({_topLeft.x, _topLeft.y, _width, _height, WHITE, _tint});
    }
  }

  void Canvas::AddText(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topLeft, Tint _tint)
  {
    std::int32_t x = _topLeft.x;
    for (const char character : _text)
    {
      const std::int32_t index = character - ' ';
      if (index <= 0 || index >= static_cast<std::int32_t>(GLYPH_COUNT))
      {
        x += _alphabet.spacePixels;
        continue;
      }
      SpriteRect glyph = _alphabet.first;
      glyph.x += index * glyph.width;
      glyph.width = _alphabet.widthPixels[static_cast<std::size_t>(index)];
      Add(glyph, {x + 1, _topLeft.y + 1}, TEXT_SHADOW_COLOR);
      Add(glyph, {x, _topLeft.y}, _tint);
      x += glyph.width + 1;
    }
  }

  void Canvas::AddTextCentered(const Alphabet& _alphabet, std::string_view _text, std::int32_t _y, Tint _tint)
  {
    AddText(_alphabet, _text, {(SCREEN_WIDTH - TextWidth(_alphabet, _text)) / 2, _y}, _tint);
  }

  void Canvas::AddTextRight(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topRight, Tint _tint)
  {
    AddText(_alphabet, _text, {_topRight.x - TextWidth(_alphabet, _text), _topRight.y}, _tint);
  }

  void Canvas::AddCorners(const XMINT2& _center, const XMINT2& _half, Tint _tint)
  {
    constexpr std::int32_t CORNER = 6;
    for (const std::int32_t y : {-_half.y, _half.y})
    {
      AddBar({_center.x - _half.x, _center.y + y}, CORNER, 1, _tint);
      AddBar({_center.x + _half.x - CORNER + 1, _center.y + y}, CORNER, 1, _tint);
      const std::int32_t top = _center.y + (y < 0 ? y : y - CORNER + 1);
      AddBar({_center.x - _half.x, top}, 1, CORNER, _tint);
      AddBar({_center.x + _half.x, top}, 1, CORNER, _tint);
    }
  }

  void Canvas::AddArrow(const XMINT2& _pixel)
  {
    // An arrow that points at things, and not a crosshair: a click selects now.
    constexpr std::array<std::int32_t, 10> WIDTHS{1, 2, 3, 4, 5, 6, 7, 4, 2, 1};
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(WIDTHS.size()); ++i)
    {
      const std::int32_t width = WIDTHS[static_cast<std::size_t>(i)];
      AddBar({_pixel.x - 1, _pixel.y + i}, width + 2, 1, TEXT_SHADOW_COLOR);
      AddBar({_pixel.x, _pixel.y + i}, width, 1, TEXT_COLOR);
    }
  }

} // namespace Game
