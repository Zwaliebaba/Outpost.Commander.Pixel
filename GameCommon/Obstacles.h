#pragma once

#include "FlightModel.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <span>

namespace Game
{

  /// The rock nearest to the start that stands between two points, or null when the line is clear.
  [[nodiscard]] const Rock* XM_CALLCONV FindRockBetween(DirectX::FXMVECTOR _from, DirectX::FXMVECTOR _to,
                                                        std::span<const Rock> _rocks) noexcept;

  /// Moves a ship out of any rock it is in and lets it bounce. Returns true when it touched one. Where it does not fit between two of them,
  /// it stays where it was before.
  bool PushOutOfRocks(ShipState& _ship, const DirectX::XMFLOAT2& _before, float _radiusUnits, std::span<const Rock> _rocks) noexcept;

  /// Something else that flies, or that only one commander sees, and that a ship cannot fly through.
  struct Body
  {
    DirectX::XMFLOAT2 position{};
    float radiusUnits = 0.0F;
    bool isPushedAside = false; // It makes room for a ship under power.
  };

  /// Stops a ship at each of these. It never moves the others, so nobody can push somebody into a rock or a fight. Whoever is inside one
  /// already, because both left the hangar at once, drifts out of it slowly. With its own place as the one before, a ship is not stopped and
  /// only drifts apart.
  void KeepOff(ShipState& _ship, const DirectX::XMFLOAT2& _before, float _radiusUnits, std::span<const Body> _bodies,
               std::span<const Rock> _rocks) noexcept;

  /// Puts a ship there, unless it would end up in a rock.
  void XM_CALLCONV ShoveTo(ShipState& _ship, DirectX::FXMVECTOR _place, float _radiusUnits, std::span<const Rock> _rocks) noexcept;

  /// How far a round thing gets along a direction of length one before it touches a rock.
  [[nodiscard]] float XM_CALLCONV ReachUntilRock(DirectX::FXMVECTOR _from, DirectX::FXMVECTOR _direction, float _radiusUnits,
                                                 float _reachUnits, std::span<const Rock> _rocks) noexcept;

  /// The direction to a place, bent away from the rocks that are close to a round thing of this size. Not of length one.
  [[nodiscard]] DirectX::XMVECTOR XM_CALLCONV DirectionAround(DirectX::FXMVECTOR _here, DirectX::FXMVECTOR _goal, float _radiusUnits,
                                                              std::span<const Rock> _rocks) noexcept;

  /// The keys that fly a ship to a place, around the rocks on the way.
  [[nodiscard]] FlightInput XM_CALLCONV SteerTowards(const ShipState& _ship, DirectX::FXMVECTOR _goal,
                                                     std::span<const Rock> _rocks) noexcept;

  /// The turn from the nose to a direction, negative to the left.
  [[nodiscard]] float XM_CALLCONV TurnTowards(float _headingRadians, DirectX::FXMVECTOR _direction) noexcept;

} // namespace Game
