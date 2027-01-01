#include "pch.h"

#include "Parts.h"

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

  Parts PartsLeftBy(std::size_t _raiderIndex) noexcept
  {
    // First a Lurker, which has to stay cold. Then two Rams, which carry heavy plates, and the last and strongest one sees best.
    constexpr std::array<Parts, 3> LEFT{{{{2, 0, 0}}, {{0, 1, 0}}, {{0, 1, 1}}}};
    return _raiderIndex < LEFT.size() ? LEFT[_raiderIndex] : Parts{};
  }

} // namespace Game
