#pragma once

#include "FlightModel.h"
#include "RockField.h"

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

/// What is on the action bar of a locked fight (GameCommon/Abilities.h).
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

/// The bit of an ability in BattleCommand::heldAbilities.
[[nodiscard]] constexpr std::uint32_t BitOf(Ability _ability) noexcept
{
  return 1U << static_cast<std::uint32_t>(_ability);
}

/// Everything the client tells the server. The nose follows the mouse, so there is no key to turn.
struct BattleCommand
{
  FlightInput input;               // The server works out the turn from the place of the mouse.
  DirectX::XMFLOAT2 aimPosition{}; // The place in the world below the mouse.
  bool fire = false;               // The cannon, for as long as it is held. With gunners: the guns are live.
  bool chargeLance = false;        // Held: the lance charges. Let go: it fires.
  bool burst = false;              // Out of the way, to the side the ship is told to go.
  bool useSlot = false;            // What is built into the special slot. In this test a missile.
  bool work = false;               // Held: the ship brakes, and the crew takes or fits what is in reach.
  bool drop = false;               // What is on board. At once.
  bool restart = false;

  std::uint8_t targetIndex = NO_TARGET; // The number of the contact that is selected, or locked in a locked fight.
  bool isConsidering = false;           // The scanner looks closer at the selected contact.

  // Only in a locked fight.
  std::uint32_t heldAbilities = 0;        // A bit for each.
  Ability pressedAbility = Ability::None; // In this tick. It is remembered for a moment when it comes a little early.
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
  Missile,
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
  float sharedSeconds = 0.0F; // Until the next ability. Jam does not wait for it.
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
  static constexpr float FULL_HULL = 100.0F;
  static constexpr float FULL_SHIELD = 40.0F;
  static constexpr float SHOT_REACH_UNITS = 460.0F; // Further away nobody sees a shot.

  ShipState flight;
  float hull = FULL_HULL;
  float shield = FULL_SHIELD;
  float heat = 0.0F;
  bool isOverheated = false;  // The cannon stutters until the ship has cooled down.
  float cannonSeconds = 0.0F; // Until the next shot.
  float sinceShotSeconds = 1000.0F;
  float lanceSeconds = 0.0F; // How long the lance has been charging.
  float slotSeconds = 0.0F;  // Until the special slot is ready.
  float burstSeconds = 0.0F; // How long the burst still lasts.
  float sinceBurstSeconds = 1000.0F;
  DirectX::XMFLOAT2 burstVelocity{};
  float sinceHurtSeconds = 1000.0F;
  bool isLoaded = false;    // Something heavy is on board.
  bool hasScanner = false;  // On the nose. The cannon sits on the flank then, and loads slower.
  bool hasRadiator = false; // On the spine. It cools, and it shows from far away.
  AbilityState abilities;   // Only used in a locked fight.

  [[nodiscard]] float HullFraction() const noexcept;
  [[nodiscard]] float ShieldFraction() const noexcept;
  [[nodiscard]] float HeatFraction() const noexcept;
  [[nodiscard]] float LanceFraction() const noexcept; // How far the lance is charged.
  [[nodiscard]] float SlotFraction() const noexcept;  // One when the special slot is ready.
  [[nodiscard]] HeatState Heat() const noexcept;
};

/// True when the commander does anything at all. The first time, the fight begins.
[[nodiscard]] bool HasAnyKey(const BattleCommand& _command) noexcept;

/// Something the gunner may aim at.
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

/// Plays one tick of flying: the engines, the burst, the rocks, and the repairs of the crew.
void StepShipFlight(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _rocks) noexcept;

/// Everything that fights heats the ship. At the limit it overheats, until it has cooled down again.
void AddHeat(CombatShip& _ship, float _heat) noexcept;
void Cool(CombatShip& _ship, float _heatPerSecond) noexcept;

/// Whether the gunners can fire the cannon at something.
enum class GunBearing : std::uint8_t
{
  Ready,
  TooFar,
  OutsideArc // The commander has to turn the ship.
};
inline constexpr float GUNNER_HALF_ARC_RADIANS = 0.7F; // To either side of the nose, 40 degrees.
inline constexpr float GUNNER_REACH_UNITS = 270.0F;    // A little further than any Raider attacks from.
[[nodiscard]] GunBearing BearingOf(const ShipState& _ship, const DirectX::XMFLOAT2& _place) noexcept;

/// The same as StepShipGuns, for guns that fire by themselves at one target for as long as they are live. Nothing without a target.
void StepShipGunners(CombatShip& _ship, const BattleCommand& _command, const std::optional<AimTarget>& _target,
                     std::vector<FiredShot>& _fired);

/// Plays one tick of the guns and of the heat. What was fired is added to the list.
void StepShipGuns(CombatShip& _ship, const BattleCommand& _command, std::span<const AimTarget> _targets, std::vector<FiredShot>& _fired);

} // namespace Game
