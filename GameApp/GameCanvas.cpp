#include "pch.h"

#include "GameCanvas.h"
#include "GameTextures.h"

namespace Game
{

  using Neuron::Canvas;
  using Neuron::Tint;

  namespace
  {

    Canvas::Desc DescOf(const GameTextures& _textures)
    {
      const Neuron::Image& letters = _textures.images[static_cast<std::size_t>(TextureId::Interface)];
      Canvas::Desc desc{.textures = {},
                        .white = WHITE,
                        .largeLetters = MeasureAlphabet(letters, LARGE_GLYPHS, 3),
                        .smallLetters = MeasureAlphabet(letters, SMALL_GLYPHS, 2),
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

    // What a mark is about shows in its shape as well as in its color. Seven rows of seven pixels, the first one on the left.
    using MarkShape = std::array<std::uint8_t, 7>;
    constexpr MarkShape HOME_SHAPE{0b0001000, 0b0011100, 0b0111110, 0b1111111, 0b0111110, 0b0110110, 0b0110110};
    constexpr MarkShape TASK_SHAPE{0b0001000, 0b0011100, 0b0111110, 0b1111111, 0b0111110, 0b0011100, 0b0001000};
    constexpr MarkShape PLACE_SHAPE{0b0001000, 0b0010100, 0b0100010, 0b1000001, 0b0100010, 0b0010100, 0b0001000};
    constexpr MarkShape RAIDER_SHAPE{0b1111111, 0b1111111, 0b0111110, 0b0111110, 0b0011100, 0b0011100, 0b0001000};
    constexpr MarkShape LOST_RAIDER_SHAPE{0b1111111, 0b1000001, 0b0100010, 0b0100010, 0b0010100, 0b0010100, 0b0001000};
    constexpr MarkShape FRIEND_SHAPE{0b0011100, 0b0111110, 0b1111111, 0b1111111, 0b1111111, 0b0111110, 0b0011100};

    const MarkShape& ShapeOf(Mark _mark) noexcept
    {
      switch (_mark)
      {
      case Mark::Home:
        return HOME_SHAPE;
      case Mark::Task:
        return TASK_SHAPE;
      case Mark::Raider:
        return RAIDER_SHAPE;
      case Mark::LostRaider:
        return LOST_RAIDER_SHAPE;
      case Mark::Friend:
        return FRIEND_SHAPE;
      default:
        return PLACE_SHAPE;
      }
    }

  } // namespace

  GameCanvas::GameCanvas(const GameTextures& _textures)
    : Canvas(DescOf(_textures))
  {
  }

  void GameCanvas::AddMark(const DirectX::XMINT2& _topLeft, Mark _mark, Tint _tint)
  {
    const MarkShape& shape = ShapeOf(_mark);
    constexpr std::int32_t WIDTH = 7;
    for (std::size_t row = 0; row < shape.size(); ++row)
    {
      const std::int32_t y = _topLeft.y + static_cast<std::int32_t>(row);
      for (std::int32_t x = 0; x < WIDTH; ++x)
      {
        std::int32_t length = 0; // Of the pixels that hang together.
        while (x + length < WIDTH && ((shape[row] >> (WIDTH - 1 - x - length)) & 1) != 0)
        {
          ++length;
        }
        if (length > 0)
        {
          AddBar({_topLeft.x + x, y}, length, 1, _tint);
          x += length;
        }
      }
    }
  }

} // namespace Game
