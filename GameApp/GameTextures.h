#pragma once

#include "Image.h"
#include "Salvage.h"
#include "Sprite.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

namespace Game
{

  inline constexpr std::int32_t FACING_COUNT = 16; // Of every ship.
  inline constexpr std::int32_t FLAME_COUNT = 3;   // Of the Wren: engines off, a small flame and a full one.

  inline constexpr std::uint32_t ROCK_ROTATION_FRAME_COUNT = 32; // For each shape, one full turn around its axis.

  /// The slices of Outpost.dds, in the order of its frame collections. Red lamps signal emergency power; yellow ones signal full power.
  enum class OutpostFrame : std::uint32_t
  {
    Restored,
    Abandoned,
    Supplied,
    RestoredBeaconDark,
    SuppliedBeaconDark,
    FullPowerFirstLamp,
    FullPowerHangar,
    FullPowerWindow,
    EmergencyFirstLamp,
    EmergencyHangar
  };
  inline constexpr std::uint32_t OUTPOST_FRAME_COUNT = 10;

  /// Each is one DDS file of the same name in Assets/Textures. Tools/RenderSprites.py makes the objects, Tools/BakeSprites.py the rest.
  enum class TextureId : std::uint8_t
  {
    Interface,
    Planet,
    Wren,
    WrenFits,
    Ram,
    Lurker,
    Rock,
    Outpost,
    Wreck,
    Finds,
    Freighter,
    Scout,
    EscapePod,
    ScoutWreck,
    Beacon,
    CargoCrate,
    AccessCard,
    WrenWreck,
    RamWreck,
    LurkerWreck,
    MvpUi,
    CrewPortraits,
    MvpEffects,
    Rooms // Of the station. Tools/BakeRooms.py makes them.
  };
  inline constexpr std::size_t TEXTURE_COUNT = 24;

  /// The on-disk contract of one game texture (ADR-008).
  struct TextureDescription
  {
    std::string_view name;
    std::uint32_t sliceCount;
    bool isSurface;
  };

  /// The picture of WrenFits that shows a find on a Wren which points this way. It holds only what the find changes, and goes on top of the
  /// ship and of any other find.
  [[nodiscard]] constexpr std::uint32_t FitSlice(FindKind _kind, std::uint32_t _facing) noexcept
  {
    return static_cast<std::uint32_t>(_kind) * static_cast<std::uint32_t>(FACING_COUNT) + _facing;
  }

  [[nodiscard]] const TextureDescription& DescribeTexture(TextureId _texture) noexcept;

  /// Everything the renderer needs, with the textures in the order of TextureId.
  struct GameTextures
  {
    std::vector<Neuron::Image> images;
    Neuron::Image palette;
  };

  // The layout of Interface.dds. Tools/BakeSprites.py repeats it: change one, change the other.
  inline constexpr std::size_t GLYPH_COUNT = 95; // ASCII 32 to 126.
  inline constexpr Neuron::SpriteRect LARGE_GLYPH_FIRST{0, 0, 6, 8};
  inline constexpr Neuron::SpriteRect SMALL_GLYPH_FIRST{0, 8, 6, 8};
  inline constexpr Neuron::SpriteRect WHITE{1, 1, 1, 1};
  inline constexpr std::int32_t ARROW_COUNT = 8;
  inline constexpr Neuron::SpriteRect ARROW_FIRST{0, 16, 12, 12}; // Clockwise from the right of the screen.
  inline constexpr Neuron::SpriteRect GRID_CELL{96, 16, 64, 16};
  inline constexpr Neuron::SpriteRect ABILITY_FIRST{160, 16, 16, 16}; // In the order of Ability, without None.

  /// The letters of one size (ADR-010).
  struct Alphabet
  {
    Neuron::SpriteRect first; // The cell of the first glyph. The others follow to the right.
    std::int32_t spacePixels = 0;
    std::array<std::int32_t, GLYPH_COUNT> widthPixels{}; // Without the empty column behind it. 0 for a glyph that was not drawn.
  };

  /// Reads from the interface texture how wide every glyph is.
  [[nodiscard]] Alphabet MeasureAlphabet(const Neuron::Image& _interface, const Neuron::SpriteRect& _first, std::int32_t _spacePixels);
  [[nodiscard]] std::int32_t TextWidth(const Alphabet& _alphabet, std::string_view _text) noexcept;

  /// Throws std::runtime_error when a file is missing or its picture count does not match the game.
  [[nodiscard]] GameTextures LoadGameTextures(const std::filesystem::path& _directory);

} // namespace Game
