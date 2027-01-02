#pragma once

#include "Canvas.h"
#include "SceneSize.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>

namespace Game
{

  struct GameTextures;
  enum class TextureId : std::uint8_t;

  inline constexpr std::int32_t SCREEN_WIDTH = Neuron::SCENE_WIDTH_PIXELS;
  inline constexpr std::int32_t SCREEN_HEIGHT = Neuron::SCENE_HEIGHT_PIXELS;
  inline constexpr std::int32_t CENTER_X = SCREEN_WIDTH / 2;
  inline constexpr std::int32_t CENTER_Y = SCREEN_HEIGHT / 2;

  // The colors have a fixed meaning (Design/15-Look-and-Interface.md).
  inline constexpr Neuron::Tint TEXT_COLOR{236, 232, 218, 255};
  inline constexpr Neuron::Tint TEXT_SHADOW_COLOR{6, 8, 18, 255}; // Keeps letters apart from what they lie over.
  inline constexpr Neuron::Tint QUIET_TEXT_COLOR{146, 152, 172, 255};
  inline constexpr Neuron::Tint QUEST_COLOR{255, 206, 84, 255};
  inline constexpr Neuron::Tint SCANNER_COLOR{96, 210, 236, 255};
  inline constexpr Neuron::Tint PANEL_COLOR{10, 13, 26, 215};
  // Of every screen that is not space.
  inline constexpr Neuron::Tint GROUND_COLOR{8, 10, 22, 255};
  inline constexpr Neuron::Tint HEAD_COLOR{20, 24, 40, 255};
  inline constexpr Neuron::Tint FRAME_COLOR{58, 66, 92, 255};
  inline constexpr Neuron::Tint CHOSEN_COLOR{38, 46, 74, 255};
  inline constexpr Neuron::Tint EMPTY_BAR_COLOR{34, 38, 56, 255};
  inline constexpr Neuron::Tint ENEMY_COLOR{240, 78, 66, 255};
  inline constexpr Neuron::Tint HULL_COLOR{94, 210, 116, 255};
  inline constexpr Neuron::Tint SHIELD_COLOR{96, 184, 244, 255};
  inline constexpr Neuron::Tint FRIEND_COLOR{140, 190, 255, 255};
  inline constexpr Neuron::Tint DOCK_UNLIT_COLOR{146, 152, 172, 90};
  inline constexpr Neuron::Tint COLD_COLOR{92, 140, 255, 255};
  inline constexpr Neuron::Tint WARM_COLOR{255, 206, 84, 255};
  inline constexpr Neuron::Tint HOT_COLOR{250, 126, 52, 255};

  /// The palette that gives a surface its colors (ADR-037). In the order of Palette.dds: Normal, and then Art/PaletteLooks.json.
  enum class Look : std::uint8_t
  {
    Normal,
    Hit,    // Bright for a moment.
    Friend, // The ship of another commander, never to be taken for your own.
    Warren, // Dark and cold rock, and the empty boxes between it.
    Wanted, // What the story asks for.
    Theirs  // What the Raiders left.
  };
  inline constexpr std::size_t LOOK_COUNT = 6;

  /// What an arrow or a name is about. Each has its own shape, so that it does not depend on the color alone.
  enum class Mark : std::uint8_t
  {
    Home,
    Task, // Where to go now.
    Place,
    Raider,
    LostRaider, // Where it was, or where something warm is.
    Friend
  };

  /// The canvas of the engine with the textures of the game, by their names.
  class GameCanvas : public Neuron::Canvas
  {
  public:
    explicit GameCanvas(const GameTextures& _textures);

    /// In pixels.
    [[nodiscard]] const DirectX::XMINT2& PictureSize(TextureId _texture) const noexcept
    {
      return Canvas::PictureSize(static_cast<std::uint32_t>(_texture));
    }
    void AddPicture(TextureId _texture, std::uint32_t _slice, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint = {})
    {
      Canvas::AddPicture(static_cast<std::uint32_t>(_texture), _slice, _topLeft, _tint);
    }
    void AddPicture(TextureId _texture, std::uint32_t _slice, const DirectX::XMINT2& _topLeft, Look _look)
    {
      Canvas::AddPicture(static_cast<std::uint32_t>(_texture), _slice, _topLeft, {}, static_cast<std::uint32_t>(_look));
    }
    void AddPart(TextureId _texture, std::uint32_t _slice, const Neuron::SpriteRect& _source, const DirectX::XMINT2& _topLeft,
                 std::int32_t _scale = 1, Neuron::Tint _tint = {})
    {
      Canvas::AddPart(static_cast<std::uint32_t>(_texture), _slice, _source, _topLeft, _scale, _tint);
    }
    /// Seven by seven pixels.
    void AddMark(const DirectX::XMINT2& _topLeft, Mark _mark, Neuron::Tint _tint);
  };

} // namespace Game
