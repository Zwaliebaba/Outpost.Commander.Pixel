#pragma once

#include "FlightModel.h"
#include "Parts.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace Game
{

  /// What is played. The rules of flying and fighting are the same. The fight alone starts with all three Raiders.
  enum class Scenario : std::uint8_t
  {
    Salvage,
    FightOnly
  };

  /// Whether there is an outpost, a wreck and something to take home.
  [[nodiscard]] constexpr bool HasSalvage(Scenario _scenario) noexcept
  {
    return _scenario == Scenario::Salvage;
  }

  /// What can be found (Design/06-Finds-and-Fitting.md). The first six lie in the wreck, in the order of their places on the ship.
  enum class FindKind : std::uint8_t
  {
    Scanner,
    Plate,
    ShortCannon,
    Radiator,
    DeepShield,
    Afterburner,
    HeatStore // In the stores at home, behind a door that is shut at first (Design/23-Where-To.md).
  };
  inline constexpr std::size_t FIND_COUNT = 7;
  inline constexpr std::size_t WRECK_FIND_COUNT = 6;

  /// Where a find goes on the ship. There is room for one at each.
  enum class FitPlace : std::uint8_t
  {
    Nose,
    Spine,
    Stern
  };
  inline constexpr std::size_t FIT_PLACE_COUNT = 3;

  [[nodiscard]] constexpr FitPlace FitPlaceOf(FindKind _kind) noexcept
  {
    if (_kind == FindKind::Afterburner)
    {
      return FitPlace::Stern;
    }
    return _kind < FindKind::Radiator ? FitPlace::Nose : FitPlace::Spine;
  }

  /// Some of the finds, each at most once.
  class FindSet
  {
  public:
    [[nodiscard]] constexpr bool Has(FindKind _kind) const noexcept
    {
      return (m_bits & BitOf(_kind)) != 0;
    }
    constexpr void Add(FindKind _kind) noexcept
    {
      m_bits = static_cast<std::uint8_t>(m_bits | BitOf(_kind));
    }
    constexpr void Remove(FindKind _kind) noexcept
    {
      m_bits = static_cast<std::uint8_t>(m_bits & ~BitOf(_kind));
    }
    [[nodiscard]] constexpr bool IsEmpty() const noexcept
    {
      return m_bits == 0;
    }
    /// The one at this place. At most one, when the set is what a ship wears.
    [[nodiscard]] std::optional<FindKind> At(FitPlace _place) const noexcept;

    /// For messages. What is not a find is left out.
    [[nodiscard]] constexpr std::uint8_t Bits() const noexcept
    {
      return m_bits;
    }
    [[nodiscard]] static constexpr FindSet FromBits(std::uint8_t _bits) noexcept
    {
      FindSet set;
      set.m_bits = static_cast<std::uint8_t>(_bits & ((1U << FIND_COUNT) - 1U));
      return set;
    }
    [[nodiscard]] bool operator==(const FindSet&) const = default;

  private:
    [[nodiscard]] static constexpr unsigned BitOf(FindKind _kind) noexcept
    {
      return 1U << static_cast<unsigned>(_kind);
    }

    std::uint8_t m_bits = 0;
  };

  /// The finds that a commander has at home and on the ship, and the small parts at home. They outlive the round and the game.
  struct Belongings
  {
    FindSet stored;
    FindSet fitted;
    Parts parts{};

    [[nodiscard]] bool operator==(const Belongings&) const = default;
  };

  /// Whether somebody can have this. What comes from a file or from another computer may be anything.
  [[nodiscard]] bool IsPossible(const Belongings& _belongings) noexcept;

  enum class FindState : std::uint8_t
  {
    Unknown, // Nobody has looked at the wreck yet.
    Floating,
    Carried,
    Stored,
    Fitted
  };

  /// Every commander has their own, so nobody can take the find of somebody else.
  struct Find
  {
    FindState state = FindState::Unknown;
    std::uint8_t holdOrder = 0;   // Only while it is carried. The highest was taken last.
    DirectX::XMFLOAT2 position{}; // Only while it floats.
  };
  using FindList = std::array<Find, FIND_COUNT>;

  /// Without the parts, because those are not among the finds.
  [[nodiscard]] Belongings BelongingsIn(std::span<const Find, FIND_COUNT> _finds) noexcept;

  inline constexpr std::uint8_t HOLD_SIZE = 4;

  /// What is left of the shield with so many finds in the hold. It is the price of carrying: a slow ship alone got home as safely as an
  /// empty one (Design/06-Finds-and-Fitting.md).
  [[nodiscard]] constexpr float ShieldLeft(int _holdCount) noexcept
  {
    return 1.0F - static_cast<float>(_holdCount) / static_cast<float>(HOLD_SIZE);
  }

  // Everybody knows these places, so no snapshot has to carry them. A ship docks in front of the outpost, where the hangar opens.
  inline constexpr DirectX::XMFLOAT2 DOCK_PLACE{0.0F, 0.0F};
  inline constexpr DirectX::XMFLOAT2 OUTPOST_PLACE{-75.0F, -75.0F};
  inline constexpr float DOCK_RADIUS_UNITS = 50.0F;
  inline constexpr DirectX::XMFLOAT2 WRECK_PLACE{1100.0F, -1000.0F};
  /// Around the wreck, and so far apart that the cable reaches only one at a time.
  inline constexpr std::array<DirectX::XMFLOAT2, WRECK_FIND_COUNT> FIND_PLACES{
    {{1155.0F, -940.0F}, {1185.0F, -1020.0F}, {1130.0F, -1090.0F}, {1050.0F, -940.0F}, {1020.0F, -1035.0F}, {1055.0F, -1090.0F}}};

  inline constexpr float WORK_REACH_UNITS = 38.0F;
  inline constexpr float WORK_SPEED_UNITS_PER_SECOND = 35.0F; // Anything faster, and the cable lets go.

  /// How far to either side of the nose the focused scanner looks.
  inline constexpr float SCANNER_HALF_ARC_RADIANS = 0.4F;

  /// Whether this one floats where it always lay, and not where somebody dropped it or was lost.
  [[nodiscard]] bool IsInWreck(const Find& _find, std::size_t _index) noexcept;

  /// The number of the floating find that the cable reaches, or FIND_COUNT.
  [[nodiscard]] std::size_t FindInReach(const ShipState& _ship, std::span<const Find, FIND_COUNT> _finds) noexcept;

  /// Slow and in front of the hangar.
  [[nodiscard]] bool IsAtDock(const ShipState& _ship) noexcept;

  /// The number of the find that was taken last and is still in the hold, or FIND_COUNT.
  [[nodiscard]] std::size_t LastTaken(std::span<const Find, FIND_COUNT> _finds) noexcept;
  [[nodiscard]] std::uint8_t CountIn(std::span<const Find, FIND_COUNT> _finds, FindState _state) noexcept;

} // namespace Game
