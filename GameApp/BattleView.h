#pragma once

#include "BattleMessages.h"
#include "RockField.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

/// Turns what the server last told into the list of sprites of one frame.
class BattleView
{
public:
  BattleView();

  /// Moves the camera. Call once per frame, before Build.
  void Follow(const ShipState& _ship, float _frameSeconds) noexcept;
  [[nodiscard]] std::span<const Neuron::Sprite> Build(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
  /// The place in the world below a pixel of the scene. Call after Follow.
  [[nodiscard]] DirectX::XMFLOAT2 WorldBelow(const DirectX::XMINT2& _scenePixel) const noexcept;

private:
  [[nodiscard]] DirectX::XMINT2 OnScreen(const DirectX::XMFLOAT2& _world) const noexcept;
  void Add(const Neuron::SpriteRect& _source, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint = {});
  void AddCentered(const Neuron::SpriteRect& _source, const DirectX::XMINT2& _center, Neuron::Tint _tint = {});
  void AddBar(const DirectX::XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Neuron::Tint _tint);
  void AddText(std::string_view _text, const DirectX::XMINT2& _topLeft, Neuron::Tint _tint);
  void AddTextCentered(std::string_view _text, std::int32_t _y, Neuron::Tint _tint);
  void AddBackground();
  void AddGrid(const DirectX::XMFLOAT2& _around);
  void AddObjects(const BattleSnapshot& _state);
  void AddShots(const BattleSnapshot& _state);
  void AddContact(const BattleSnapshot& _state, std::size_t _index);
  /// Four corners around the locked Raider.
  void AddLock(const DirectX::XMINT2& _center, std::int32_t _halfSize, Neuron::Tint _tint);
  void AddShipPanel(const BattleSnapshot& _state);
  void AddGuns(const BattleSnapshot& _state);
  void AddPointer(const DirectX::XMINT2& _pixel);
  void AddQuest(const BattleSnapshot& _state);
  void AddMessage(const BattleSnapshot& _state);

  std::vector<Neuron::Sprite> m_sprites;
  std::vector<Rock> m_rocks;
  DirectX::XMINT2 m_camera{}; // The world pixel in the middle of the screen.
  DirectX::XMFLOAT2 m_lead{}; // How far the camera looks ahead of the ship, in pixels.
};

} // namespace Game
