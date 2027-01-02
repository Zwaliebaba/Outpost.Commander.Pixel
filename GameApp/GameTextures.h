#pragma once

#include "Alphabet.h"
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
  inline constexpr std::int32_t FLAME_COUNT = 3;   // Engines off, a small flame and a full one.
  inline constexpr std::uint32_t SHIP_SLICE_COUNT =
    2U * static_cast<std::uint32_t>(FLAME_COUNT * FACING_COUNT); // With the secondary lamp off or on.

  inline constexpr std::uint32_t ROCK_ROTATION_FRAME_COUNT = 32; // For each shape, one full turn around its axis.
  inline constexpr std::uint32_t RADAR_DISH_FRAME_COUNT = 24;
  inline constexpr std::uint32_t WRECK_DEBRIS_FRAME_COUNT = 8;
  inline constexpr std::uint32_t SHIP_WRECK_DEBRIS_FRAME_COUNT = 4;
  inline constexpr std::uint32_t WRECK_SPARK_COUNT = 2; // The same debris angles, with sparks absent or present.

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
    EmergencyHangar,
    Unfolding // The mast and the radiators on their way out, for a moment.
  };
  inline constexpr std::uint32_t OUTPOST_FRAME_COUNT = 11;

  /// The buoy's three states, followed by two extra pictures of its active signal.
  enum class BeaconFrame : std::uint32_t
  {
    Offline,
    Active,
    Damaged,
    ActiveDark,
    ActivePulse
  };
  inline constexpr std::uint32_t BEACON_FRAME_COUNT = 5;

  /// The slices of FirstEvening.dds, each as large as the screen.
  enum class ScenePicture : std::uint32_t
  {
    Beds,
    HaldensRoom,
    BedsInRed, // Before the breaker does its work. Then the lamps come on, the furthest one first.
    BedsOneLamp,
    BedsTwoLamps,
    Hangar,
    Stores // Open, with the list of the ships.
  };
  inline constexpr std::uint32_t SCENE_PICTURE_COUNT = 7;

  /// Each is one DDS file of the same name in Assets/Textures. Tools/RenderSprites.py makes the objects, Tools/BakeSprites.py the rest.
  enum class TextureId : std::uint8_t
  {
    Interface, // The first, because the canvas takes its letters from there.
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
    Rooms,        // Of the station. Tools/BakeRooms.py makes them, and the next.
    FirstEvening, // As large as the screen: the forty beds, and the room of Commander Halden.
    RadarDish,
    Courier, // The scout in our colors. Tools/PaintOwnShips.py makes it, and all that follow.
    CourierWreck,
    OwnRam,
    DisguisedRam, // In the colors of the Raiders, with green lamps.
    Ice
  };
  inline constexpr std::size_t TEXTURE_COUNT = 31;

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

  /// A ship has the same facing in every engine and navigation lamp state. The primary lamps are always illuminated.
  [[nodiscard]] std::uint32_t ShipAnimationSlice(std::uint32_t _facing, float _elapsedSeconds, bool _isThrusting,
                                                 bool _isBoosting = false) noexcept;
  [[nodiscard]] OutpostFrame OutpostMastFrame(float _elapsedSeconds, bool _isSupplied = false) noexcept;
  [[nodiscard]] std::uint32_t RadarDishSlice(float _elapsedSeconds, bool _isPowered) noexcept;
  [[nodiscard]] BeaconFrame ActiveBeaconFrame(float _elapsedSeconds) noexcept;
  /// The shipwreck hull keeps its facing. Loose fragments revolve in place and the exposed machinery occasionally sparks.
  [[nodiscard]] std::uint32_t WreckAnimationSlice(TextureId _texture, std::uint32_t _facing, float _elapsedSeconds) noexcept;
  /// The art inspector plays an object's animation while keeping its selected facing or story state.
  [[nodiscard]] std::uint32_t PreviewAnimationSlice(TextureId _texture, std::uint32_t _slice, float _elapsedSeconds) noexcept;

  /// Everything the renderer needs, with the textures in the order of TextureId.
  struct GameTextures
  {
    std::vector<Neuron::Image> images;
    Neuron::Image palette;
  };

  // The layout of Interface.dds. Tools/BakeSprites.py repeats it: change one, change the other.
  inline constexpr Neuron::GlyphRows LARGE_GLYPHS{.ascii = {0, 0, 6, 8}, .accented = {0, 32, 6, 12}, .risePixels = 3};
  inline constexpr Neuron::GlyphRows SMALL_GLYPHS{.ascii = {0, 8, 6, 8}, .accented = {0, 44, 6, 12}, .risePixels = 3};
  inline constexpr Neuron::SpriteRect WHITE{1, 1, 1, 1};
  inline constexpr std::int32_t ARROW_COUNT = 8;
  inline constexpr Neuron::SpriteRect ARROW_FIRST{0, 16, 12, 12}; // Clockwise from the right of the screen.
  inline constexpr Neuron::SpriteRect GRID_CELL{96, 16, 64, 16};
  inline constexpr Neuron::SpriteRect ABILITY_FIRST{160, 16, 16, 16}; // In the order of Ability, without None.

  // The layout of MvpUi.dds, in cells. Art/MvpAtlases.json repeats it with the name of every icon.
  inline constexpr std::int32_t ICON_PIXELS = 16;
  [[nodiscard]] constexpr Neuron::SpriteRect IconAt(std::int32_t _column, std::int32_t _row) noexcept
  {
    return {_column * ICON_PIXELS, _row * ICON_PIXELS, ICON_PIXELS, ICON_PIXELS};
  }
  inline constexpr Neuron::SpriteRect QUEST_ICON = IconAt(5, 1);
  inline constexpr Neuron::SpriteRect FITTED_ICON = IconAt(0, 5);
  inline constexpr Neuron::SpriteRect SEEN_ICON = IconAt(0, 7);
  inline constexpr Neuron::SpriteRect UNSEEN_ICON = IconAt(1, 7);
  /// In the order of FindKind.
  inline constexpr std::array<Neuron::SpriteRect, FIND_COUNT> FIND_ICONS{IconAt(2, 0), IconAt(0, 8), IconAt(0, 0), IconAt(3, 0),
                                                                         IconAt(1, 0), IconAt(1, 8), IconAt(2, 3)};

  /// Throws std::runtime_error when a file is missing or its picture count does not match the game.
  [[nodiscard]] GameTextures LoadGameTextures(const std::filesystem::path& _directory);

} // namespace Game
