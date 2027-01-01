#include "pch.h"

#include "GameTextures.h"

#include "DdsFile.h"
#include "RockField.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string_view>

namespace Game
{

  namespace
  {

    constexpr auto FACINGS = static_cast<std::uint32_t>(FACING_COUNT);
    constexpr std::array<TextureDescription, TEXTURE_COUNT> FILES{{
      {"Interface", 1, false},
      {"Planet", 1, false},
      {"Wren", static_cast<std::uint32_t>(FLAME_COUNT) * FACINGS, true},
      {"WrenFits", static_cast<std::uint32_t>(FIND_COUNT) * FACINGS, true},
      {"Ram", 2 * FACINGS, true},
      {"Lurker", 2 * FACINGS, true},
      {"Rock", ROCK_SHAPE_COUNT* ROCK_ROTATION_FRAME_COUNT, true},
      {"Outpost", OUTPOST_FRAME_COUNT, true},
      {"Wreck", 1, true},
      {"Finds", static_cast<std::uint32_t>(FIND_COUNT), true},
      {"Freighter", 2 * FACINGS, true},
      {"Scout", 2 * FACINGS, true},
      {"EscapePod", 2 * FACINGS, true},
      {"ScoutWreck", FACINGS, true},
      {"Beacon", 3, true},
      {"CargoCrate", 2, true},
      {"AccessCard", 1, true},
      {"WrenWreck", FACINGS, true},
      {"RamWreck", FACINGS, true},
      {"LurkerWreck", FACINGS, true},
      {"MvpUi", 1, false},
      {"CrewPortraits", 1, false},
      {"MvpEffects", 1, false},
      {"Rooms", 6, false},
    }};

  } // namespace

  const TextureDescription& DescribeTexture(TextureId _texture) noexcept
  {
    return FILES[static_cast<std::size_t>(_texture)];
  }

  GameTextures LoadGameTextures(const std::filesystem::path& _directory)
  {
    GameTextures textures;
    for (const TextureDescription& file : FILES)
    {
      textures.images.push_back(Neuron::ReadDdsFile(_directory / std::format("{}.dds", file.name)));
      if (textures.images.back().sliceCount != file.sliceCount)
      {
        throw std::runtime_error(
          std::format("{}.dds has {} pictures and the game needs {}.", file.name, textures.images.back().sliceCount, file.sliceCount));
      }
    }
    textures.palette = Neuron::ReadDdsFile(_directory / "Palette.dds");
    return textures;
  }

  Alphabet MeasureAlphabet(const Neuron::Image& _interface, const Neuron::SpriteRect& _first, std::int32_t _spacePixels)
  {
    Alphabet alphabet{.first = _first, .spacePixels = _spacePixels};
    constexpr std::size_t TEXEL_BYTES = 4;
    constexpr std::size_t ALPHA_BYTE = 3;
    const auto isDrawn = [&](std::int32_t _x, std::int32_t _y)
    {
      const std::size_t texel = static_cast<std::size_t>(_y) * _interface.widthPixels + static_cast<std::size_t>(_x);
      return _interface.bytes.at(texel * TEXEL_BYTES + ALPHA_BYTE) != std::byte{0};
    };
    // The first cell is the space. It is solid white, for bars, and has no width of its own.
    for (std::size_t i = 1; i < GLYPH_COUNT; ++i)
    {
      const std::int32_t left = _first.x + static_cast<std::int32_t>(i) * _first.width;
      for (std::int32_t y = 0; y < _first.height; ++y)
      {
        for (std::int32_t x = 0; x < _first.width; ++x)
        {
          if (isDrawn(left + x, _first.y + y))
          {
            alphabet.widthPixels[i] = std::max(alphabet.widthPixels[i], x + 1);
          }
        }
      }
    }
    return alphabet;
  }

  std::int32_t TextWidth(const Alphabet& _alphabet, std::string_view _text) noexcept
  {
    std::int32_t width = 0;
    for (const char character : _text)
    {
      const auto glyph = static_cast<std::size_t>(static_cast<unsigned char>(character)) - ' ';
      const bool isGlyph = character > ' ' && glyph < GLYPH_COUNT;
      width += isGlyph ? _alphabet.widthPixels[glyph] + 1 : _alphabet.spacePixels;
    }
    return std::max(width - 1, 0); // No empty column behind the last one.
  }

} // namespace Game
