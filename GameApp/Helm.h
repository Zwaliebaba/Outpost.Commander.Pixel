#pragma once

#include "BattleMessages.h"

#include <DirectXMath.h>

#include <cstdint>

namespace Game
{

/// What the commander does with the mouse and with Q in one frame.
struct HelmInput
{
  bool switchesGuns = false;
  bool holdsRight = false;
  bool wantsHeavyShot = false; // Only with gunners.
  std::uint8_t targetIndex = NO_TARGET;
  DirectX::XMFLOAT2 mousePlace{}; // In the world.
};

/// Decides what the mouse is for. With gunners it is always free to select things: the guns fire by themselves while they are live, and
/// the nose stays as it is until the right button is held. In the fight with the mouse that is only so with safe guns, and with live ones
/// the mouse points the nose and fires.
class Helm
{
public:
  /// Call once per frame, with the picture that is on the screen.
  void Step(const BattleSnapshot& _state, const HelmInput& _input) noexcept;

  [[nodiscard]] bool AreGunsLive() const noexcept
  {
    return m_areGunsLive;
  }
  /// A click selects.
  [[nodiscard]] bool IsMouseFree() const noexcept
  {
    return m_hasGunners || !m_areGunsLive;
  }
  /// The gunners charge the heavy shot, and hold it until the target is in front of the guns.
  [[nodiscard]] bool IsCharging() const noexcept
  {
    return m_isCharging;
  }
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
  void StepGunners(const BattleSnapshot& _state, const HelmInput& _input) noexcept;

  bool m_hasScenario = false;
  Scenario m_scenario = Scenario::Salvage;
  bool m_areGunsLive = false;
  bool m_isSteering = false;
  bool m_hasGunners = false;
  bool m_isCharging = false;
  bool m_wasFlying = false;
  float m_headingRadians = 0.0F; // What the nose keeps to while nobody steers.
  DirectX::XMFLOAT2 m_aimPosition{};
};

} // namespace Game
