#include "pch.h"

#include "CombatShip.h"
#include "Obstacles.h"
#include "RockField.h"
#include "Warren.h"

using namespace DirectX;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  TEST_CLASS(RockFieldTests)
  {
  public:
    TEST_METHOD(ClientAndServerBuildTheSameRocks)
    {
      const std::vector<Rock> first = BuildRockField();
      const std::vector<Rock> second = BuildRockField();
      Assert::IsTrue(first.size() > 200 && first.size() < 260);
      Assert::AreEqual(first.size(), second.size());
      Assert::AreEqual(first.back().position.x, second.back().position.x);
      Assert::AreEqual(first.back().position.y, second.back().position.y);
    }

    TEST_METHOD(OneRockIsIceAndAShipCanReachIt)
    {
      const std::vector<Rock> rocks = BuildRockField();
      Assert::IsTrue(std::ranges::count(rocks, true, &Rock::isIce) == 1);
      const Rock& ice = *std::ranges::find(rocks, true, &Rock::isIce);
      Assert::IsTrue(ice.position.x == ICE_PLACE.x && ice.radiusUnits + CombatShip::RADIUS_UNITS < ICE_REACH_UNITS);
    }

    TEST_METHOD(RocksToHideBehindStayWhereRaidersKeepTo)
    {
      const std::vector<Rock> rocks = BuildRockField();
      constexpr std::array<XMFLOAT2, 3> POSTS{{{360.0F, -240.0F}, {-190.0F, 330.0F}, {-420.0F, -300.0F}}};
      for (const XMFLOAT2& post : POSTS)
      {
        const auto isCover = [&](const Rock& _rock)
        { return _rock.radiusUnits > 15.0F && std::hypot(_rock.position.x - post.x, _rock.position.y - post.y) < 170.0F; };
        Assert::IsTrue(std::ranges::count_if(rocks, isCover) >= 2);
      }
    }

    TEST_METHOD(BothWaysIntoTheWarrenAreFreeAndThereIsNoOther)
    {
      const std::vector<Rock> rocks = BuildRockField();
      const auto roomAt = [&](const XMFLOAT2& _place)
      {
        float room = WARREN_UNITS;
        for (const Rock& rock : rocks)
        {
          room = std::min(room, std::hypot(rock.position.x - _place.x, rock.position.y - _place.y) - rock.radiusUnits);
        }
        return room;
      };
      for (std::size_t way = 0; way < WARREN_WAY_COUNT; ++way)
      {
        for (std::size_t i = 0; i + 1 < WARREN_WAYS[way].size(); ++i)
        {
          constexpr int STEPS = 20;
          for (int step = 0; step <= STEPS; ++step)
          {
            const float part = static_cast<float>(step) / static_cast<float>(STEPS);
            const XMFLOAT2& from = WARREN_WAYS[way][i];
            const XMFLOAT2& to = WARREN_WAYS[way][i + 1];
            const XMFLOAT2 here{std::lerp(from.x, to.x, part), std::lerp(from.y, to.y, part)};
            Assert::IsTrue(roomAt(here) >= WARREN_WAY_UNITS[way] - 1.0F, std::to_wstring(roomAt(here)).c_str());
          }
        }
      }
      // Whoever flies straight at the key from home or from the sides meets rock, and is not inside it afterwards.
      for (const XMFLOAT2& start : {WarrenPlace(0.0F, -360.0F), WarrenPlace(360.0F, 130.0F), WarrenPlace(0.0F, 400.0F)})
      {
        XMFLOAT2 here = start;
        for (int i = 0; i < 2000; ++i)
        {
          const float distance = std::hypot(KEY_PLACE.x - here.x, KEY_PLACE.y - here.y);
          ShipState ship;
          ship.position = {here.x + (KEY_PLACE.x - here.x) / distance, here.y + (KEY_PLACE.y - here.y) / distance};
          PushOutOfRocks(ship, here, CombatShip::RADIUS_UNITS, rocks);
          here = ship.position;
        }
        Assert::IsTrue(WarrenPartAt(here) != WarrenPart::Hoard);
      }
    }

    TEST_METHOD(TheWayIntoTheWarrenGoesThroughItsMouth)
    {
      for (const WarrenWay way : {WarrenWay::Left, WarrenWay::Right})
      {
        const auto& places = WARREN_WAYS[static_cast<std::size_t>(way)];
        Assert::IsTrue(WarrenPartAt(places[1]) == (way == WarrenWay::Left ? WarrenPart::LeftWay : WarrenPart::RightWay));
        const XMFLOAT2 next = NextOnWay(places[1], {0.0F, 0.0F}); // Home.
        Assert::IsTrue(std::hypot(next.x - places[0].x, next.y - places[0].y) < 1.0F);
      }
      Assert::IsTrue(WarrenPartAt(KEY_PLACE) == WarrenPart::Hoard && WarrenPartAt({0.0F, 0.0F}) == WarrenPart::Outside);
      const XMFLOAT2 straight = NextOnWay({0.0F, 0.0F}, {900.0F, -700.0F}); // Nothing in between.
      Assert::AreEqual(900.0F, straight.x);
    }
  };

} // namespace GameCommonTests
