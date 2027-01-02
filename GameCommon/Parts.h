#pragma once

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace Game
{

  enum class RaiderKind : std::uint8_t;

  /// What Raiders leave behind (Design/20-Items-and-Trade.md). It is counted, and one is like the other.
  enum class PartKind : std::uint8_t
  {
    Coil,
    Servo,
    Lens
  };
  inline constexpr std::size_t PART_COUNT = 3;

  /// So many of each kind: in the locker, at home, floating somewhere, or asked for by somebody.
  struct Parts
  {
    std::array<std::uint8_t, PART_COUNT> counts{};

    [[nodiscard]] std::uint8_t Of(PartKind _kind) const noexcept
    {
      return counts[static_cast<std::size_t>(_kind)];
    }
    [[nodiscard]] bool IsEmpty() const noexcept;
    /// Whether all of these are among them.
    [[nodiscard]] bool Has(const Parts& _wanted) const noexcept;
    /// More than 255 of a kind are not counted.
    void Add(const Parts& _more) noexcept;
    /// Only what it has.
    void Remove(const Parts& _some) noexcept;

    [[nodiscard]] bool operator==(const Parts&) const = default;
  };

  /// What floats together at one place, for one commander alone.
  struct PartPile
  {
    DirectX::XMFLOAT2 position{};
    Parts parts;
  };
  inline constexpr std::size_t MOST_PILES = 4; // With a fifth, the oldest is gone.

  /// What a Raider has on board, and leaves when it is destroyed. Never by luck, so whoever wants something knows whom to go for.
  [[nodiscard]] Parts PartsCarriedBy(RaiderKind _kind, bool _isGuard) noexcept;

} // namespace Game
