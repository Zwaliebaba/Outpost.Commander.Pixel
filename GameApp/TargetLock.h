#pragma once

#include "BattleMessages.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>

namespace Game
{

/// What the commander does about the lock in one frame.
struct LockInput
{
  bool wantsNext = false;                                     // The next Raider in sight.
  std::optional<DirectX::XMFLOAT2> clickPlace = std::nullopt; // In the world. Beside every Raider it lets go.
  bool wantsAny = false;                                      // An ability is used, so when nothing is locked the nearest will do.
};

/// Which Raider the commander has locked. It only says what the commander wants; what an ability may hit is for the server to decide.
class TargetLock
{
public:
  /// Call once per frame, with the picture that is on the screen.
  void Step(const BattleSnapshot& _state, const LockInput& _input) noexcept;
  void Release() noexcept
  {
    m_index = NO_TARGET;
  }

  /// The number of the contact, or NO_TARGET.
  [[nodiscard]] std::uint8_t Index() const noexcept
  {
    return m_index;
  }
  /// Where the nose has to point, or nothing when that is for the mouse to say.
  [[nodiscard]] std::optional<DirectX::XMFLOAT2> Place(const BattleSnapshot& _state) const noexcept;

private:
  std::uint8_t m_index = NO_TARGET;
};

} // namespace Game
