#pragma once

#include "FlightModel.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace Game
{

/// What is played. A fight alone starts with all three Raiders and has no outpost and no wreck.
enum class Scenario : std::uint8_t
{
  Salvage,
  FightOnly,
  LockedFight, // With a locked target and an action bar instead of guns that are aimed.
  Hunt         // The fight as in the salvage: the guns fire by themselves, and Raiders watch before they attack.
};

/// Whether there is an outpost, a wreck and something to take home.
[[nodiscard]] constexpr bool HasSalvage(Scenario _scenario) noexcept
{
  return _scenario == Scenario::Salvage;
}

/// Whether the guns fire by themselves at what is selected, and the commander only flies. Raiders are patient there: they stay near their
/// post, and watch for a while before they attack.
[[nodiscard]] constexpr bool HasGunners(Scenario _scenario) noexcept
{
  return _scenario == Scenario::Salvage || _scenario == Scenario::Hunt;
}

/// What lies in the wreck. The Wren has room to carry one, and a place to fit each.
enum class FindKind : std::uint8_t
{
  Scanner,
  Radiator
};
inline constexpr std::size_t FIND_COUNT = 2;

enum class FindState : std::uint8_t
{
  Unknown, // Nobody has looked at the wreck yet.
  Floating,
  Carried,
  Fitted
};

/// Every commander has their own two, so nobody can take the find of somebody else.
struct Find
{
  FindState state = FindState::Unknown;
  DirectX::XMFLOAT2 position{}; // Only while it floats.
};
using FindList = std::array<Find, FIND_COUNT>;

// Everybody knows these places, so no snapshot has to carry them. A ship docks in front of the outpost, where the hangar opens.
inline constexpr DirectX::XMFLOAT2 DOCK_PLACE{0.0F, 0.0F};
inline constexpr DirectX::XMFLOAT2 OUTPOST_PLACE{-75.0F, -75.0F};
inline constexpr float DOCK_RADIUS_UNITS = 50.0F;
inline constexpr DirectX::XMFLOAT2 WRECK_PLACE{1100.0F, -1000.0F};
inline constexpr std::array<DirectX::XMFLOAT2, FIND_COUNT> FIND_PLACES{{{1150.0F, -950.0F}, {1050.0F, -950.0F}}};

inline constexpr float WORK_REACH_UNITS = 38.0F;
inline constexpr float WORK_SPEED_UNITS_PER_SECOND = 35.0F; // Anything faster, and the cable lets go.

/// How far to either side of the nose the focused scanner looks.
inline constexpr float SCANNER_HALF_ARC_RADIANS = 0.4F;

/// The number of the floating find that the cable reaches, or FIND_COUNT.
[[nodiscard]] std::size_t FindInReach(const ShipState& _ship, std::span<const Find, FIND_COUNT> _finds) noexcept;

/// Slow and in front of the hangar.
[[nodiscard]] bool IsAtDock(const ShipState& _ship) noexcept;

/// The number of the find that is on board, or FIND_COUNT.
[[nodiscard]] std::size_t CarriedFind(std::span<const Find, FIND_COUNT> _finds) noexcept;

} // namespace Game
