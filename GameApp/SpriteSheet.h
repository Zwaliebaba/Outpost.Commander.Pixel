#pragma once

#include "Sprite.h"

#include <cstdint>

namespace Game
{

// The layout of Art/Sprites.png. Tools/BakeSprites.py repeats it: change one, change the other.
inline constexpr std::int32_t WREN_FACING_COUNT = 16;
inline constexpr Neuron::SpriteRect WREN_FIRST{0, 0, 96, 80};   // Facings run to the right; below are a small and a full flame.
inline constexpr Neuron::SpriteRect ROCK_FIRST{0, 240, 96, 96}; // One cell per rock shape, to the right.
inline constexpr Neuron::SpriteRect GRID_CELL{960, 240, 64, 16};
inline constexpr Neuron::SpriteRect BEACON{1024, 240, 32, 40};
inline constexpr std::int32_t ARROW_COUNT = 8;
inline constexpr Neuron::SpriteRect ARROW_FIRST{960, 288, 12, 12}; // Clockwise from the right of the screen.
inline constexpr Neuron::SpriteRect GLYPH_FIRST{0, 336, 6, 8};     // ASCII 32 to 95.
inline constexpr Neuron::SpriteRect WHITE{1, 337, 1, 1};
inline constexpr Neuron::SpriteRect PLANET{0, 352, 440, 440};

} // namespace Game
