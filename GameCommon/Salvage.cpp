#include "pch.h"

#include "Salvage.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
    }

    bool IsSlow(const ShipState& _ship) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.velocity))) < WORK_SPEED_UNITS_PER_SECOND;
    }

  } // namespace

  bool IsInWreck(const Find& _find, std::size_t _index) noexcept
  {
    if (_index >= WRECK_FIND_COUNT)
    {
      return false;
    }
    return _find.state == FindState::Unknown ||
           (_find.state == FindState::Floating && _find.position.x == FIND_PLACES[_index].x && _find.position.y == FIND_PLACES[_index].y);
  }

  std::size_t FindInReach(const ShipState& _ship, std::span<const Find, FIND_COUNT> _finds) noexcept
  {
    std::size_t best = FIND_COUNT;
    float bestDistance = WORK_REACH_UNITS;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const float distance = DistanceBetween(_ship.position, _finds[i].position);
      if (_finds[i].state == FindState::Floating && distance < bestDistance)
      {
        best = i;
        bestDistance = distance;
      }
    }
    return best;
  }

  bool IsAtDock(const ShipState& _ship) noexcept
  {
    return IsSlow(_ship) && DistanceBetween(_ship.position, DOCK_PLACE) < DOCK_RADIUS_UNITS;
  }

  std::size_t LastTaken(std::span<const Find, FIND_COUNT> _finds) noexcept
  {
    std::size_t last = FIND_COUNT;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      if (_finds[i].state == FindState::Carried && (last == FIND_COUNT || _finds[i].holdOrder > _finds[last].holdOrder))
      {
        last = i;
      }
    }
    return last;
  }

  std::uint8_t CountIn(std::span<const Find, FIND_COUNT> _finds, FindState _state) noexcept
  {
    return static_cast<std::uint8_t>(std::ranges::count(_finds, _state, &Find::state));
  }

  std::optional<FindKind> FindSet::At(FitPlace _place) const noexcept
  {
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const auto kind = static_cast<FindKind>(i);
      if (Has(kind) && FitPlaceOf(kind) == _place)
      {
        return kind;
      }
    }
    return std::nullopt;
  }

  Belongings BelongingsIn(std::span<const Find, FIND_COUNT> _finds) noexcept
  {
    Belongings belongings;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      if (_finds[i].state == FindState::Stored)
      {
        belongings.stored.Add(static_cast<FindKind>(i));
      }
      else if (_finds[i].state == FindState::Fitted)
      {
        belongings.fitted.Add(static_cast<FindKind>(i));
      }
    }
    return belongings;
  }

  bool IsPossible(const Belongings& _belongings) noexcept
  {
    std::array<std::size_t, FIT_PLACE_COUNT> counts{};
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const auto kind = static_cast<FindKind>(i);
      const bool isFitted = _belongings.fitted.Has(kind);
      counts[static_cast<std::size_t>(FitPlaceOf(kind))] += isFitted ? 1U : 0U;
      if (isFitted && _belongings.stored.Has(kind))
      {
        return false;
      }
    }
    return std::ranges::all_of(counts, [](std::size_t _count) { return _count <= 1; });
  }

} // namespace Game
