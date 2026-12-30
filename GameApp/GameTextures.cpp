#include "pch.h"

#include "GameTextures.h"

#include "DdsFile.h"
#include "RockField.h"

#include <array>
#include <format>
#include <stdexcept>
#include <string_view>

namespace Game
{

GameTextures LoadGameTextures(const std::filesystem::path& _directory)
{
  struct File
  {
    std::string_view name;
    std::uint32_t sliceCount;
  };
  constexpr auto FACINGS = static_cast<std::uint32_t>(FACING_COUNT);
  constexpr std::array<File, TEXTURE_COUNT> FILES{{
    {"Interface", 1},
    {"Planet", 1},
    {"Wren", 3 * FACINGS}, // Engines off, a small flame and a full one.
    {"Ram", 2 * FACINGS},
    {"Lurker", 2 * FACINGS},
    {"Rock", ROCK_SHAPE_COUNT},
  }};

  GameTextures textures;
  for (const File& file : FILES)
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
