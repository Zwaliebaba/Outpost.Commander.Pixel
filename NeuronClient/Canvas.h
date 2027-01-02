#pragma once

#include "Alphabet.h"
#include "ScreenArea.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Neuron
{

  /// What a canvas has to know of a texture.
  struct CanvasTexture
  {
    DirectX::XMINT2 sizePixels{};
    bool isSurface = false; // It holds material and light, and a palette has the colors (ADR-008).
  };

  /// The sprites of one frame, and how to add pictures, bars and letters to them (ADR-024). Every screen of a game is drawn on one. What can
  /// be clicked is in Controls.h.
  class Canvas
  {
  public:
    struct Desc
    {
      std::vector<CanvasTexture> textures; // In the order of the renderer. The first one has the letters.
      SpriteRect white;                    // One white pixel in the first one, for bars.
      Alphabet largeLetters;
      Alphabet smallLetters; // Not "small", which a header of Windows defines as char.
      Tint shadow;           // Of letters and the arrow. Keeps them apart from what they lie over.
    };

    explicit Canvas(Desc _desc);

    void Clear() noexcept
    {
      m_sprites.clear();
      m_clip.reset();
    }
    [[nodiscard]] std::span<const Sprite> Sprites() const noexcept
    {
      return m_sprites;
    }
    /// For what has to be read at a glance.
    [[nodiscard]] const Alphabet& Large() const noexcept
    {
      return m_desc.largeLetters;
    }
    /// For names, lists, values and descriptions.
    [[nodiscard]] const Alphabet& Small() const noexcept
    {
      return m_desc.smallLetters;
    }
    /// In pixels.
    [[nodiscard]] const DirectX::XMINT2& PictureSize(std::uint32_t _texture) const noexcept
    {
      return m_desc.textures[_texture].sizePixels;
    }

    /// Until StopClipping or Clear, nothing is drawn outside this area. For a list that is longer than its panel.
    void ClipTo(const ScreenArea& _area) noexcept
    {
      m_clip = _area;
    }
    void StopClipping() noexcept
    {
      m_clip.reset();
    }

    /// What another canvas with the same textures has drawn. For something that lies over a whole screen.
    void AddSprites(std::span<const Sprite> _sprites);
    /// One picture of a texture other than the first. A surface takes its colors from the palette with this number, counted from 0.
    void AddPicture(std::uint32_t _texture, std::uint32_t _slice, const DirectX::XMINT2& _topLeft, Tint _tint = {},
                    std::uint32_t _palette = 0);
    /// A part of a picture, each of its pixels as so many on the scene.
    void AddPart(std::uint32_t _texture, std::uint32_t _slice, const SpriteRect& _source, const DirectX::XMINT2& _topLeft,
                 std::int32_t _scale = 1, Tint _tint = {});
    /// A part of the first texture.
    void Add(const SpriteRect& _source, const DirectX::XMINT2& _topLeft, Tint _tint = {});
    void AddCentered(const SpriteRect& _source, const DirectX::XMINT2& _center, Tint _tint = {});
    void AddBar(const DirectX::XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Tint _tint);
    void AddText(const Alphabet& _alphabet, std::string_view _text, const DirectX::XMINT2& _topLeft, Tint _tint);
    /// Without the shadow, for dark writing on light paper.
    void AddInk(const Alphabet& _alphabet, std::string_view _text, const DirectX::XMINT2& _topLeft, Tint _tint);
    /// In the middle of the scene.
    void AddTextCentered(const Alphabet& _alphabet, std::string_view _text, std::int32_t _y, Tint _tint);
    void AddTextRight(const Alphabet& _alphabet, std::string_view _text, const DirectX::XMINT2& _topRight, Tint _tint);
    void AddCorners(const DirectX::XMINT2& _center, const DirectX::XMINT2& _half, Tint _tint);
    /// The mouse, where it points at things.
    void AddArrow(const DirectX::XMINT2& _pixel, Tint _tint);

  private:
    void AddGlyphs(const Alphabet& _alphabet, std::string_view _text, const DirectX::XMINT2& _topLeft, Tint _tint);
    /// Every sprite goes through here, and loses what lies outside the clip.
    void Push(const Sprite& _sprite);

    Desc m_desc;
    std::vector<Sprite> m_sprites;
    std::optional<ScreenArea> m_clip;
  };

} // namespace Neuron
