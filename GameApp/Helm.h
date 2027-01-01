#pragma once

#include "BattleMessages.h"

#include <DirectXMath.h>

#include <cstdint>

namespace Game
{

  /// What the commander does with the mouse and the keys in one frame.
  struct HelmInput
  {
    bool switchesAttack = false; // On, or off when the cannon can reach its target.
    bool usesWeapon = false;     // An ability that harms the target. It starts the attack as well.
    bool holdsRight = false;
    FlightInput keys{}; // W, S, A and D, as slides.
    std::uint8_t targetIndex = NO_TARGET;
    DirectX::XMFLOAT2 mousePlace{}; // In the sector of the ship, and not on the screen.
  };

  /// Flies the ship with the keys, and remembers whether the attack is on. The mouse is free to select things: the nose stays as it is until
  /// A, D or the right button turns it.
  class Helm
  {
  public:
    /// Call once per frame, with the picture that is on the screen.
    void Step(const BattleSnapshot& _state, const HelmInput& _input) noexcept;

    /// The cannon fires by itself for as long as this is true and the target is in front of it.
    [[nodiscard]] bool IsAttacking() const noexcept
    {
      return m_isAttacking;
    }
    /// What the keys do. A and D turn the ship, S goes on into flying backwards, and nothing slides. Only a burst goes to the
    /// side of the key that is held.
    [[nodiscard]] FlightInput InputFrom(const FlightInput& _keys, bool _isBursting) const noexcept;
    /// The nose follows the mouse.
    [[nodiscard]] bool IsSteering() const noexcept
    {
      return m_isSteering;
    }
    /// The place that the nose has to point at.
    [[nodiscard]] const DirectX::XMFLOAT2& AimPosition() const noexcept
    {
      return m_aimPosition;
    }

  private:
    bool m_isAttacking = false;
    bool m_isSteering = false;
    bool m_wasFlying = false;
    bool m_wasPod = false;
    float m_headingRadians = 0.0F; // What the nose keeps to while nobody steers.
    DirectX::XMFLOAT2 m_aimPosition{};
  };

} // namespace Game
