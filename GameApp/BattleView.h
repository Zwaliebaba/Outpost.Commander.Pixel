#pragma once

#include "BattleMessages.h"
#include "RockField.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <array>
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
  void Follow(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel, float _frameSeconds);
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
  /// Where attacks are about to be.
  void AddMarks(const BattleSnapshot& _state);
  void AddQuad(const std::array<DirectX::XMINT2, 4>& _corners, Neuron::Tint _fill, Neuron::Tint _edge);
  void AddShots(const BattleSnapshot& _state);
  void AddContact(const BattleSnapshot& _state, std::size_t _index);
  void AddShipBars(const BattleSnapshot& _state);
  /// The crosshair, and around it everything about the guns. The eyes are there already.
  void AddPointer(const BattleSnapshot& _state, const DirectX::XMINT2& _pixel);
  void AddRing(const DirectX::XMINT2& _center, float _radiusPixels, float _fraction, Neuron::Tint _tint);
  void AddCrew();
  void AddQuest(const BattleSnapshot& _state);
  void AddMessage(const BattleSnapshot& _state);

  std::vector<Neuron::Sprite> m_sprites;
  std::vector<Rock> m_rocks;
  DirectX::XMINT2 m_camera{}; // The world pixel in the middle of the screen.
  DirectX::XMFLOAT2 m_lead{}; // How far the camera looks from the ship towards the mouse, in pixels.
  DirectX::XMINT2 m_shake{};  // Moves the world for a moment after a hit, but not the aim.
  std::string_view m_callout; // What the crew says.
  float m_calloutSeconds = 0.0F;
};

} // namespace Game
