#pragma once

#include "GameTextures.h"
#include "SceneTarget.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

  inline constexpr std::int32_t SCREEN_WIDTH = Neuron::SCENE_WIDTH_PIXELS;
  inline constexpr std::int32_t SCREEN_HEIGHT = Neuron::SCENE_HEIGHT_PIXELS;
  inline constexpr std::int32_t CENTER_X = SCREEN_WIDTH / 2;
  inline constexpr std::int32_t CENTER_Y = SCREEN_HEIGHT / 2;

  // The colors have a fixed meaning (Design/15-Look-and-Interface.md).
  inline constexpr Neuron::Tint TEXT_COLOR{232, 236, 248, 255};
  inline constexpr Neuron::Tint TEXT_SHADOW_COLOR{6, 6, 16, 255}; // Keeps letters apart from what they lie over.
  inline constexpr Neuron::Tint QUIET_TEXT_COLOR{146, 154, 184, 255};
  inline constexpr Neuron::Tint QUEST_COLOR{255, 206, 84, 255};
  inline constexpr Neuron::Tint SCANNER_COLOR{96, 210, 236, 255};
  inline constexpr Neuron::Tint PANEL_COLOR{10, 12, 28, 205};
  inline constexpr Neuron::Tint EMPTY_BAR_COLOR{34, 38, 60, 255};
  inline constexpr Neuron::Tint ENEMY_COLOR{240, 78, 66, 255};
  inline constexpr Neuron::Tint HULL_COLOR{94, 214, 120, 255};
  inline constexpr Neuron::Tint SHIELD_COLOR{92, 170, 255, 255};
  inline constexpr Neuron::Tint FRIEND_COLOR{140, 190, 255, 255};
  inline constexpr Neuron::Tint COLD_COLOR{92, 140, 255, 255};
  inline constexpr Neuron::Tint WARM_COLOR{255, 206, 84, 255};
  inline constexpr Neuron::Tint HOT_COLOR{255, 112, 48, 255};

  /// Breaks a text into lines that are no wider than this, between its words.
  [[nodiscard]] std::vector<std::string_view> WrapText(const Alphabet& _alphabet, std::string_view _text, std::int32_t _widthPixels);

  /// The sprites of one frame, and how to add pictures, bars and letters to them. Every screen of the game is drawn on one.
  class Canvas
  {
  public:
    explicit Canvas(const GameTextures& _textures);

    void Clear() noexcept
    {
      m_sprites.clear();
    }
    [[nodiscard]] std::span<const Neuron::Sprite> Sprites() const noexcept
    {
      return m_sprites;
    }
    /// For flying, warnings, crew and story.
    [[nodiscard]] const Alphabet& Large() const noexcept
    {
      return m_large;
    }
    /// For names, lists, values and descriptions.
    [[nodiscard]] const Alphabet& Small() const noexcept
    {
      return m_small;
    }
    /// In pixels.
    [[nodiscard]] const DirectX::XMINT2& PictureSize(TextureId _texture) const noexcept
    {
      return m_pictureSizes[static_cast<std::size_t>(_texture)];
    }

    /// One picture of a texture other than the interface.
    void AddPicture(TextureId _texture, std::uint32_t _slice, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint = {});
    /// A part of a picture, each of its pixels as so many on the scene.
    void AddPart(TextureId _texture, std::uint32_t _slice, const Neuron::SpriteRect& _source, const DirectX::XMINT2& _topLeft,
                 std::int32_t _scale = 1);
    /// A part of the interface texture.
    void Add(const Neuron::SpriteRect& _source, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint = {});
    void AddCentered(const Neuron::SpriteRect& _source, const DirectX::XMINT2& _center, Neuron::Tint _tint = {});
    void AddBar(const DirectX::XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Neuron::Tint _tint);
    void AddText(const Alphabet& _alphabet, std::string_view _text, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint);
    void AddTextCentered(const Alphabet& _alphabet, std::string_view _text, std::int32_t _y, Neuron::Tint _tint);
    void AddTextRight(const Alphabet& _alphabet, std::string_view _text, const DirectX::XMINT2& _topRight, Neuron::Tint _tint);
    void AddCorners(const DirectX::XMINT2& _center, const DirectX::XMINT2& _half, Neuron::Tint _tint);
    /// The mouse, where it points at things.
    void AddArrow(const DirectX::XMINT2& _pixel);

  private:
    std::vector<Neuron::Sprite> m_sprites;
    std::array<DirectX::XMINT2, TEXTURE_COUNT> m_pictureSizes{}; // For every TextureId.
    Alphabet m_large;
    Alphabet m_small;
  };

} // namespace Game
