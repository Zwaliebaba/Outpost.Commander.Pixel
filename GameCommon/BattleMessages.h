#pragma once

#include "CombatShip.h"
#include "Courier.h"
#include "FlightModel.h"
#include "Salvage.h"
#include "Sector.h"
#include "Story.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Game
{

  inline constexpr std::size_t RAIDER_COUNT = 3;
  inline constexpr std::size_t MAX_COMMANDERS = 4;

  enum class RaiderKind : std::uint8_t
  {
    Unknown,
    Ram,
    Lurker
  };

  inline constexpr std::size_t RAIDER_KIND_COUNT = 3; // With Unknown.

  /// The hull of a whole one. Nothing misses, and the action bar needs time to play its part.
  [[nodiscard]] constexpr float FullHullOf(RaiderKind _kind, int _level) noexcept
  {
    return (_kind == RaiderKind::Ram ? 480.0F : 300.0F) * LevelFactor(_level);
  }

  /// How much the commander knows about a Raider.
  enum class ContactState : std::uint8_t
  {
    Unknown,
    Trace,     // Something warm is about here, or behind the rock that is here.
    LastKnown, // It was here when it was last seen.
    Seen,
    Destroyed
  };

  // What considering something out of sight tells, trait by trait. Unknown until then (Design/04-Raiders-and-Tactics.md).
  enum class HeatTrait : std::uint8_t
  {
    Unknown,
    Cold,
    Warm
  };
  enum class MotionTrait : std::uint8_t
  {
    Unknown,
    Still,
    Drifting,
    Turning,
    UnderPower
  };
  enum class MaterialTrait : std::uint8_t
  {
    Unknown,
    Metallic
  };
  enum class RhythmTrait : std::uint8_t
  {
    Unknown,
    Steady,
    Irregular
  };
  inline constexpr std::uint8_t TRAIT_COUNT = 4;
  inline constexpr float CONSIDER_SECONDS = 4.0F; // For each trait, and for how a kind of Raider fights.

  /// How a fight with one Raider would go, by its level and with the ship as it is now. Only for a kind that the commander understands.
  enum class Odds : std::uint8_t
  {
    Unknown,
    LeaveNow,
    Bad,
    Even,
    Good,
    Easy
  };

  /// What the scanner knows about one Raider. Whatever the commander cannot know is left at its default, so no client can show it.
  struct Contact
  {
    RaiderKind kind = RaiderKind::Unknown;
    ContactState state = ContactState::Unknown;
    std::uint8_t level = 0; // 0 as long as nobody has seen it.
    DirectX::XMFLOAT2 position{};
    DirectX::XMFLOAT2 velocity{};
    float headingRadians = 0.0F;
    float hullFraction = 0.0F;
    bool isThrusting = false;
    bool isOpen = false;           // It has just attacked and cannot do anything. Every hit counts for more.
    bool isFleeing = false;        // Badly damaged. It turns back after a while.
    bool isRunningHome = false;    // To the Warren, and it does not turn back. Whoever follows it sees where that is.
    bool isCalling = false;        // Another Raider just heard it, and comes.
    bool wouldBringOthers = false; // Another one is near enough to hear it, with no rock in between.
    float sinceHitSeconds = 1000.0F;
    float castFraction = 0.0F; // How far it is with an attack that can be jammed. 0 when it prepares none.
    float burnSeconds = 0.0F;  // How long the burner still burns on it.

    HeatTrait heat = HeatTrait::Unknown;
    MotionTrait motion = MotionTrait::Unknown;
    MaterialTrait material = MaterialTrait::Unknown;
    RhythmTrait rhythm = RhythmTrait::Unknown;
    float considerFraction = 0.0F; // How far the scanner is with the next thing there is to learn.
    bool isSeeingYou = false;      // Only known while the commander sees it too.
    float noticeFraction = 0.0F;   // One when it attacks. Below that it only watches, and still lets you go.
    bool isUnderstood = false;     // The commander knows how its kind fights.
    Odds odds = Odds::Unknown;
    Parts cargo;           // What it leaves when it is destroyed. Only for a commander who has a use for that.
    bool isFooled = false; // It sees the ship, and takes it for one of its own.
  };

  // How long a Raider prepares an attack, from the first moment that it can be jammed.
  inline constexpr float RAM_CAST_SECONDS = 1.1F;
  inline constexpr float LURKER_CAST_SECONDS = 2.0F;

  inline constexpr float MARKED_SECONDS = 0.7F; // The warning before an attack. Shorter than this, nobody can answer it.

  /// Where an attack is going to be, before it comes. A ship that does not touch the mark is safe.
  struct DangerMark
  {
    DirectX::XMFLOAT2 from{};
    float headingRadians = 0.0F;
    float lengthUnits = 0.0F;
    float halfWidthUnits = 0.0F;
    float progress = 0.0F; // One when the attack comes.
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

  /// Another commander in the same fight. Friends always know where they are.
  struct Friend
  {
    DirectX::XMFLOAT2 position{};
    DirectX::XMFLOAT2 velocity{};
    float headingRadians = 0.0F;
    float hullFraction = 0.0F;
    bool isThrusting = false;
    bool isPod = false; // Their ship is lost.
    OwnShip kind = OwnShip::Wren;
    FindSet fitted;
  };

  /// Everything the server tells one commander about one moment. The client draws this and decides nothing.
  ///
  /// What stands still is told in the sector of the region: the station, the wreck, the rocks, the finds, the parts, the caller and the courier. What moves is told in
  /// the sector of the ship. As long as the ship is in its region, that is the same.
  struct BattleSnapshot
  {
    Scenario scenario = Scenario::Salvage;
    Outcome outcome = Outcome::Waiting;
    float elapsedSeconds = 0.0F;

    Sector region;       // The sector that the region lies in.
    CombatShip ship;     // All of it, because the client plays it on until the server has heard the newest command.
    bool isSeen = false; // A Raider sees the ship right now.

    std::array<Contact, RAIDER_COUNT> contacts{};
    std::vector<Friend> friends;
    FindList finds{};
    float workFraction = 0.0F;     // How far the cable or the door of the station is.
    std::uint8_t hangarVisits = 0; // It changes when finds are brought home.
    Parts locker;                  // On board.
    Parts storedParts;
    std::vector<PartPile> piles; // Floating, for this commander alone.

    Story story;
    bool isDocked = false;           // In the station. Nothing outside can reach the ship.
    DirectX::XMFLOAT2 callerPlace{}; // Only while the caller floats.
    Courier courier;
    float callSeconds = 0.0F; // Until Renn can call again.
    Hearing hearing = Hearing::Nothing;
    float listenFraction = 0.0F; // One when Suri has a whole line.

    std::vector<DangerMark> marks;
    std::vector<Shot> shots;
    std::vector<Burst> bursts;
  };

  /// Outside its region a ship flies through empty space: nothing of the region can reach it, and it can reach nothing there.
  [[nodiscard]] inline bool IsInRegion(const BattleSnapshot& _state) noexcept
  {
    return _state.ship.sector == _state.region;
  }
  /// Something that stands still, in the sector of the ship.
  [[nodiscard]] inline DirectX::XMFLOAT2 PlaceFromShip(const BattleSnapshot& _state, const DirectX::XMFLOAT2& _place) noexcept
  {
    return PlaceSeenFrom(_state.ship.sector, _state.region, _place);
  }

  /// Whether the ship can do anything. Where there is an outpost to go back to, it goes on after the last Raider.
  [[nodiscard]] constexpr bool IsPlaying(Scenario _scenario, Outcome _outcome) noexcept
  {
    return _outcome == Outcome::Fighting || (_outcome == Outcome::Won && HasSalvage(_scenario));
  }
  [[nodiscard]] inline bool IsPlaying(const BattleSnapshot& _state) noexcept
  {
    return IsPlaying(_state.scenario, _state.outcome);
  }

} // namespace Game
