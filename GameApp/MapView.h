#pragma once

#include "BattleMessages.h"
#include "ExploredRegion.h"
#include "GameCanvas.h"
#include "RockField.h"
#include "Sprite.h"
#include "Starfield.h"

#include <DirectXMath.h>

#include <span>
#include <string_view>
#include <vector>

namespace Game
{

  /// What was pressed in one frame in flight.
  struct MapInput
  {
    bool toggles = false;
    bool closes = false;
  };

  /// The universe map, over the whole screen (Design/25-Universe-Map.md). It shows what the commander flew past and found, and nothing else.
  /// The ship flies on below it, so it closes by itself when a Raider attacks.
  class MapView : private GameCanvas
  {
  public:
    explicit MapView(const GameTextures& _textures);

    /// Call once per frame, also while it is closed.
    void Step(const BattleSnapshot& _state, const MapInput& _input) noexcept;
    [[nodiscard]] bool IsOpen() const noexcept
    {
      return m_isOpen;
    }
    [[nodiscard]] std::span<const Neuron::Sprite> Build(const BattleSnapshot& _state, const ExploredRegion& _explored,
                                                        const DirectX::XMINT2& _mousePixel);
    /// The pixel for a place in the region. What is further away than the map reaches is at its edge.
    [[nodiscard]] static DirectX::XMINT2 PixelOf(const DirectX::XMFLOAT2& _place) noexcept;

  private:
    void AddRegion(const ExploredRegion& _explored);
    void AddRocks(const ExploredRegion& _explored);
    void AddPlaces(const BattleSnapshot& _state);
    void AddPlace(const DirectX::XMFLOAT2& _place, Mark _mark, std::string_view _name, Neuron::Tint _tint);
    void AddEarth();
    void AddShip(const BattleSnapshot& _state);

    std::vector<Rock> m_rocks;
    Starfield m_stars;
    bool m_isOpen = false;
    bool m_wasAttacked = false;
    float m_sinceHurtSeconds = 0.0F; // In the frame before. It falls when something hits the ship.
  };

} // namespace Game
