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

/// Everything the client tells the server. The nose follows the mouse, so there is no key to turn.
struct BattleCommand
{
  FlightInput input;               // The server works out the turn from the place of the mouse.
  DirectX::XMFLOAT2 aimPosition{}; // The place in the world below the mouse.
  bool fire = false;               // The cannon, for as long as it is held.
  bool chargeLance = false;        // Held: the lance charges. Let go: it fires.
  bool burst = false;              // Out of the way, to the side the ship is told to go.
  bool useSlot = false;            // What is built into the special slot. In this test a missile.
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
  bool isOpen = false; // It has just attacked and cannot do anything. Every hit counts for more.
  float sinceHitSeconds = 1000.0F;
};

/// Where an attack is going to be, before it comes. A ship that does not touch the mark is safe.
struct DangerMark
{
  DirectX::XMFLOAT2 from{};
  float headingRadians = 0.0F;
  float lengthUnits = 0.0F;
  float halfWidthUnits = 0.0F;
  float progress = 0.0F; // One when the attack comes.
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
  bool isOverheated = false;  // The cannon stutters until the ship has cooled down.
  float lanceFraction = 0.0F; // How far the lance is charged.
  float slotFraction = 1.0F;  // One when the special slot is ready.
  float sinceHurtSeconds = 1000.0F;
  bool isSeen = false; // A Raider sees the ship right now.

  std::array<Contact, RAIDER_COUNT> contacts{};

  std::vector<DangerMark> marks;
  std::vector<Shot> shots;
  std::vector<Burst> bursts;
};

} // namespace Game
