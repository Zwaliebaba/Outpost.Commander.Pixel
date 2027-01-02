#pragma once

#include "Parts.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Game
{

  /// What stands in the hangar, ready to fly. The Ram flies with our shield or with the call sign of the Raiders, never with both.
  enum class OwnShip : std::uint8_t
  {
    Wren,
    RamWithShield,
    RamWithCallSign
  };
  inline constexpr std::size_t OWN_SHIP_COUNT = 3;

  /// What the wreck of the Ram is missing.
  enum class RamSection : std::uint8_t
  {
    Fuel, // From ice. It starts the workshop, once and for good.
    Engine,
    Cooling,
    Eyes
  };
  inline constexpr std::size_t RAM_SECTION_COUNT = 4;

  /// The wreck of a Ram that the drone brought, and how far one commander is with it (Design/27-A-Ship-From-Scrap.md). A lost ship takes
  /// nothing of it away.
  struct SecondShip
  {
    bool isLookedAt = false; // The commander has read what it needs. Before that Raiders leave nothing behind.
    bool isIceAboard = false;
    std::array<bool, RAM_SECTION_COUNT> isDone{}; // For each RamSection.
    bool hasChosen = false;                       // Between the shield and the call sign, for the first time.
    OwnShip flown = OwnShip::Wren;                // The one that leaves the hangar.

    [[nodiscard]] bool Has(RamSection _section) const noexcept
    {
      return isDone[static_cast<std::size_t>(_section)];
    }
    /// Nothing is missing any more, and it flies.
    [[nodiscard]] bool IsWhole() const noexcept;
    /// It was looked at, and something is still missing.
    [[nodiscard]] bool IsInWork() const noexcept
    {
      return isLookedAt && !IsWhole();
    }
    [[nodiscard]] bool NeedsIce() const noexcept
    {
      return isLookedAt && !isIceAboard && !Has(RamSection::Fuel);
    }

    [[nodiscard]] bool operator==(const SecondShip&) const = default;
  };

  /// The small parts that go into a section, all at once. None for the fuel.
  [[nodiscard]] Parts PartsFor(RamSection _section) noexcept;
  /// All parts that are not built in yet.
  [[nodiscard]] Parts PartsMissing(const SecondShip& _ship) noexcept;

  /// Whether somebody can have come this far with it.
  [[nodiscard]] bool IsPossible(const SecondShip& _ship) noexcept;

  /// The pale rock, past the wreck. It is larger than what anybody will ever cut from it.
  inline constexpr DirectX::XMFLOAT2 ICE_PLACE{1390.0F, -1265.0F};
  inline constexpr float ICE_REACH_UNITS = 80.0F; // From its middle, so about as far from its side as from a find.

  /// Clears the place, and puts the ice there.
  void AddIce(std::vector<Rock>& _rocks);

} // namespace Game
