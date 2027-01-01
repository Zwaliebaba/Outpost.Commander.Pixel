#include "pch.h"

#include "GameCanvas.h"
#include "GameTextures.h"

namespace Game
{

  using Neuron::Canvas;

  namespace
  {

    Canvas::Desc DescOf(const GameTextures& _textures)
    {
      const Neuron::Image& letters = _textures.images[static_cast<std::size_t>(TextureId::Interface)];
      Canvas::Desc desc{.textures = {},
                        .white = WHITE,
                        .largeLetters = MeasureAlphabet(letters, LARGE_GLYPH_FIRST, 3),
                        .smallLetters = MeasureAlphabet(letters, SMALL_GLYPH_FIRST, 2),
                        .shadow = TEXT_SHADOW_COLOR};
      for (std::size_t i = 0; i < TEXTURE_COUNT; ++i)
      {
        const Neuron::Image& image = _textures.images[i];
        desc.textures.push_back(
          {.sizePixels = {static_cast<std::int32_t>(image.widthPixels), static_cast<std::int32_t>(image.heightPixels)},
           .isSurface = DescribeTexture(static_cast<TextureId>(i)).isSurface});
      }
      return desc;
    }

  } // namespace

  GameCanvas::GameCanvas(const GameTextures& _textures)
    : Canvas(DescOf(_textures))
  {
  }

} // namespace Game
