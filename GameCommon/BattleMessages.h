#pragma once

#include "FlightModel.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Game
{

inline constexpr std::uint32_t TICKS_PER_SECOND = 120;
inline constexpr std::size_t RAIDER_COUNT = 3;

/// The guns, in the order of the keys 1 to 4. They turn by themselves, so the ship can fly one way and shoot another.
enum class Weapon : std::uint8_t
{
  Cannon,  // Ready again at once. Glances off armor.
  Lance,   // Strong, and armor does not stop it.
  Missile, // Flies around rocks, and breaks off a charge.
  Mine     // Stays behind, for whoever is chasing you. Needs no target.
};
inline constexpr std::size_t WEAPON_COUNT = 4;

/// Everything the client tells the server.
struct BattleCommand
{
  FlightInput input;
  std::array<bool, WEAPON_COUNT> fire{}; // A key that is held fires again as soon as its gun is ready.
  bool lockNext = false;
  bool lockNearest = false; // To this place in the world.
  DirectX::XMFLOAT2 lockPosition{};
  bool restart = false;
};

enum class HeatState : std::uint8_t
{
  Cold,
  Warm,
  Hot // Seen from far away.
};

enum class RaiderKind : std::uint8_t
{
  Unknown,
  Ram,
  Lurker
};

/// How much the commander knows about a Raider.
enum class ContactState : std::uint8_t
{
  Unknown,
  Trace,     // Something warm is about here, or behind the rock that is here.
  LastKnown, // It was here when it was last seen.
  Seen,
  Destroyed
};

/// What the scanner knows about one Raider. Whatever the commander cannot know is left at its default, so no client can show it.
struct Contact
{
  RaiderKind kind = RaiderKind::Unknown;
  ContactState state = ContactState::Unknown;
  DirectX::XMFLOAT2 position{};
  float headingRadians = 0.0F;
  float hullFraction = 0.0F;
  bool isThrusting = false;
  bool isCharging = false; // A Ram that is about to charge or doing so.
};

/// Whether a gun can hit the locked Raider now.
enum class LockState : std::uint8_t
{
  None,
  NotSeen,
  RockInTheWay,
  Clear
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

struct Mine
{
  DirectX::XMFLOAT2 position{};
  float ageSeconds = 0.0F;
};

/// A flash where something was hit or blew up.
struct Burst
{
  DirectX::XMFLOAT2 position{};
  float radiusUnits = 0.0F;
  float ageSeconds = 0.0F;
};

enum class Outcome : std::uint8_t
{
  Waiting, // For the first key.
  Fighting,
  Won,
  Lost
};

/// Everything the server tells one commander about one moment. The client draws this and decides nothing.
struct BattleSnapshot
{
  Outcome outcome = Outcome::Waiting;
  float elapsedSeconds = 0.0F;

  ShipState ship;
  float hullFraction = 1.0F;
  float shieldFraction = 1.0F;
  float heatFraction = 0.0F;
  HeatState heatState = HeatState::Cold;
  bool isSeen = false; // A Raider sees the ship right now.

  std::array<Contact, RAIDER_COUNT> contacts{};

  std::size_t lockedIndex = RAIDER_COUNT; // RAIDER_COUNT when nothing is locked.
  LockState lock = LockState::None;
  std::array<float, WEAPON_COUNT> cooldownFractions{}; // One right after a shot, zero when ready.

  std::vector<Shot> shots;
  std::vector<Mine> mines;
  std::vector<Burst> bursts;
};

} // namespace Game
