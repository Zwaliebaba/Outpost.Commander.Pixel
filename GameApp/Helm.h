#pragma once

#include "BattleMessages.h"

#include <DirectXMath.h>

namespace Game
{

/// What the commander does with the mouse and with Q in one frame.
struct HelmInput
{
  bool switchesGuns = false;
  bool holdsRight = false;
  DirectX::XMFLOAT2 mousePlace{}; // In the world.
};

/// Decides what the mouse is for. With live guns it points the nose and fires. With safe guns it is free to select things, and the nose
/// stays as it is until the right button is held.
class Helm
{
public:
  /// Call once per frame, with the picture that is on the screen.
  void Step(const BattleSnapshot& _state, const HelmInput& _input) noexcept;

  [[nodiscard]] bool AreGunsLive() const noexcept
  {
    return m_areGunsLive;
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
  bool m_hasScenario = false;
  Scenario m_scenario = Scenario::Salvage;
  bool m_areGunsLive = false;
  bool m_isSteering = false;
  bool m_wasFlying = false;
  float m_headingRadians = 0.0F; // What the nose keeps to while nobody steers.
  DirectX::XMFLOAT2 m_aimPosition{};
};

} // namespace Game
