#include "pch.h"

#include "Canvas.h"

#include "SceneTarget.h"

#include <utility>

namespace Neuron
{

  using DirectX::XMINT2;

  namespace
  {

    constexpr std::int32_t SCENE_WIDTH = SCENE_WIDTH_PIXELS;
    constexpr std::int32_t SCENE_HEIGHT = SCENE_HEIGHT_PIXELS;

    /// One direction of a sprite: where it begins and how long it is, on the scene and in its texture.
    struct Extent
    {
      std::int32_t& start;
      std::int32_t& length;
      std::int32_t& sourceStart;
      std::int32_t& sourceLength;
    };

    /// Returns false when nothing is left. An enlarged picture loses whole pixels of its own, because half of one cannot be drawn.
    bool Cut(const Extent& _extent, std::int32_t _from, std::int32_t _to) noexcept
    {
      const std::int32_t before = std::max(0, _from - _extent.start);
      const std::int32_t after = std::max(0, _extent.start + _extent.length - _to);
      if (_extent.sourceLength <= 1) // A bar, which is one pixel made longer.
      {
        _extent.start += before;
        _extent.length -= before + after;
        return _extent.length > 0;
      }
      const std::int32_t scale = _extent.length / _extent.sourceLength;
      const std::int32_t cellsBefore = (before + scale - 1) / scale;
      const std::int32_t cellsAfter = (after + scale - 1) / scale;
      _extent.start += cellsBefore * scale;
      _extent.length -= (cellsBefore + cellsAfter) * scale;
      _extent.sourceStart += cellsBefore;
      _extent.sourceLength -= cellsBefore + cellsAfter;
      return _extent.length > 0;
    }

  } // namespace

  Canvas::Canvas(Desc _desc)
    : m_desc(std::move(_desc))
  {
  }

  void Canvas::Push(const Sprite& _sprite)
  {
    Sprite sprite = _sprite;
    if (m_clip.has_value())
    {
      SpriteRect& source = sprite.source;
      if (!Cut({sprite.x, sprite.width, source.x, source.width}, m_clip->topLeft.x, m_clip->Right()) ||
          !Cut({sprite.y, sprite.height, source.y, source.height}, m_clip->topLeft.y, m_clip->Bottom()))
      {
        return;
      }
    }
    m_sprites.push_back(sprite);
  }

  void Canvas::AddSprites(std::span<const Sprite> _sprites)
  {
    for (const Sprite& sprite : _sprites)
    {
      Push(sprite);
    }
  }

  void Canvas::AddPicture(std::uint32_t _texture, std::uint32_t _slice, const XMINT2& _topLeft, Tint _tint, std::uint32_t _palette)
  {
    const auto& [size, isSurface] = m_desc.textures[_texture];
    if (_topLeft.x < SCENE_WIDTH && _topLeft.y < SCENE_HEIGHT && _topLeft.x + size.x > 0 && _topLeft.y + size.y > 0)
    {
      Push({.x = _topLeft.x,
            .y = _topLeft.y,
            .width = size.x,
            .height = size.y,
            .source = {0, 0, size.x, size.y},
            .tint = _tint,
            .textureIndex = _texture,
            .slice = _slice,
            .palette = isSurface ? _palette + 1 : 0U});
    }
  }

  void Canvas::AddPart(std::uint32_t _texture, std::uint32_t _slice, const SpriteRect& _source, const XMINT2& _topLeft, std::int32_t _scale,
                       Tint _tint)
  {
    Push({.x = _topLeft.x,
          .y = _topLeft.y,
          .width = _source.width * _scale,
          .height = _source.height * _scale,
          .source = _source,
          .tint = _tint,
          .textureIndex = _texture,
          .slice = _slice,
          .palette = m_desc.textures[_texture].isSurface ? 1U : 0U});
  }

  void Canvas::Add(const SpriteRect& _source, const XMINT2& _topLeft, Tint _tint)
  {
    const bool isVisible =
      _topLeft.x < SCENE_WIDTH && _topLeft.y < SCENE_HEIGHT && _topLeft.x + _source.width > 0 && _topLeft.y + _source.height > 0;
    if (isVisible)
    {
      Push({_topLeft.x, _topLeft.y, _source.width, _source.height, _source, _tint});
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
      Push({_topLeft.x, _topLeft.y, _width, _height, m_desc.white, _tint});
    }
  }

  void Canvas::AddText(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topLeft, Tint _tint)
  {
    AddGlyphs(_alphabet, _text, {_topLeft.x + 1, _topLeft.y + 1}, m_desc.shadow);
    AddGlyphs(_alphabet, _text, _topLeft, _tint);
  }

  void Canvas::AddInk(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topLeft, Tint _tint)
  {
    AddGlyphs(_alphabet, _text, _topLeft, _tint);
  }

  void Canvas::AddGlyphs(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topLeft, Tint _tint)
  {
    std::int32_t x = _topLeft.x;
    while (!_text.empty())
    {
      const std::size_t index = TakeGlyph(_text);
      if (index == 0)
      {
        x += _alphabet.spacePixels;
        continue;
      }
      SpriteRect glyph = CellOf(_alphabet.rows, index);
      glyph.width = _alphabet.widthPixels[index];
      const std::int32_t y = _topLeft.y - (index < ASCII_GLYPH_COUNT ? 0 : _alphabet.rows.risePixels);
      Add(glyph, {x, y}, _tint);
      x += glyph.width + 1;
    }
  }

  void Canvas::AddTextCentered(const Alphabet& _alphabet, std::string_view _text, std::int32_t _y, Tint _tint)
  {
    AddText(_alphabet, _text, {(SCENE_WIDTH - TextWidth(_alphabet, _text)) / 2, _y}, _tint);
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

  void Canvas::AddArrow(const XMINT2& _pixel, Tint _tint)
  {
    // An arrow that points at things, and not a crosshair: a click selects now.
    constexpr std::array<std::int32_t, 10> WIDTHS{1, 2, 3, 4, 5, 6, 7, 4, 2, 1};
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(WIDTHS.size()); ++i)
    {
      const std::int32_t width = WIDTHS[static_cast<std::size_t>(i)];
      AddBar({_pixel.x - 1, _pixel.y + i}, width + 2, 1, m_desc.shadow);
      AddBar({_pixel.x, _pixel.y + i}, width, 1, _tint);
    }
  }

} // namespace Neuron
