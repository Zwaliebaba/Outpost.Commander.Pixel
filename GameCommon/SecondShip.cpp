#include "pch.h"

#include "SecondShip.h"

#include <functional>

using namespace DirectX;

namespace Game
{

  bool SecondShip::IsWhole() const noexcept
  {
    return std::ranges::all_of(isDone, std::identity{});
  }

  Parts PartsFor(RamSection _section) noexcept
  {
    // Starting values: two rounds of three Raiders, and one trip to the Warren.
    constexpr std::array<Parts, RAM_SECTION_COUNT> NEEDS{{{}, {{0, 4, 0}}, {{4, 0, 0}}, {{0, 0, 2}}}};
    return NEEDS[static_cast<std::size_t>(_section)];
  }

  Parts PartsMissing(const SecondShip& _ship) noexcept
  {
    Parts missing;
    for (std::size_t i = 0; i < RAM_SECTION_COUNT; ++i)
    {
      const auto section = static_cast<RamSection>(i);
      missing.Add(_ship.Has(section) ? Parts{} : PartsFor(section));
    }
    return missing;
  }

  bool IsPossible(const SecondShip& _ship) noexcept
  {
    const bool isBegun = _ship.isIceAboard || std::ranges::any_of(_ship.isDone, std::identity{});
    return (!isBegun || _ship.isLookedAt) && !(_ship.isIceAboard && _ship.Has(RamSection::Fuel)) && (!_ship.hasChosen || _ship.IsWhole()) &&
           _ship.flown <= OwnShip::RamWithCallSign && (_ship.flown == OwnShip::Wren || _ship.hasChosen);
  }

  void AddIce(std::vector<Rock>& _rocks)
  {
    constexpr float CLEAR_UNITS = 130.0F; // So that it stands alone, and everybody sees that it is another one.
    constexpr std::uint32_t SHAPE = 2;
    std::erase_if(_rocks,
                  [](const Rock& _rock)
                  {
                    const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&_rock.position), XMLoadFloat2(&ICE_PLACE));
                    return XMVectorGetX(XMVector2Length(apart)) < CLEAR_UNITS + _rock.radiusUnits;
                  });
    _rocks.push_back({.position = ICE_PLACE, .radiusUnits = ROCK_RADIUS_UNITS[0], .shapeIndex = SHAPE, .isIce = true});
  }

} // namespace Game
