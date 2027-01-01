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
      {"FirstEvening", 2, false},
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

} // namespace Game
