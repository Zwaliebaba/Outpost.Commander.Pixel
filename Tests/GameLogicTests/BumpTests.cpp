#include "pch.h"

#include "Battle.h"
#include "Pilot.h"
#include "Prediction.h"
#include "Solids.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace DirectX;

namespace GameLogicTests
{

  namespace
  {

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;
    using Commands = std::array<BattleCommand, MAX_COMMANDERS>;

    BattleCommand FlyTo(const XMFLOAT2& _place)
    {
      return {.input = {.thrust = true}, .aimPosition = _place};
    }

    XMFLOAT2 PlaceOf(const Battle& _battle, std::size_t _index)
    {
      return _battle.Snapshot(_index).ship.flight.position;
    }

    /// Two commanders who have the evening behind them. They start beside each other, in front of the station.
    std::unique_ptr<Battle> Together()
    {
      auto battle = std::make_unique<Battle>();
      for (std::size_t i = 0; i < 2; ++i)
      {
        static_cast<void>(battle->Join());
        battle->Introduce(i, {}, {}, StoryAfterTheEvening());
      }
      return battle;
    }

  } // namespace

  TEST_CLASS(BumpTests)
  {
  public:
    TEST_METHOD(EverybodyStartsWhereNothingIsInTheWay)
    {
      Battle battle;
      for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
      {
        Assert::IsTrue(battle.Join().has_value());
      }
      for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
      {
        for (const Rock& solid : BuildSolids(BuildRockField()))
        {
          Assert::IsTrue(DistanceBetween(PlaceOf(battle, i), solid.position) > solid.radiusUnits + CombatShip::RADIUS_UNITS);
        }
        for (std::size_t other = 0; other < i; ++other)
        {
          Assert::IsTrue(DistanceBetween(PlaceOf(battle, i), PlaceOf(battle, other)) > 2.0F * CombatShip::RADIUS_UNITS);
        }
      }
    }

    TEST_METHOD(ACommanderStopsAtAnotherAndThePictureKnowsItBefore)
    {
      const auto battle = Together();
      const std::vector<Rock> rocks = BuildRockField();
      const std::vector<Rock> solids = BuildSolids(rocks);
      // The second one waits outside the dock, and the first flies straight at it.
      const XMFLOAT2 away{160.0F, 160.0F};
      for (std::uint32_t i = 0; i < 4 * SECOND; ++i)
      {
        const bool isThere = DistanceBetween(PlaceOf(*battle, 1), away) < 20.0F;
        battle->Step(Commands{BattleCommand{}, isThere ? BattleCommand{} : FlyTo(away)});
      }
      const XMFLOAT2 waiting = PlaceOf(*battle, 1);
      bool hasTouched = false;
      for (std::uint32_t i = 0; i < 3 * SECOND; ++i)
      {
        BattleSnapshot picture = battle->Snapshot(0);
        const BattleCommand command = FlyTo(PlaceOf(*battle, 1));
        PlayOn(picture, std::span(&command, 1), rocks, solids);
        battle->Step(Commands{command});
        const XMFLOAT2 here = PlaceOf(*battle, 0);
        Assert::IsTrue(DistanceBetween(picture.ship.flight.position, here) < 0.01F);
        const float distance = DistanceBetween(here, PlaceOf(*battle, 1));
        Assert::IsTrue(distance > 2.0F * CombatShip::RADIUS_UNITS - 1.0F);
        hasTouched = hasTouched || distance < 2.0F * CombatShip::RADIUS_UNITS + 1.0F;
      }
      Assert::IsTrue(hasTouched);
      // Nobody can push somebody else into a rock or a fight.
      Assert::IsTrue(DistanceBetween(PlaceOf(*battle, 1), waiting) < 0.1F);
    }

    TEST_METHOD(AParkedShipKeepsNobodyOutOfTheDock)
    {
      // The first one lies in the middle of the dock and never goes inside. The second comes from the front, straight at it.
      const auto battle = Together();
      std::uint32_t ticks = 0;
      for (; ticks < 10 * SECOND && !battle->Snapshot(1).isDocked; ++ticks)
      {
        const bool isThere = DistanceBetween(PlaceOf(*battle, 1), DOCK_PLACE) < 20.0F;
        battle->Step(Commands{BattleCommand{}, isThere ? BattleCommand{.input = {}, .work = true} : FlyTo(DOCK_PLACE)});
      }
      Assert::IsTrue(battle->Snapshot(1).isDocked);
      Assert::IsFalse(battle->Snapshot(0).isDocked);
      Assert::IsTrue(DistanceBetween(PlaceOf(*battle, 0), DOCK_PLACE) < DOCK_RADIUS_UNITS); // Pushed aside, and not away.
    }

    TEST_METHOD(WhoGoesInsideIsNotPushedOut)
    {
      const auto battle = Together();
      for (std::uint32_t i = 0; i < 5 * SECOND && !battle->Snapshot(0).isDocked; ++i)
      {
        battle->Step(Commands{BattleCommand{.input = {}, .work = true}, FlyTo(PlaceOf(*battle, 0))});
      }
      Assert::IsTrue(battle->Snapshot(0).isDocked);
    }

    TEST_METHOD(ARaiderComesAroundTheStation)
    {
      const std::vector<Rock> solids = BuildSolids(BuildRockField());
      const RaiderSenses senses{.isTargetSeen = true, .targetPosition = DOCK_PLACE};
      for (const RaiderKind kind : {RaiderKind::Ram, RaiderKind::Lurker})
      {
        Raider raider(kind, {OUTPOST_PLACE.x - 190.0F, OUTPOST_PLACE.y - 170.0F}); // Straight behind it.
        raider.Rouse(DOCK_PLACE);
        std::uint32_t ticks = 0;
        for (; ticks < 12 * SECOND && !raider.IsAttacking(); ++ticks)
        {
          static_cast<void>(raider.Step(senses, solids, true));
          for (const Rock& solid : solids)
          {
            Assert::IsTrue(DistanceBetween(raider.Ship().position, solid.position) > solid.radiusUnits + Raider::RADIUS_UNITS - 2.0F);
          }
        }
        Assert::IsTrue(raider.IsAttacking());
      }
    }

    TEST_METHOD(TwoRaidersInOnePlaceDriftApart)
    {
      Raider first(RaiderKind::Ram, {0.0F, 0.0F});
      Raider second(RaiderKind::Lurker, {2.0F, 0.0F});
      for (std::uint32_t i = 0; i < SECOND / 2; ++i)
      {
        const Body there{.position = second.Ship().position, .radiusUnits = Raider::RADIUS_UNITS};
        first.MakeRoom(std::span(&there, 1), {});
        const Body here{.position = first.Ship().position, .radiusUnits = Raider::RADIUS_UNITS};
        second.MakeRoom(std::span(&here, 1), {});
      }
      Assert::AreEqual(2.0F * Raider::RADIUS_UNITS, DistanceBetween(first.Ship().position, second.Ship().position), 0.1F);
    }
  };

} // namespace GameLogicTests
