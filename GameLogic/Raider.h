#pragma once

#include "BattleMessages.h"
#include "FlightModel.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace Game
{

/// What a Raider notices in one tick. It knows no more than this, so hiding from it works.
struct RaiderSenses
{
  bool isTargetSeen = false;
  DirectX::XMFLOAT2 targetPosition{};
  DirectX::XMFLOAT2 targetVelocity{};
  bool isTargetHot = false;
  std::size_t commanderIndex = 0; // Whose ship that is. Only for what the shots follow.
};

/// One enemy. A Ram looks for you and charges; a Lurker waits cold behind a rock and fires a volley.
/// Both show first where the attack will be, and cannot do anything for a while after it.
class Raider
{
public:
  static constexpr float RADIUS_UNITS = 14.0F;
  static constexpr float ARMOR_HALF_ARC_RADIANS = 1.05F; // 60 degrees to either side of the nose of a Ram.
  static constexpr float BOLT_UNITS_PER_SECOND = 300.0F;

  /// In a locked fight the bolts of a Lurker follow their target, so it takes longer to prepare them and everybody can see it do so.
  /// Against a ship with gunners it is patient: it stays near its post, and watches whoever it sees for a while before it attacks.
  Raider(RaiderKind _kind, const DirectX::XMFLOAT2& _position, Scenario _scenario = Scenario::FightOnly);

  /// Plays one tick. Returns true when it fires a bolt along its nose. It begins an attack only when it may.
  [[nodiscard]] bool Step(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack);

  /// Takes damage and remembers where it came from.
  void Hurt(float _damage, const DirectX::XMFLOAT2& _shooter) noexcept;
  /// Something happened there, and it goes to look.
  void Hear(const DirectX::XMFLOAT2& _place) noexcept;
  /// Whatever it was doing, it is open now.
  void Daze(float _seconds) noexcept;
  /// Breaks off an attack that it prepares. Returns false when there was none, or when it is too late.
  bool Jam() noexcept;
  void Ignite() noexcept;
  /// A heavy hit moves it, unless it is attacking: a mark must stay true.
  void XM_CALLCONV Push(DirectX::FXMVECTOR _velocity) noexcept;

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
  [[nodiscard]] float Hull() const noexcept
  {
    return m_hull;
  }
  [[nodiscard]] bool IsCold() const noexcept
  {
    return m_warmSeconds <= 0.0F;
  }
  [[nodiscard]] bool IsAttacking() const noexcept
  {
    return m_mode == Mode::WindUp || m_mode == Mode::Charge || m_mode == Mode::Volley;
  }
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_mode == Mode::Dazed;
  }
  [[nodiscard]] float SinceHitSeconds() const noexcept
  {
    return m_sinceHitSeconds;
  }
  /// How sure it is that somebody is there. At one it attacks. One that is not patient always is.
  [[nodiscard]] float NoticeFraction() const noexcept
  {
    return m_noticeFraction;
  }
  /// How far it is with preparing an attack, or 0.
  [[nodiscard]] float CastFraction() const noexcept;
  [[nodiscard]] float BurnSeconds() const noexcept
  {
    return m_burnSeconds;
  }
  /// Where its attack is going to be. Nothing as long as it still aims.
  [[nodiscard]] std::optional<DangerMark> Danger(std::span<const Rock> _rocks) const noexcept;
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
    Charge, // Of a Ram.
    Volley, // Of a Lurker.
    Dazed,
    Hide
  };

  void Enter(Mode _mode) noexcept;
  [[nodiscard]] bool IsRoused() const noexcept
  {
    return m_noticeFraction >= 1.0F;
  }
  /// Grows sure of what it sees, or forgets it. Returns true while it only watches.
  [[nodiscard]] bool StepNotice(const RaiderSenses& _senses) noexcept;
  /// Where it goes when it is after nobody.
  [[nodiscard]] DirectX::XMFLOAT2 PatrolPlace() const noexcept;
  [[nodiscard]] bool HasGuidedBolts() const noexcept
  {
    return m_isLockedFight && m_kind == RaiderKind::Lurker;
  }
  [[nodiscard]] float WindUpSeconds() const noexcept;
  /// From the moment that it is marked, an attack does not change. One that follows its target has no mark.
  [[nodiscard]] bool IsAimFixed() const noexcept;
  [[nodiscard]] FlightInput StepRam(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack) noexcept;
  [[nodiscard]] FlightInput StepLurker(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack, bool& _fires) noexcept;
  [[nodiscard]] FlightInput StepWindUp(const RaiderSenses& _senses) noexcept;
  [[nodiscard]] FlightInput StepBehindRock(std::span<const Rock> _rocks) const noexcept;
  void ChooseRock(std::span<const Rock> _rocks) noexcept;

  RaiderKind m_kind;
  bool m_isLockedFight;
  bool m_isPatient;
  DirectX::XMFLOAT2 m_post; // Where it started.
  FlightTuning m_tuning;
  ShipState m_ship;
  Mode m_mode = Mode::Search;
  float m_fullHull;
  float m_hull;
  float m_modeSeconds = 0.0F;
  float m_warmSeconds = 0.0F; // How long it can still be seen from far away.
  float m_shotSeconds = 0.0F;
  float m_burnSeconds = 0.0F;
  int m_shotsLeft = 0;
  int m_volleysLeft = 0;
  float m_sinceHitSeconds = 1000.0F;
  float m_noticeFraction;
  float m_unseenSeconds = 0.0F; // Since it last saw anybody.
  bool m_hasHeard = false;      // It knows that somebody is about, and is sure sooner.
  bool m_hasMemory = false;
  DirectX::XMFLOAT2 m_memory{}; // Where it last knew the target to be.
  std::size_t m_patrolIndex = 0;
  std::size_t m_rockIndex = 0;
  bool m_hasRock = false;
};

} // namespace Game
