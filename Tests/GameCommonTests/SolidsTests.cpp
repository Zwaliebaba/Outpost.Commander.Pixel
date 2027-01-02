#include "pch.h"

#include "CombatShip.h"
#include "Courier.h"
#include "Obstacles.h"
#include "Salvage.h"
#include "Solids.h"
#include "Story.h"

using namespace DirectX;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  namespace
  {

    constexpr float SHIP_UNITS = CombatShip::RADIUS_UNITS;

    float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
    {
      return std::hypot(_a.x - _b.x, _a.y - _b.y);
    }

    /// How far a ship there is from the nearest thing that stops it.
    float RoomAt(const XMFLOAT2& _place, std::span<const Rock> _solids) noexcept
    {
      float room = 1000.0F;
      for (const Rock& solid : _solids)
      {
        room = std::min(room, DistanceBetween(_place, solid.position) - solid.radiusUnits - SHIP_UNITS);
      }
      return room;
    }

    /// Holds W for a while, with the nose at a place.
    CombatShip FlyAt(const XMFLOAT2& _from, const XMFLOAT2& _goal, float _seconds, std::span<const Rock> _solids,
                     std::span<const Body> _bodies = {})
    {
      CombatShip ship;
      ship.flight.position = _from;
      ship.flight.headingRadians = std::atan2(_goal.y - _from.y, _goal.x - _from.x);
      for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(_seconds * static_cast<float>(TICKS_PER_SECOND)); ++i)
      {
        StepShipFlight(ship, {.input = {.thrust = true}, .aimPosition = _goal}, _solids, _bodies);
      }
      return ship;
    }

  } // namespace

  TEST_CLASS(SolidsTests)
  {
  public:
    TEST_METHOD(TheRocksComeFirstAndStayAsTheyAre)
    {
      const std::vector<Rock> rocks = BuildRockField();
      const std::vector<Rock> solids = BuildSolids(rocks);
      Assert::IsTrue(solids.size() > rocks.size() && std::ranges::none_of(rocks, &Rock::isHull));
      for (std::size_t i = 0; i < solids.size(); ++i)
      {
        Assert::IsTrue(solids[i].isHull == (i >= rocks.size()));
        Assert::IsTrue(i >= rocks.size() || solids[i].position.x == rocks[i].position.x);
      }
    }

    TEST_METHOD(NobodyFliesThroughTheStationOrAWreck)
    {
      const std::vector<Rock> solids = BuildSolids({});
      for (const XMFLOAT2& place : {OUTPOST_PLACE, WRECK_PLACE, DRIFTING_WRECK_PLACES[1], DRIFTING_WRECK_PLACES[2]})
      {
        constexpr int SIDE_COUNT = 24;
        constexpr float FROM_UNITS = 200.0F;
        for (int i = 0; i < SIDE_COUNT; ++i)
        {
          const float angle = XM_2PI * static_cast<float>(i) / static_cast<float>(SIDE_COUNT);
          const XMFLOAT2 from{place.x + std::cos(angle) * FROM_UNITS, place.y + std::sin(angle) * FROM_UNITS};
          const CombatShip ship = FlyAt(from, place, 5.0F, solids);
          Assert::IsTrue(RoomAt(ship.flight.position, solids) > -2.0F);
          Assert::IsTrue(DistanceBetween(ship.flight.position, place) > SHIP_UNITS);
          Assert::AreEqual(ship.FullHull(), ship.hull); // It costs nothing.
        }
      }
    }

    TEST_METHOD(TheDockIsFreeAndOpenToTheFront)
    {
      const std::vector<Rock> solids = BuildSolids(BuildRockField());
      int freeCount = 0;
      int count = 0;
      for (int column = 0; column <= 25; ++column)
      {
        for (int row = 0; row <= 25; ++row)
        {
          const float x = static_cast<float>(column) * 4.0F - DOCK_RADIUS_UNITS;
          const float y = static_cast<float>(row) * 4.0F - DOCK_RADIUS_UNITS;
          if (std::hypot(x, y) < DOCK_RADIUS_UNITS)
          {
            ++count;
            freeCount += RoomAt({x, y}, solids) >= 0.0F ? 1 : 0;
          }
        }
      }
      Assert::IsTrue(freeCount * 100 >= count * 95, std::to_wstring(freeCount * 100 / count).c_str());
      // Straight in, from everywhere but behind.
      for (int step = 0; step < 32; ++step)
      {
        const float angle = static_cast<float>(step) * 0.1F - XM_PIDIV4;
        XMFLOAT2 place{DOCK_PLACE.x + std::cos(angle) * 85.0F, DOCK_PLACE.y + std::sin(angle) * 85.0F};
        for (int i = 0; i < 85; ++i)
        {
          Assert::IsTrue(RoomAt(place, BuildSolids({})) >= 0.0F);
          place = {place.x - std::cos(angle), place.y - std::sin(angle)};
        }
      }
    }

    TEST_METHOD(WhatIsTakenLiesWhereAShipCanReachIt)
    {
      const std::vector<Rock> solids = BuildSolids(BuildRockField());
      const auto canReach = [&](const XMFLOAT2& _place, float _reachUnits)
      {
        for (int step = 0; step < 32; ++step)
        {
          const float angle = static_cast<float>(step) * 0.2F;
          const float reach = _reachUnits * 0.8F;
          if (RoomAt({_place.x + std::cos(angle) * reach, _place.y + std::sin(angle) * reach}, solids) >= 0.0F)
          {
            return true;
          }
        }
        return false;
      };
      for (const XMFLOAT2& place : FIND_PLACES)
      {
        Assert::IsTrue(canReach(place, WORK_REACH_UNITS));
      }
      Assert::IsTrue(canReach(BREAKER_PLACE, WORK_REACH_UNITS) && canReach(DRIFTING_WRECK_PLACES[0], WORK_REACH_UNITS));
      Assert::IsTrue(COURIER_RADIUS_UNITS + SHIP_UNITS < WORK_REACH_UNITS);
    }

    TEST_METHOD(AShipStopsAtAnotherOneAndDoesNotMoveIt)
    {
      const Body other = BodyOf({300.0F, 0.0F}, false, true); // Away from the dock.
      const CombatShip ship = FlyAt({100.0F, 0.0F}, {900.0F, 0.0F}, 4.0F, {}, std::span(&other, 1));
      Assert::AreEqual(300.0F - 2.0F * SHIP_UNITS, ship.flight.position.x, 1.0F);
      Assert::AreEqual(ship.FullHull(), ship.hull);
    }

    TEST_METHOD(AParkedShipMakesRoomAtTheDockOnly)
    {
      const XMFLOAT2 atDock{20.0F, 0.0F};
      Assert::IsTrue(BodyOf(atDock, false, true).isPushedAside);
      Assert::IsFalse(BodyOf(atDock, true, true).isPushedAside);   // Under power it is no obstacle that waits there.
      Assert::IsFalse(BodyOf(atDock, false, false).isPushedAside); // In another sector there is no dock.
      Assert::IsFalse(BodyOf({200.0F, 0.0F}, false, true).isPushedAside);
    }

    TEST_METHOD(TwoInOnePlaceDriftApart)
    {
      CombatShip first;
      CombatShip second;
      for (std::uint32_t i = 0; i < TICKS_PER_SECOND / 2; ++i)
      {
        const Body there = BodyOf(second.flight.position, false, true);
        StepShipFlight(first, {}, {}, std::span(&there, 1));
        const Body here = BodyOf(first.flight.position, false, true);
        const XMFLOAT2 before = second.flight.position;
        StepShipFlight(second, {}, {}, std::span(&here, 1));
        Assert::IsTrue(DistanceBetween(before, second.flight.position) < 1.0F); // Nobody jumps.
      }
      Assert::AreEqual(2.0F * SHIP_UNITS, DistanceBetween(first.flight.position, second.flight.position), 0.5F);
    }

    TEST_METHOD(ATowedCourierStaysOutOfTheStation)
    {
      const std::vector<Rock> solids = BuildSolids({});
      Courier courier{.state = CourierState::Towed, .position = {OUTPOST_PLACE.x + 160.0F, OUTPOST_PLACE.y}};
      for (int step = 0; step < 3142; ++step) // Once around, close to the hull.
      {
        const float angle = static_cast<float>(step) * 0.002F;
        Tow(courier, {OUTPOST_PLACE.x + std::cos(angle + 0.6F) * 110.0F, OUTPOST_PLACE.y + std::sin(angle + 0.6F) * 110.0F}, solids);
        Assert::IsTrue(RoomAt(courier.position, solids) + SHIP_UNITS - COURIER_RADIUS_UNITS > -2.0F);
      }
    }

    TEST_METHOD(TheWayAroundAHullLeadsPastIt)
    {
      const XMFLOAT2 behind{OUTPOST_PLACE.x - 200.0F, OUTPOST_PLACE.y - 200.0F};
      XMFLOAT2 here{200.0F, 200.0F};
      for (int i = 0; i < 900 && DistanceBetween(here, behind) > 2.0F; ++i)
      {
        const XMFLOAT2 next = NextAroundHulls(here, behind);
        const float distance = DistanceBetween(here, next);
        here = {here.x + (next.x - here.x) / distance, here.y + (next.y - here.y) / distance};
        Assert::IsTrue(RoomAt(here, BuildSolids({})) > -8.0F);
      }
      Assert::IsTrue(DistanceBetween(here, behind) <= 2.0F);
      Assert::AreEqual(700.0F, NextAroundHulls({300.0F, 300.0F}, {700.0F, 300.0F}).x, 0.0F); // Nothing in between.
    }
  };

} // namespace GameCommonTests
