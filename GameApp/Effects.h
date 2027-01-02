#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <optional>

namespace Game
{

  class GameCanvas;

  // What lights up for a moment. Nothing fades here: a flash goes through a few whole tones and is gone, as the rest of the picture has
  // whole tones too. An ordinary hit stays small, so that what matters stands out. Places are pixels of the screen, and ages run from 0 to 1.

  /// A hard star, and then sparks. Their number and spread say how bad it was. With a direction they fly that way, without one everywhere.
  void AddImpact(GameCanvas& _canvas, const DirectX::XMINT2& _center, float _radiusPixels, float _age, std::optional<float> _angleRadians,
                 bool _isCalm);

  /// A ship that is gone: a flash, a fireball that breaks into pieces, and parts of the hull that fly on. When calm, without the flash.
  void AddExplosion(GameCanvas& _canvas, const DirectX::XMINT2& _center, float _age, bool _isCalm);

  /// The part of the shield that takes a hit. The angle runs as on the screen: 0 is to the right, and then clockwise.
  void AddShieldArc(GameCanvas& _canvas, const DirectX::XMINT2& _ship, float _angleRadians, float _age);

  /// Where a shot has just left the gun.
  void AddMuzzleFlash(GameCanvas& _canvas, const DirectX::XMINT2& _center);

} // namespace Game
