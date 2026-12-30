#pragma once

#include "FlightMessages.h"
#include "RockField.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

/// Turns what the server last told into the list of sprites of one frame.
class FlightView
{
public:
  FlightView();

  /// Moves the camera. Call once per frame, before Build.
  void Follow(const ShipState& _ship, float _frameSeconds) noexcept;
  [[nodiscard]] std::span<const Neuron::Sprite> Build(const FlightSnapshot& _state);

private:
  [[nodiscard]] DirectX::XMINT2 OnScreen(const DirectX::XMFLOAT2& _world) const noexcept;
  void Add(const Neuron::SpriteRect& _source, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint = {});
  void AddCentered(const Neuron::SpriteRect& _source, const DirectX::XMINT2& _center, Neuron::Tint _tint = {});
  void AddBar(const DirectX::XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Neuron::Tint _tint);
  void AddText(std::string_view _text, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint);
  void AddTextCentered(std::string_view _text, std::int32_t _y, Neuron::Tint _tint);
  void AddBackground();
  void AddGrid(const DirectX::XMFLOAT2& _around);
  void AddObjects(const FlightSnapshot& _state);
  void AddTarget(const FlightSnapshot& _state);
  void AddReadout(const FlightSnapshot& _state);

  std::vector<Neuron::Sprite> m_sprites;
  std::vector<Rock> m_rocks;
  DirectX::XMINT2 m_camera{}; // The world pixel in the middle of the screen.
  DirectX::XMFLOAT2 m_lead{}; // How far the camera looks ahead of the ship, in pixels.
};

} // namespace Game
