#pragma once

#include "FlightModel.h"
#include "Obstacles.h"
#include "Progress.h"
#include "RockField.h"
#include "Salvage.h"
#include "SecondShip.h"
#include "Sector.h"
#include "Story.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Game
{

  inline constexpr std::uint32_t TICKS_PER_SECOND = 120;
  inline constexpr float TICK_SECONDS = 1.0F / static_cast<float>(TICKS_PER_SECOND);

  /// What is on the action bar (GameCommon/Abilities.h). The cannon is there to be switched on and off, and fires by itself.
  enum class Ability : std::uint8_t
  {
    None,
    Cannon,
    Lance,
    Burner,
    Vent,
    Jam
  };
  inline constexpr std::size_t ABILITY_COUNT = 5; // Without None.

  inline constexpr std::uint8_t NO_TARGET = 255;
  inline constexpr std::uint8_t NO_FIND = 255;

  /// Everything the client tells the server. To turn, the ship is told a place to point at, whatever key or mouse chose it.
  struct BattleCommand
  {
    FlightInput input;               // The server works out the turn from the place to point at.
    DirectX::XMFLOAT2 aimPosition{}; // In the sector of the ship, or so near that the nearest place of this name is meant.
    bool fire = false;               // The attack is on: the cannon fires by itself at the target.
    bool burst = false;              // Out of the way, to the side the ship is told to go.
    bool work = false;               // Held: the ship brakes, and the crew takes what is in reach, or enters the hangar.
    bool drop = false;               // What was taken last. At once.
    bool restart = false;

    std::uint8_t targetIndex = NO_TARGET;   // The number of the contact that is selected.
    bool isConsidering = false;             // The scanner looks closer at the selected contact.
    Ability pressedAbility = Ability::None; // In this tick. It is remembered for a moment when it comes a little early.
    std::uint8_t changedFind = NO_FIND;     // In the hangar: the number of the find to put on the ship, or to take off it.
    bool callsRaider = false;               // Renn calls the selected contact over, when he has something to call with.
    StoryCommand story{};                   // What the commander does in the station.
  };

  enum class HeatState : std::uint8_t
  {
    Cold,
    Warm,
    Hot // Seen from far away.
  };

  enum class ShotKind : std::uint8_t
  {
    Cannon,
    Lance,
    Burner,
    Raider
  };

  struct Shot
  {
    ShotKind kind = ShotKind::Cannon;
    DirectX::XMFLOAT2 position{};
    DirectX::XMFLOAT2 velocity{};
    float ageSeconds = 0.0F;
  };

  /// The action bar of one ship.
  struct AbilityState
  {
    float sharedSeconds = 0.0F; // Until the next ability. Cannon and Jam do not wait for it.
    float ventSeconds = 0.0F;
    float jamSeconds = 0.0F;
    float queuedSeconds = 0.0F; // How long the ability that came too early is still remembered.
    std::uint8_t aimPoints = 0; // Cannon shots build them up, and the lance uses them all.
    Ability queued = Ability::None;
    Ability last = Ability::None;
  };

  /// A ship with everything in it that its own commander controls. The server plays it, and a client far away plays it on by the same
  /// rules, so that a key does something at once.
  struct CombatShip
  {
    static constexpr float RADIUS_UNITS = 13.0F;
    static constexpr float FIRST_HULL = 100.0F; // At level 1, and with nothing learned.
    static constexpr float FIRST_SHIELD = 40.0F;
    static constexpr float POD_JUMP_SECONDS = 4.0F;  // Long enough to see what happened, and too short to become a chore.
    static constexpr float SEEN_COLD_UNITS = 110.0F; // Seen from how far, by how hot. The same rule holds for both sides.
    static constexpr float SEEN_WARM_UNITS = 240.0F;
    static constexpr float SEEN_HOT_UNITS = 420.0F;
    static constexpr float SHOT_REACH_UNITS = 460.0F; // Further away nobody sees a shot.

    Sector sector; // Where the position below is in.
    ShipState flight;
    float hull = FIRST_HULL;
    float shield = FIRST_SHIELD;
    float heat = 0.0F;
    bool isOverheated = false;  // Everything loads slower until the ship has cooled down.
    float cannonSeconds = 0.0F; // Until the cannon fires again.
    float sinceShotSeconds = 1000.0F;
    float burstSeconds = 0.0F; // How long the burst still lasts.
    float sinceBurstSeconds = 1000.0F;
    DirectX::XMFLOAT2 burstVelocity{};
    float sinceHurtSeconds = 1000.0F;
    std::uint8_t holdCount = 0; // Finds in the hold. Each makes the ship slower and takes a part of the shield.
    FindSet fitted;             // At most one at each place.
    bool isTowing = false;      // Something heavy hangs behind it: slow, and no burst.
    OwnShip kind = OwnShip::Wren;
    bool isPod = false;       // The ship is lost, and the crew is in the escape pod. It has an engine, one jump home and nothing else.
    float jumpSeconds = 0.0F; // Until the pod jumps.
    AbilityState abilities;
    Progress progress; // Of its commander. It is here because it changes what the ship can do.

    /// Raiders take it for one of theirs, until it shoots at them.
    [[nodiscard]] bool IsDisguised() const noexcept
    {
      return kind == OwnShip::RamWithCallSign;
    }

    [[nodiscard]] float FullHull() const noexcept;
    /// With what the hold leaves of it.
    [[nodiscard]] float FullShield() const noexcept;
    /// With an empty hold.
    [[nodiscard]] float WholeShield() const noexcept;
    [[nodiscard]] float HullFraction() const noexcept;
    /// Of the whole shield, so what the hold takes shows as missing.
    [[nodiscard]] float ShieldFraction() const noexcept;
    [[nodiscard]] float HeatFraction() const noexcept;
    [[nodiscard]] HeatState Heat() const noexcept;
    /// As a Raider sees it from far away. The Heat store hides what is only warm.
    [[nodiscard]] HeatState ShownHeat() const noexcept;
    /// From how far away a Raider sees it, without a rock in between.
    [[nodiscard]] float SeenFromUnits() const noexcept;
    /// With something heavy behind it the engine makes the ship warm, and never hot.
    [[nodiscard]] bool IsPulling(const BattleCommand& _command) const noexcept;
    /// Slow enough for Suri to hear something outside.
    [[nodiscard]] bool IsStill() const noexcept;
  };

  /// True when the commander does anything at all. The first time, the fight begins.
  [[nodiscard]] bool HasAnyKey(const BattleCommand& _command) noexcept;
  /// What is left of a command while its commander is in the station and nobody is at the controls.
  [[nodiscard]] BattleCommand CommandInStation(const BattleCommand& _command, const ShipState& _ship) noexcept;

  /// What the guns fire at.
  struct AimTarget
  {
    DirectX::XMFLOAT2 position{};
    DirectX::XMFLOAT2 velocity{};
  };

  /// A shot that left the ship, and what it will do.
  struct FiredShot
  {
    Shot shot;
    float damage = 0.0F;
  };

  /// How this ship flies, with what is in its hold and what is fitted to it.
  [[nodiscard]] FlightTuning TuningOf(const CombatShip& _ship) noexcept;

  /// Plays one tick of flying: the engines, the burst, what is in the way, and the repairs of the crew. What stands still (Solids.h) has to be
  /// that of the sector that the ship is in, and the place of every body is told in that sector too. At its edge the ship goes on in the next
  /// one.
  void StepShipFlight(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _solids,
                      std::span<const Body> _bodies = {}) noexcept;

  /// The ship of another commander, for whoever meets it. At the dock one that lies still is pushed aside, or a single parked ship could keep
  /// everybody out.
  [[nodiscard]] Body BodyOf(const DirectX::XMFLOAT2& _position, bool _isThrusting, bool _isInRegion) noexcept;

  /// The crew leaves a ship that is lost. The pod shoots out where the ship was, and keeps what the crew has learned.
  void EjectPod(CombatShip& _ship) noexcept;

  /// The crew of the station repairs a ship only after the fight: so many seconds after the last shot and the last hit. A Raider forgets
  /// whom it lost in the same time.
  inline constexpr float REPAIR_QUIET_SECONDS = 10.0F;
  /// How long the station still waits. 0 when it repairs.
  [[nodiscard]] float RepairWaitSeconds(const CombatShip& _ship) noexcept;

  /// Everything that fights heats the ship. At the limit it overheats, until it has cooled down again.
  void AddHeat(CombatShip& _ship, float _heat) noexcept;
  void Cool(CombatShip& _ship, float _heatPerSecond) noexcept;

} // namespace Game
