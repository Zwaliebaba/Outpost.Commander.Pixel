#pragma once

#include "Image.h"
#include "Sprite.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace Game
{

inline constexpr std::int32_t FACING_COUNT = 16; // Of every ship.
inline constexpr std::int32_t FLAME_COUNT = 3;   // Of the Wren: engines off, a small flame and a full one.
inline constexpr std::int32_t FIT_COUNT = 4;     // Of the Wren: as built, with the scanner, with the radiator, and with both.

/// Each is one DDS file of the same name in Assets/Textures. Tools/RenderSprites.py makes the objects, Tools/BakeSprites.py the rest.
enum class TextureId : std::uint8_t
{
  Interface,
  Planet,
  Wren,
  Ram,
  Lurker,
  Rock,
  Outpost,
  Wreck,
  Finds
};
inline constexpr std::size_t TEXTURE_COUNT = 9;

/// Everything the renderer needs, with the textures in the order of TextureId.
struct GameTextures
{
  std::vector<Neuron::Image> images;
  Neuron::Image palette;
};

/// Throws std::runtime_error when a file is missing or has fewer pictures than the game shows.
[[nodiscard]] GameTextures LoadGameTextures(const std::filesystem::path& _directory);

// The layout of Interface.dds. Tools/BakeSprites.py repeats it: change one, change the other.
inline constexpr Neuron::SpriteRect GLYPH_FIRST{0, 0, 6, 8}; // ASCII 32 to 95.
inline constexpr Neuron::SpriteRect WHITE{1, 1, 1, 1};
inline constexpr std::int32_t ARROW_COUNT = 8;
inline constexpr Neuron::SpriteRect ARROW_FIRST{0, 8, 12, 12}; // Clockwise from the right of the screen.
inline constexpr Neuron::SpriteRect GRID_CELL{96, 8, 64, 16};

} // namespace Game
