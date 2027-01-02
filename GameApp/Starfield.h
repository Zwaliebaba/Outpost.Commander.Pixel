#pragma once

#include "Sprite.h"

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

namespace Game
{

  class GameCanvas;

  /// The stars behind everything. They stand in drifts with empty space between them, in three layers that pass at their own speed.
  class Starfield
  {
  public:
    /// The camera may jump by this many pictures without a star that moves: it repeats.
    static constexpr std::int64_t SLOWEST = 24;

    Starfield();

    /// With one speed all stars pass as slowly as the furthest ones. Dust hides a part of them, from 0 to 1.
    void AddTo(GameCanvas& _canvas, const DirectX::XMINT2& _camera, bool _hasOneSpeed, float _hiddenFraction) const;

  private:
    struct Star
    {
      DirectX::XMINT2 pixel;
      std::int32_t slowness; // The camera moves this many pixels for one pixel of the star. A divisor of SLOWEST.
      Neuron::Tint tint;
      bool isCross; // One of the few bright ones.
    };
    std::vector<Star> m_stars;
  };

} // namespace Game
