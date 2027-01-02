#include "pch.h"

#include "Starfield.h"

#include "GameCanvas.h"
#include "RandomSequence.h"

#include <array>
#include <cmath>

namespace Game
{

  using DirectX::XM_2PI;
  using DirectX::XMINT2;
  using Neuron::RandomSequence;
  using Neuron::Tint;

  namespace
  {

    /// From 0, where space is empty, to 1. It fits together at the edges of the picture, because the stars repeat there.
    float DriftAt(const XMINT2& _pixel, float _phase) noexcept
    {
      struct Wave
      {
        float across;
        float down;
        float shift;
      };
      constexpr std::array<Wave, 4> WAVES{{{1.0F, 1.0F, 0.3F}, {2.0F, -1.0F, 1.9F}, {-1.0F, 2.0F, 4.1F}, {3.0F, 1.0F, 5.2F}}};
      const float x = static_cast<float>(_pixel.x) / static_cast<float>(SCREEN_WIDTH);
      const float y = static_cast<float>(_pixel.y) / static_cast<float>(SCREEN_HEIGHT);
      float sum = 0.0F;
      for (const Wave& wave : WAVES)
      {
        sum += std::sin(XM_2PI * (wave.across * x + wave.down * y) + wave.shift + _phase);
      }
      return 0.5F + 0.5F * sum / static_cast<float>(WAVES.size());
    }

    constexpr std::int32_t Wrap(std::int32_t _value, std::int32_t _size) noexcept
    {
      const std::int32_t rest = _value % _size;
      return rest < 0 ? rest + _size : rest;
    }

  } // namespace

  Starfield::Starfield()
  {
    struct Layer
    {
      std::uint32_t count;
      std::int32_t slowness;
      Tint tint;
      float emptiness; // The higher, the more the stars keep to the drifts.
    };
    // The further away, the more of them, and the darker and slower they are.
    constexpr std::array<Layer, 3> LAYERS{{
      {420, 24, {48, 54, 78, 255}, 3.2F},
      {110, 12, {98, 104, 128, 255}, 2.4F},
      {26, 8, {196, 192, 182, 255}, 1.0F},
    }};
    constexpr std::uint32_t CROSS_COUNT = 5;
    std::uint32_t seed = 77;
    for (const Layer& layer : LAYERS)
    {
      RandomSequence random(seed);
      const float phase = static_cast<float>(seed++) * 0.7F;
      for (std::uint32_t i = 0; i < layer.count;)
      {
        const XMINT2 pixel{static_cast<std::int32_t>(random.Below(SCREEN_WIDTH)), static_cast<std::int32_t>(random.Below(SCREEN_HEIGHT))};
        if (random.Between(0.0F, 1.0F) < std::pow(DriftAt(pixel, phase), layer.emptiness))
        {
          const bool isNearest = layer.slowness == LAYERS.back().slowness;
          m_stars.push_back({.pixel = pixel, .slowness = layer.slowness, .tint = layer.tint, .isCross = isNearest && i < CROSS_COUNT});
          ++i;
        }
      }
    }
  }

  void Starfield::AddTo(GameCanvas& _canvas, const XMINT2& _camera, bool _hasOneSpeed, float _hiddenFraction) const
  {
    constexpr Tint RAY{74, 80, 104, 255};
    for (std::size_t i = 0; i < m_stars.size(); ++i)
    {
      // Each goes out at its own moment, and they are not next to each other.
      constexpr std::size_t APART = 37;
      constexpr std::size_t MOMENTS = 101;
      if (static_cast<float>(i * APART % MOMENTS) < _hiddenFraction * static_cast<float>(MOMENTS))
      {
        continue;
      }
      const Star& star = m_stars[i];
      const std::int32_t slowness = _hasOneSpeed ? static_cast<std::int32_t>(SLOWEST) : star.slowness;
      const XMINT2 pixel{Wrap(star.pixel.x - _camera.x / slowness, SCREEN_WIDTH), Wrap(star.pixel.y - _camera.y / slowness, SCREEN_HEIGHT)};
      const bool hasRoom = pixel.x > 0 && pixel.y > 0 && pixel.x < SCREEN_WIDTH - 1 && pixel.y < SCREEN_HEIGHT - 1;
      if (star.isCross && hasRoom)
      {
        _canvas.AddBar({pixel.x - 1, pixel.y}, 3, 1, RAY);
        _canvas.AddBar({pixel.x, pixel.y - 1}, 1, 3, RAY);
      }
      _canvas.AddBar(pixel, 1, 1, star.tint);
    }
  }

} // namespace Game
