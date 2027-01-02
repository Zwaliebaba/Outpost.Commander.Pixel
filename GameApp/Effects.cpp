#include "pch.h"

#include "Effects.h"

#include "GameCanvas.h"
#include "RandomSequence.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace Game
{

  using DirectX::XM_2PI;
  using DirectX::XMINT2;
  using Neuron::RandomSequence;
  using Neuron::Tint;

  namespace
  {

    // From the middle of a fire to what is left of it.
    constexpr Tint WHITE_HOT{255, 250, 236, 255};
    constexpr Tint PALE_FIRE{255, 222, 150, 255};
    constexpr Tint FIRE{242, 162, 60, 255};
    constexpr Tint EMBER{176, 84, 46, 255};
    constexpr Tint ASH{92, 44, 42, 255};

    std::int32_t Pixel(float _value) noexcept
    {
      return static_cast<std::int32_t>(std::lround(_value));
    }

    /// Fast at first, and then slower.
    float Slowing(float _age) noexcept
    {
      return 1.0F - (1.0F - _age) * (1.0F - _age);
    }

    void AddDisc(GameCanvas& _canvas, const XMINT2& _center, std::int32_t _radius, Tint _tint)
    {
      for (std::int32_t row = -_radius; row <= _radius; ++row)
      {
        const std::int32_t half = Pixel(std::sqrt(static_cast<float>(_radius * _radius - row * row) + 0.5F));
        _canvas.AddBar({_center.x - half, _center.y + row}, 2 * half + 1, 1, _tint);
      }
    }

    /// A star of four points with hard edges.
    void AddStar(GameCanvas& _canvas, const XMINT2& _center, std::int32_t _arm, Tint _outer, Tint _inner)
    {
      const std::int32_t up = std::max(1, _arm * 2 / 3);
      const std::int32_t core = std::max(1, _arm / 3);
      for (std::int32_t row = -up; row <= up; ++row)
      {
        const float left = 1.0F - static_cast<float>(std::abs(row)) / static_cast<float>(up + 1);
        const std::int32_t half = Pixel(static_cast<float>(_arm) * left * left * left);
        _canvas.AddBar({_center.x - half, _center.y + row}, 2 * half + 1, 1, _outer);
      }
      _canvas.AddBar({_center.x - core, _center.y}, 2 * core + 1, 1, _inner);
      _canvas.AddBar({_center.x, _center.y - core}, 1, 2 * core + 1, _inner);
    }

  } // namespace

  void AddImpact(GameCanvas& _canvas, const XMINT2& _center, float _radiusPixels, float _age, std::optional<float> _angleRadians,
                 bool _isCalm)
  {
    constexpr float STAR_AGE = 0.22F;
    constexpr float SPARKS_PER_PIXEL = 1.1F;
    constexpr float HALF_SPREAD_RADIANS = 0.9F;
    const std::uint32_t wholeCount = static_cast<std::uint32_t>(_radiusPixels * SPARKS_PER_PIXEL) + 4;
    const std::uint32_t sparkCount = _isCalm ? wholeCount / 2 : wholeCount;
    RandomSequence random(sparkCount);
    for (std::uint32_t i = 0; i < sparkCount; ++i)
    {
      const float angle = _angleRadians.has_value() ? *_angleRadians + random.Between(-HALF_SPREAD_RADIANS, HALF_SPREAD_RADIANS)
                                                    : random.Between(0.0F, XM_2PI);
      const float reach = random.Between(0.4F, 1.0F) * _radiusPixels * (0.4F + 1.1F * Slowing(_age));
      const float lives = random.Between(0.45F, 1.0F); // Some go out sooner than others, instead of all of them fading together.
      if (_age >= lives)
      {
        continue;
      }
      const float spent = _age / lives;
      const Tint tint = spent < 0.35F ? PALE_FIRE : (spent < 0.7F ? FIRE : EMBER);
      // A spark is a short dash along its way, as far as whole pixels can say that.
      const bool isFlat = std::abs(std::cos(angle)) > 0.7F;
      const bool isLong = spent < 0.6F;
      _canvas.AddBar({_center.x + Pixel(std::cos(angle) * reach), _center.y + Pixel(std::sin(angle) * reach * 0.8F)},
                     isFlat && isLong ? 2 : 1, !isFlat && isLong ? 2 : 1, tint);
    }
    if (_age < STAR_AGE)
    {
      AddStar(_canvas, _center, 2 + Pixel(_radiusPixels * 0.45F * (1.0F - _age / STAR_AGE)), FIRE, WHITE_HOT);
    }
  }

  void AddExplosion(GameCanvas& _canvas, const XMINT2& _center, float _age, bool _isCalm)
  {
    constexpr float FIRE_AGE = 0.34F;
    constexpr std::uint32_t CLOUD_COUNT = 15;
    constexpr std::uint32_t PART_COUNT = 24;

    // Parts of the hull, over the whole time. They get darker, and the last ones are only ash.
    RandomSequence parts(PART_COUNT);
    for (std::uint32_t i = 0; i < PART_COUNT; ++i)
    {
      constexpr float FURTHEST_PIXELS = 84.0F;
      const float angle = parts.Between(0.0F, XM_2PI);
      const float reach = parts.Between(0.25F, 1.0F) * FURTHEST_PIXELS * Slowing(_age);
      const float lives = parts.Between(0.5F, 1.0F);
      if (_age >= lives)
      {
        continue;
      }
      const float spent = _age / lives;
      const bool isHull = i % 3 == 0;
      const Tint hull = spent < 0.5F ? Tint{150, 48, 52, 255} : Tint{71, 73, 87, 255};
      const Tint glow = spent < 0.25F ? PALE_FIRE : (spent < 0.5F ? FIRE : (spent < 0.75F ? EMBER : ASH));
      // They tumble, so a plate is wide now and high then.
      const bool isWide = (static_cast<std::uint32_t>(_age * 24.0F) + i) % 2 == 0;
      const std::int32_t size = isHull ? 3 : 1;
      _canvas.AddBar({_center.x + Pixel(std::cos(angle) * reach), _center.y + Pixel(std::sin(angle) * reach * 0.7F)},
                     size + (isWide ? 1 : 0), size + (isWide ? 0 : 1), isHull ? hull : glow);
    }

    // A fireball of several small ones, and each of them cools in its own time.
    if (_age < FIRE_AGE)
    {
      const float burnt = _age / FIRE_AGE;
      RandomSequence clouds(CLOUD_COUNT);
      struct Cloud
      {
        XMINT2 center;
        std::int32_t radius;
        float heat;
      };
      std::array<Cloud, CLOUD_COUNT> fire{};
      for (Cloud& cloud : fire)
      {
        const float angle = clouds.Between(0.0F, XM_2PI);
        const float reach = clouds.Between(0.0F, 1.0F) * (8.0F + 40.0F * Slowing(burnt));
        const float size = clouds.Between(7.0F, 14.0F) * (1.0F - 0.75F * burnt);
        cloud = {.center = {_center.x + Pixel(std::cos(angle) * reach), _center.y + Pixel(std::sin(angle) * reach * 0.75F)},
                 .radius = Pixel(size),
                 .heat = 1.0F - burnt - clouds.Between(0.0F, 0.35F)};
      }
      // First all rims and then all middles: together they look like one fire.
      for (const Cloud& cloud : fire)
      {
        AddDisc(_canvas, cloud.center, cloud.radius + 1, cloud.heat > 0.35F ? FIRE : (cloud.heat > 0.0F ? EMBER : ASH));
      }
      for (const Cloud& cloud : fire)
      {
        if (cloud.heat > 0.15F && cloud.radius > 2)
        {
          AddDisc(_canvas, cloud.center, cloud.radius - 2, cloud.heat > 0.5F ? WHITE_HOT : (cloud.heat > 0.3F ? PALE_FIRE : FIRE));
        }
      }
    }

    constexpr float FLASH_AGE = 0.05F;
    if (!_isCalm && _age < FLASH_AGE)
    {
      AddStar(_canvas, _center, 30 + Pixel(40.0F * _age / FLASH_AGE), PALE_FIRE, WHITE_HOT);
    }
  }

  void AddShieldArc(GameCanvas& _canvas, const XMINT2& _ship, float _angleRadians, float _age)
  {
    constexpr float ACROSS_PIXELS = 46.0F;
    constexpr float DOWN_PIXELS = 31.0F;
    constexpr float HALF_ARC_RADIANS = 0.85F;
    constexpr std::int32_t STEP_COUNT = 30;
    constexpr Tint OUTER = SHIELD_COLOR;
    constexpr Tint INNER{214, 240, 255, 255};
    // It opens from the middle, where it was hit, and breaks into single pixels.
    const float opened = std::min(1.0F, 0.35F + 2.0F * _age);
    for (std::int32_t i = -STEP_COUNT; i <= STEP_COUNT; ++i)
    {
      const float part = static_cast<float>(i) / static_cast<float>(STEP_COUNT);
      if (std::abs(part) > opened || (_age > 0.5F && i % 2 != 0) || (_age > 0.8F && i % 4 != 0))
      {
        continue;
      }
      const float angle = _angleRadians + part * HALF_ARC_RADIANS;
      const XMINT2 pixel{_ship.x + Pixel(std::cos(angle) * ACROSS_PIXELS), _ship.y + Pixel(std::sin(angle) * DOWN_PIXELS)};
      const bool isMiddle = std::abs(part) < 0.45F * (1.0F - _age);
      _canvas.AddBar(pixel, isMiddle ? 2 : 1, isMiddle ? 2 : 1, isMiddle ? INNER : OUTER);
    }
  }

  void AddMuzzleFlash(GameCanvas& _canvas, const XMINT2& _center)
  {
    AddStar(_canvas, _center, 4, FIRE, WHITE_HOT);
  }

} // namespace Game
