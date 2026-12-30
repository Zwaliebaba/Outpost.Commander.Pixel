#pragma once

#include "FlightCourse.h"
#include "Sprite.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

/// Turns the course into the list of sprites of one frame.
class FlightView
{
public:
  /// Moves the camera. Call once per frame, before Build.
  void Follow(const ShipState& _ship, float _frameSeconds) noexcept;
  [[nodiscard]] std::span<const Engine::Sprite> Build(const FlightCourse& _course);

private:
  struct Pixel
  {
    std::int32_t x = 0;
    std::int32_t y = 0;
  };

  [[nodiscard]] Pixel OnScreen(Vector2 _world) const noexcept;
  void Add(const Engine::SpriteRect& _source, Pixel _topLeft, Engine::Tint _tint = {});
  void AddCentered(const Engine::SpriteRect& _source, Pixel _center, Engine::Tint _tint = {});
  void AddBar(Pixel _topLeft, std::int32_t _width, std::int32_t _height, Engine::Tint _tint);
  void AddText(std::string_view _text, Pixel _topLeft, Engine::Tint _tint);
  void AddTextCentered(std::string_view _text, std::int32_t _y, Engine::Tint _tint);
  void AddBackground();
  void AddGrid(Vector2 _around);
  void AddObjects(const FlightCourse& _course);
  void AddTarget(const FlightCourse& _course);
  void AddReadout(const FlightCourse& _course);

  std::vector<Engine::Sprite> m_sprites;
  Pixel m_camera; // The world pixel in the middle of the screen.
  Vector2 m_lead; // How far the camera looks ahead of the ship, in pixels.
};

} // namespace Game
