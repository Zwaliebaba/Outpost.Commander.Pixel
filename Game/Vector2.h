#pragma once

#include <cmath>

namespace Game
{

/// A place or direction on the one level everything flies at. One unit along X or Y is one pixel across the screen.
struct Vector2
{
  float x = 0.0F;
  float y = 0.0F;

  friend constexpr Vector2 operator+(Vector2 _a, Vector2 _b) noexcept
  {
    return {_a.x + _b.x, _a.y + _b.y};
  }
  friend constexpr Vector2 operator-(Vector2 _a, Vector2 _b) noexcept
  {
    return {_a.x - _b.x, _a.y - _b.y};
  }
  friend constexpr Vector2 operator*(Vector2 _a, float _factor) noexcept
  {
    return {_a.x * _factor, _a.y * _factor};
  }
};

[[nodiscard]] constexpr float Dot(Vector2 _a, Vector2 _b) noexcept
{
  return _a.x * _b.x + _a.y * _b.y;
}

[[nodiscard]] inline float Length(Vector2 _a) noexcept
{
  return std::hypot(_a.x, _a.y);
}

/// The unit vector an angle points along. Angles grow from X towards Y, which is clockwise on the screen.
[[nodiscard]] inline Vector2 DirectionOf(float _angleRadians) noexcept
{
  return {std::cos(_angleRadians), std::sin(_angleRadians)};
}

/// The 2:1 isometric view: X runs to the lower right of the screen, Y to the lower left.
[[nodiscard]] constexpr Vector2 WorldToScreen(Vector2 _world) noexcept
{
  return {_world.x - _world.y, (_world.x + _world.y) * 0.5F};
}

[[nodiscard]] constexpr Vector2 ScreenToWorld(Vector2 _screen) noexcept
{
  return {_screen.y + _screen.x * 0.5F, _screen.y - _screen.x * 0.5F};
}

} // namespace Game
