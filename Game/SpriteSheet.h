#pragma once

#include "Sprite.h"

#include <array>
#include <cstdint>

namespace Game
{

// The layout of Art/Sprites.png. Tools/BakeSprites.py repeats it: change one, change the other.
inline constexpr std::int32_t WREN_FACING_COUNT = 16;
inline constexpr Engine::SpriteRect WREN_FIRST{0, 0, 96, 80}; // Facings run to the right; below are a small and a full flame.
inline constexpr std::uint32_t ROCK_VARIANTS_PER_SIZE = 3;
inline constexpr std::uint32_t ROCK_SPRITE_COUNT = 9;
inline constexpr std::array<float, 3> ROCK_RADIUS_UNITS{26.0F, 17.0F, 9.0F};
inline constexpr Engine::SpriteRect ROCK_FIRST{0, 240, 96, 96};
inline constexpr Engine::SpriteRect GRID_CELL{960, 240, 64, 16};
inline constexpr Engine::SpriteRect BEACON{1024, 240, 32, 40};
inline constexpr std::int32_t ARROW_COUNT = 8;
inline constexpr Engine::SpriteRect ARROW_FIRST{960, 288, 12, 12}; // Clockwise from the right of the screen.
inline constexpr Engine::SpriteRect GLYPH_FIRST{0, 336, 6, 8};     // ASCII 32 to 95.
inline constexpr Engine::SpriteRect WHITE{1, 337, 1, 1};
inline constexpr Engine::SpriteRect PLANET{0, 352, 440, 440};

} // namespace Game
