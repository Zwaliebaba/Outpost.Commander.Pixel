#pragma once

#include "BattleMessages.h"
#include "FlightModel.h"
#include "Obstacles.h"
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
    std::optional<DirectX::XMFLOAT2> helperPosition =
      std::nullopt; // The nearest other Raider that is after nobody yet. Whoever flees goes there.
    std::optional<DirectX::XMFLOAT2> hidingPlace =
      std::nullopt; // Somebody wants to see where it hides. It goes there as soon as it is badly hurt.
  };

  /// One enemy. A Ram looks for you and charges; a Lurker waits cold behind a rock, comes close, and fires
  /// volleys that follow its target. Whoever fights one keeps it in reach, until it is badly damaged and flees for a while. Both show first what they are about to do, and cannot do anything for a while after it.
  class Raider
  {
  public:
    static constexpr float RADIUS_UNITS = 14.0F;
    static constexpr float BOLT_UNITS_PER_SECOND = 300.0F;

    /// It stays near its post, and watches whoever it sees for a while before it attacks.
    Raider(RaiderKind _kind, const DirectX::XMFLOAT2& _position, std::uint8_t _level = 1);

    /// Plays one tick, among the rocks and whatever else stands in the way (Solids.h). Returns true when it fires a bolt along its nose. It
    /// begins an attack only when it may.
    [[nodiscard]] bool Step(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack);

    /// Takes damage and remembers where it came from.
    void Hurt(float _damage, const DirectX::XMFLOAT2& _shooter) noexcept;
    /// From now on this is its post: it waits there, or a Ram flies to the second place and back. It has forgotten whoever it was after.
    void Guard(const DirectX::XMFLOAT2& _post, const DirectX::XMFLOAT2& _other) noexcept;
    /// From now on it flies between two places, hides from nobody, and has not noticed anybody.
    void Patrol(const DirectX::XMFLOAT2& _first, const DirectX::XMFLOAT2& _second) noexcept;
    /// It is on its way to its post, and nobody has seen it yet.
    void ComeFrom(const DirectX::XMFLOAT2& _place) noexcept
    {
      m_ship.position = _place;
    }
    /// It waited for somebody, and is after them from the start.
    void Rouse(const DirectX::XMFLOAT2& _place) noexcept;
    /// It is patched up.
    void Mend(float _hull) noexcept
    {
      m_hull = std::min(m_fullHull, m_hull + _hull);
    }
    /// Something happened there, and it goes to look.
    void Hear(const DirectX::XMFLOAT2& _place) noexcept;
    /// It is sure of somebody, and has not told the others yet.
    [[nodiscard]] bool WantsToCall() const noexcept
    {
      return IsRoused() && !m_hasCalled;
    }
    /// From now on it has called, once for each time that it is sure. Others can have heard it or not.
    void Call(bool _isHeard) noexcept;
    /// It is after nobody and was not told of anybody, so a call would bring it.
    [[nodiscard]] bool IsIdle() const noexcept
    {
      return IsAlive() && !IsRoused() && !(m_hasHeard && m_hasMemory);
    }
    /// It called a moment ago, and somebody heard it.
    [[nodiscard]] bool IsCalling() const noexcept
    {
      return m_callSeconds > 0.0F;
    }
    /// Where it last knew its target to be.
    [[nodiscard]] const DirectX::XMFLOAT2& Memory() const noexcept
    {
      return m_memory;
    }
    /// Whatever it was doing, it is open now.
    void Daze(float _seconds) noexcept;
    /// Breaks off an attack that it prepares, and leaves it open for so many times as long as usual. Returns false when there was none, or when it is too late.
    bool Jam(float _openFactor = 1.0F) noexcept;
    void Ignite(float _damagePerSecond) noexcept;
    /// For somebody who sees this for the first time: its volleys take longer to prepare.
    void AimSlowly() noexcept
    {
      m_isSlow = true;
    }
    [[nodiscard]] bool IsSlow() const noexcept
    {
      return m_isSlow;
    }
    /// A heavy hit moves it, unless it is attacking: a mark must stay true.
    void XM_CALLCONV Push(DirectX::FXMVECTOR _velocity) noexcept;
    /// It drifts out of the others, unless it is attacking, for the same reason.
    void MakeRoom(std::span<const Body> _others, std::span<const Rock> _solids) noexcept;

    [[nodiscard]] RaiderKind Kind() const noexcept
    {
      return m_kind;
    }
    [[nodiscard]] std::uint8_t Level() const noexcept
    {
      return m_level;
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
    [[nodiscard]] bool IsFleeing() const noexcept
    {
      return m_mode == Mode::Flee;
    }
    /// Straight to where it hides, and it does not turn back.
    [[nodiscard]] bool IsRunningHome() const noexcept
    {
      return m_isRunningHome && IsFleeing();
    }
    [[nodiscard]] bool IsOpen() const noexcept
    {
      return m_mode == Mode::Dazed;
    }
    [[nodiscard]] float SinceHitSeconds() const noexcept
    {
      return m_sinceHitSeconds;
    }
    /// How sure it is that somebody is there. At one it attacks.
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

  private:
    enum class Mode : std::uint8_t
    {
      Search, // Ram: fly the patrol, or to where the target was. Lurker: wait behind the rock.
      Attack,
      WindUp,
      Charge, // Of a Ram.
      Volley, // Of a Lurker.
      Dazed,
      Flee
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
      return m_kind == RaiderKind::Lurker;
    }
    [[nodiscard]] float WindUpSeconds() const noexcept;
    /// From the moment that it is marked, an attack does not change. One that follows its target has no mark.
    [[nodiscard]] bool IsAimFixed() const noexcept;
    [[nodiscard]] FlightInput StepRam(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack) noexcept;
    [[nodiscard]] FlightInput StepLurker(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack, bool& _fires) noexcept;
    [[nodiscard]] bool WantsToFlee(const RaiderSenses& _senses) const noexcept;
    /// Towards a place, and through the Warren by its ways.
    [[nodiscard]] FlightInput Steer(const DirectX::XMFLOAT2& _goal, std::span<const Rock> _rocks) const noexcept;
    [[nodiscard]] bool WaitsForTarget(const RaiderSenses& _senses) const noexcept;
    [[nodiscard]] FlightInput StepFlee(const RaiderSenses& _senses, std::span<const Rock> _rocks) noexcept;
    [[nodiscard]] FlightInput StepWindUp(const RaiderSenses& _senses) noexcept;
    [[nodiscard]] FlightInput StepBehindRock(std::span<const Rock> _rocks) const noexcept;
    void ChooseRock(std::span<const Rock> _rocks) noexcept;

    RaiderKind m_kind;
    std::uint8_t m_level;
    std::array<DirectX::XMFLOAT2, 4> m_round; // The places that it goes to, when it is after nobody. The first one is its post.
    bool m_isPatrolling = false;              // Flies between two places until it notices somebody.
    bool m_isGuard = false;                   // In the Warren. It does not look for another rock.
    FlightTuning m_tuning;
    ShipState m_ship;
    Mode m_mode = Mode::Search;
    float m_fullHull;
    float m_hull;
    float m_modeSeconds = 0.0F;
    float m_warmSeconds = 0.0F; // How long it can still be seen from far away.
    float m_shotSeconds = 0.0F;
    float m_burnSeconds = 0.0F;
    float m_burnDamagePerSecond = 0.0F;
    int m_shotsLeft = 0;
    float m_chargeUnits = 0.0F; // How far this charge goes.
    bool m_isClose = false;     // It has come as near as it wants to.
    bool m_hasFled = false;     // Only once.
    bool m_isRunningHome = false;
    bool m_isSlow = false; // In aiming, for the first fight of somebody.
    float m_sinceHitSeconds = 1000.0F;
    float m_noticeFraction = 0.0F;
    float m_unseenSeconds = 0.0F; // Since it last saw anybody.
    bool m_hasHeard = false;      // It knows that somebody is about, and is sure sooner.
    bool m_hasCalled = false;
    float m_callSeconds = 0.0F; // How long its call still shows.
    bool m_hasMemory = false;
    DirectX::XMFLOAT2 m_memory{}; // Where it last knew the target to be.
    std::size_t m_patrolIndex = 0;
    std::size_t m_rockIndex = 0;
    bool m_hasRock = false;
  };

} // namespace Game
