#include "pch.h"

#include "Parts.h"

#include "BattleMessages.h"

#include <functional>

namespace Game
{

  bool Parts::IsEmpty() const noexcept
  {
    return *this == Parts{};
  }

  bool Parts::Has(const Parts& _wanted) const noexcept
  {
    return std::ranges::equal(counts, _wanted.counts, std::ranges::greater_equal{});
  }

  void Parts::Add(const Parts& _more) noexcept
  {
    for (std::size_t i = 0; i < PART_COUNT; ++i)
    {
      counts[i] = static_cast<std::uint8_t>(std::min(counts[i] + _more.counts[i], 255));
    }
  }

  void Parts::Remove(const Parts& _some) noexcept
  {
    for (std::size_t i = 0; i < PART_COUNT; ++i)
    {
      counts[i] = static_cast<std::uint8_t>(counts[i] - std::min(counts[i], _some.counts[i]));
    }
  }

  Parts PartsCarriedBy(RaiderKind _kind, bool _isGuard) noexcept
  {
    constexpr Parts KEEPS_WATCH{{0, 0, 2}};
    constexpr Parts STAYS_COLD{{2, 0, 0}};
    constexpr Parts TURNS_HEAVY_PLATES{{0, 1, 0}};
    if (_kind == RaiderKind::Unknown)
    {
      return {};
    }
    if (_isGuard)
    {
      return KEEPS_WATCH;
    }
    return _kind == RaiderKind::Lurker ? STAYS_COLD : TURNS_HEAVY_PLATES;
  }

} // namespace Game
