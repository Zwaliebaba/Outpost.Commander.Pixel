#include "pch.h"

#include "Solids.h"

#include "Courier.h"
#include "Obstacles.h"
#include "Salvage.h"
#include "Warren.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    /// A round part of a hull, as the models are built: so far to the right of the middle on the screen, and so far down it.
    struct HullPart
    {
      float rightUnits = 0.0F;
      float downUnits = 0.0F;
      float radiusUnits = 0.0F;
    };

    constexpr std::array<HullPart, 17> STATION{{
      {0.0F, -14.0F, 31.0F},  // The drum.
      {-19.0F, 20.0F, 14.0F}, // The hangar.
      {0.0F, 20.0F, 14.0F},
      {19.0F, 20.0F, 14.0F},
      {-30.7F, 37.0F, 4.0F}, // Its two arms. The dock begins where they end.
      {-30.7F, 45.0F, 4.0F},
      {-30.7F, 52.0F, 4.0F},
      {30.7F, 37.0F, 4.0F},
      {30.7F, 45.0F, 4.0F},
      {30.7F, 52.0F, 4.0F},
      {-35.0F, -16.0F, 6.0F}, // The workshop behind its corridor, and its tanks.
      {-53.0F, -16.0F, 16.0F},
      {-51.0F, -38.0F, 12.0F},
      {35.0F, -16.0F, 6.0F}, // The power module, and its radiators.
      {50.0F, -16.0F, 11.0F},
      {63.0F, -27.0F, 8.0F},
      {63.0F, -5.0F, 8.0F},
    }};

    constexpr std::array<HullPart, 8> LARGE_WRECK{{
      {22.0F, 3.0F, 10.0F}, // The front.
      {35.0F, -4.0F, 10.0F},
      {46.0F, -9.0F, 7.0F},
      {0.0F, 2.0F, 7.0F},     // What still holds it together.
      {-22.0F, -2.0F, 11.0F}, // The back, and its radiator.
      {-36.0F, -9.0F, 11.0F},
      {-27.0F, 10.0F, 10.0F},
      {1.4F, 36.8F, 8.0F}, // The buoy beside it.
    }};

    // These two turn all the time, so they are round.
    constexpr std::array<HullPart, 1> WREN_WRECK{{{0.0F, 0.0F, 16.0F}}};
    constexpr std::array<HullPart, 1> RAM_WRECK{{{0.0F, 0.0F, 17.0F}}};

    void AddHull(std::vector<Rock>& _solids, const XMFLOAT2& _middle, std::span<const HullPart> _parts)
    {
      constexpr float DIAGONAL = 0.70710678F;
      for (const HullPart& part : _parts)
      {
        _solids.push_back({.position = {_middle.x + (part.downUnits + part.rightUnits) * DIAGONAL,
                                        _middle.y + (part.downUnits - part.rightUnits) * DIAGONAL},
                           .radiusUnits = part.radiusUnits,
                           .isHull = true});
      }
    }

  } // namespace

  std::vector<Rock> BuildSolids(std::span<const Rock> _rocks)
  {
    std::vector<Rock> solids(_rocks.begin(), _rocks.end());
    AddHull(solids, OUTPOST_PLACE, STATION);
    AddHull(solids, WRECK_PLACE, LARGE_WRECK);
    AddHull(solids, DRIFTING_WRECK_PLACES[static_cast<std::size_t>(DriftingWreck::Wren)], WREN_WRECK);
    AddHull(solids, DRIFTING_WRECK_PLACES[static_cast<std::size_t>(DriftingWreck::Ram)], RAM_WRECK);
    return solids;
  }

  std::vector<Rock> BuildSolidsWithWall(std::span<const Rock> _rocks)
  {
    std::vector<Rock> rocks(_rocks.begin(), _rocks.end());
    const std::vector<Rock> wall = BuildWall();
    rocks.insert(rocks.end(), wall.begin(), wall.end());
    return BuildSolids(rocks); // The hulls stay the last ones.
  }

  bool IsStoppedByWall(const Story& _story, const CombatShip& _ship) noexcept
  {
    return HasWall(_story) && (_ship.isPod || _ship.kind == OwnShip::Wren);
  }

  XMFLOAT2 NextAroundHulls(const XMFLOAT2& _here, const XMFLOAT2& _goal) noexcept
  {
    // With room for a ship, and without the dock.
    constexpr std::array<Rock, 2> ROUND{
      {{.position = OUTPOST_PLACE, .radiusUnits = 92.0F}, {.position = WRECK_PLACE, .radiusUnits = 72.0F}}};
    constexpr float AHEAD_UNITS = 60.0F;
    const XMVECTOR here = XMLoadFloat2(&_here);
    const XMVECTOR goal = XMLoadFloat2(&_goal);
    const Rock* hull = FindRockBetween(here, goal, ROUND);
    if (hull == nullptr)
    {
      return _goal;
    }
    const XMVECTOR toHull = XMVectorSubtract(XMLoadFloat2(&hull->position), here);
    const XMVECTOR toGoal = XMVectorSubtract(goal, here);
    const float distance = XMVectorGetX(XMVector2Length(toHull));
    const bool isBeside = XMVectorGetX(XMVector2Dot(toHull, toGoal)) <= 0.0F; // It is past it already.
    if (isBeside || XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&hull->position), goal))) < hull->radiusUnits)
    {
      return _goal;
    }
    // Along its edge, on the side where the goal is.
    const float side = XMVectorGetX(XMVector2Cross(toHull, toGoal)) < 0.0F ? -1.0F : 1.0F;
    const float aside = side * std::asin(std::min(1.0F, hull->radiusUnits / distance));
    XMFLOAT2 next;
    XMStoreFloat2(&next, XMVectorMultiplyAdd(DirectionOf(TurnTowards(0.0F, toHull) + aside), XMVectorReplicate(AHEAD_UNITS), here));
    return next;
  }

} // namespace Game
