#pragma once

#include "BattleMessages.h"
#include "FlightModel.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <span>

namespace Game
{

/// What a Raider notices in one tick. It knows no more than this, so hiding from it works.
struct RaiderSenses
{
  bool isTargetSeen = false;
  DirectX::XMFLOAT2 targetPosition{};
  DirectX::XMFLOAT2 targetVelocity{};
};

/// One enemy. A Ram looks for you and charges; a Lurker waits cold behind a rock, shoots a few times and hides again.
class Raider
{
public:
  static constexpr float RADIUS_UNITS = 14.0F;
  static constexpr float ARMOR_HALF_ARC_RADIANS = 1.05F; // 60 degrees to either side of the nose of a Ram.
  static constexpr float BOLT_UNITS_PER_SECOND = 260.0F;

  Raider(RaiderKind _kind, const DirectX::XMFLOAT2& _position);

  /// Plays one tick. Returns true when it fires a bolt along its nose.
  [[nodiscard]] bool Step(const RaiderSenses& _senses, std::span<const Rock> _rocks);

  /// Takes damage and remembers where it came from.
  void Hurt(float _damage, const DirectX::XMFLOAT2& _shooter) noexcept;
  /// Tells it where a noise came from.
  void Hear(const DirectX::XMFLOAT2& _source) noexcept;
  /// A Ram that hit something needs a moment. That is when to shoot it.
  void EndCharge(float _dazedSeconds) noexcept;

  [[nodiscard]] RaiderKind Kind() const noexcept
  {
    return m_kind;
  }
  [[nodiscard]] const ShipState& Ship() const noexcept
  {
    return m_ship;
  }
  [[nodiscard]] bool IsAlive() const noexcept
  {
    return m_hull > 0.0F;
  }
  [[nodiscard]] float HullFraction() const noexcept;
  [[nodiscard]] bool IsCold() const noexcept
  {
    return m_warmSeconds <= 0.0F;
  }
  [[nodiscard]] bool IsWindingUp() const noexcept
  {
    return m_mode == Mode::WindUp;
  }
  [[nodiscard]] bool IsCharging() const noexcept
  {
    return m_mode == Mode::Charge;
  }
  /// Whether armor stops a shot that comes from this place.
  [[nodiscard]] bool XM_CALLCONV IsArmoredAgainst(DirectX::FXMVECTOR _from) const noexcept;

private:
  enum class Mode : std::uint8_t
  {
    Search, // Ram: fly the patrol, or to where the target was. Lurker: wait behind the rock.
    Attack,
    WindUp,
    Charge,
    Dazed,
    Hide
  };

  void Enter(Mode _mode) noexcept;
  [[nodiscard]] FlightInput StepRam(const RaiderSenses& _senses, std::span<const Rock> _rocks) noexcept;
  [[nodiscard]] FlightInput StepLurker(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool& _fires) noexcept;
  [[nodiscard]] FlightInput StepBehindRock(std::span<const Rock> _rocks) const noexcept;
  void ChooseRock(std::span<const Rock> _rocks) noexcept;

  RaiderKind m_kind;
  FlightTuning m_tuning;
  ShipState m_ship;
  Mode m_mode = Mode::Search;
  float m_hull;
  float m_modeSeconds = 0.0F;
  float m_warmSeconds = 0.0F; // How long it can still be seen from far away.
  float m_shotSeconds = 0.0F;
  int m_shotsLeft = 0;
  bool m_hasMemory = false;
  DirectX::XMFLOAT2 m_memory{}; // Where it last knew the target to be.
  std::size_t m_patrolIndex = 0;
  std::size_t m_rockIndex = 0;
  bool m_hasRock = false;
};

} // namespace Game
