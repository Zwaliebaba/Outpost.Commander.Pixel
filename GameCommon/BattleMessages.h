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
inline constexpr std::size_t RAIDER_COUNT = 2;

/// The crew stations of this test. Each carries out one order at a time.
enum class Station : std::uint8_t
{
  Repair,
  Weapons,
  Cargo,
  Scanner
};
inline constexpr std::size_t STATION_COUNT = 4;

/// Everything the client tells the server.
struct BattleCommand
{
  FlightInput input;
  std::array<bool, STATION_COUNT> orders{}; // Starts the order of that station, or cancels it when it is running.
  bool nextTarget = false;
  bool toggleFire = false;
  bool restart = false;
};

enum class SlotState : std::uint8_t
{
  Working,
  Damaged, // Half effect.
  Off
};

enum class HeatState : std::uint8_t
{
  Cold,
  Warm,
  Hot,
  Overheated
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
  Trace,     // Something warm is behind the rock at this position.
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

/// Why the cannon does or does not fire at the marked target.
enum class AimState : std::uint8_t
{
  NoTarget,
  NotSeen,
  OutOfRange,
  OutOfArc,
  Blocked,
  Armored, // It fires, and does nothing.
  OnTarget,
  HoldingFire,
  CannonOff
};

struct Bolt
{
  DirectX::XMFLOAT2 position{};
  DirectX::XMFLOAT2 velocity{};
  bool isHostile = false;
  bool isHeavy = false;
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
  SlotState cannon = SlotState::Working;
  SlotState engine = SlotState::Working;
  bool isSeen = false; // A Raider sees the ship right now.

  std::array<Contact, RAIDER_COUNT> contacts{};
  std::size_t markedIndex = RAIDER_COUNT; // RAIDER_COUNT when nothing is marked.
  AimState aim = AimState::NoTarget;
  bool isHeavyShotReady = false;

  std::array<float, STATION_COUNT> orderFractions{}; // Zero for a station without an order.
  float focusSeconds = 0.0F;                         // How long the scanner still sees through rocks.
  std::uint32_t decoyCount = 0;
  bool isDecoyOut = false;
  DirectX::XMFLOAT2 decoyPosition{};

  std::vector<Bolt> bolts;
  std::vector<Burst> bursts;
};

} // namespace Game
