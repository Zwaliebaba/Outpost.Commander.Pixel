#include "pch.h"

#include "Battle.h"
#include "Courier.h"
#include "Parallel.h"
#include "Pilot.h"
#include "Solids.h"
#include "StoryRun.h"
#include "TrailPlayer.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace DirectX;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    using WhenStopped = TrailPlayer::WhenStopped;

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;
    constexpr XMFLOAT2 FAR_FROM_HOME{200.0F, -700.0F};

    Story StoryOfTheCourier(Trail _trail)
    {
      Story story = StoryAfterTheEvening();
      story.trail = _trail;
      return story;
    }

    constexpr FindSet SCANNER_ONLY = FindSet::FromBits(0b1);

    FindSet WithHeatStore()
    {
      FindSet fitted = SCANNER_ONLY;
      fitted.Add(FindKind::HeatStore);
      return fitted;
    }

    struct Journey
    {
      bool wasNoticed = false;
      bool isOver = false;
      bool wasStopped = false;
      bool wasLetGo = false;
      bool hasLeft = false;
      int lossCount = 0;
    };

    /// From the question until the courier is on its way to Earth, and out of sight.
    Journey Travel(std::uint32_t _seed, WhenStopped _whenStopped, FindSet _fitted = SCANNER_ONLY)
    {
      constexpr std::uint32_t MOST_SECONDS = 600;
      static const std::vector<Rock> ROCKS = BuildSolids(BuildRockField());
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), {}, {.stored = {}, .fitted = _fitted}, StoryOfTheCourier(Trail::ListRead));
      TrailPlayer player(_seed, WarrenWay::Left, TrailPlayer::Habit::Fights, _whenStopped);
      Journey journey;
      bool wasPod = false;
      for (std::uint32_t i = 0; i < MOST_SECONDS * SECOND && !journey.isOver; ++i)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        const bool isTowed = state.courier.state == CourierState::Towed;
        journey.wasStopped = journey.wasStopped || (isTowed && std::ranges::contains(state.contacts, ContactState::Seen, &Contact::state));
        const auto hasNoticed = [](const Contact& _contact) { return _contact.noticeFraction >= 1.0F; };
        journey.wasNoticed = journey.wasNoticed || (isTowed && std::ranges::any_of(state.contacts, hasNoticed));
        journey.wasLetGo = journey.wasLetGo || (state.story.trail == Trail::CourierTowed && state.courier.state == CourierState::Adrift);
        journey.hasLeft = journey.hasLeft || state.courier.state == CourierState::Leaving;
        journey.lossCount += state.ship.isPod && !wasPod ? 1 : 0;
        wasPod = state.ship.isPod;
        journey.isOver = state.story.trail == Trail::CourierSent && state.courier.state == CourierState::Nowhere;
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{player.Decide(state, ROCKS)});
      }
      return journey;
    }

    /// One ship and its story, without anybody else.
    struct Alone
    {
      StoryRun run;
      CombatShip ship;

      explicit Alone(Trail _trail)
      {
        run.Continue(StoryOfTheCourier(_trail));
        ship.flight.position = DRIFTING_WRECK_PLACES[0];
      }

      void Hold(float _seconds, bool _isHolding = true)
      {
        const BattleCommand command{.input = {}, .aimPosition = {}, .work = _isHolding};
        const auto count = static_cast<std::uint32_t>(std::lround(_seconds / TICK_SECONDS));
        for (std::uint32_t i = 0; i < count; ++i)
        {
          run.Step(ship, command, false, true);
          run.StepCourier(ship, {});
        }
      }

      void PressAgain(float _seconds)
      {
        Hold(TICK_SECONDS, false);
        Hold(_seconds);
      }

      [[nodiscard]] Trail Where() const
      {
        return run.Known().trail;
      }

      [[nodiscard]] CourierState State() const
      {
        return run.SeenCourier().state;
      }
    };

  } // namespace

  TEST_CLASS(CourierTests)
  {
  public:
    TEST_METHOD(EverybodySendsTheCourierToEarthWhicheverAnswerTheyGive)
    {
      constexpr std::uint32_t COUNT = 12;
      int lossCount = 0;
      for (const WhenStopped answer : {WhenStopped::PullsOn, WhenStopped::LetsGo})
      {
        for (const Journey& journey : PlayAll(COUNT, [&](std::uint32_t _i) { return Travel(_i, answer); }))
        {
          Assert::IsTrue(journey.isOver && journey.wasStopped && journey.wasNoticed && journey.hasLeft);
          Assert::IsTrue(journey.wasLetGo == (answer == WhenStopped::LetsGo) || journey.lossCount > 0);
          lossCount += journey.lossCount;
        }
      }
      Assert::IsTrue(lossCount <= 5, std::to_wstring(lossCount).c_str());
    }

    TEST_METHOD(WithTheHeatStoreTheCourierPassesUnseen)
    {
      constexpr std::uint32_t COUNT = 12;
      for (const Journey& journey : PlayAll(COUNT, [](std::uint32_t _i) { return Travel(_i, WhenStopped::PullsOn, WithHeatStore()); }))
      {
        Assert::IsTrue(journey.isOver && journey.wasStopped && !journey.wasNoticed && journey.lossCount == 0);
      }
    }

    TEST_METHOD(TowingMakesTheShipWarmButNeverHot)
    {
      const auto towWith = [](FindSet _fitted, bool _isThrusting)
      {
        CombatShip ship;
        ship.fitted = _fitted;
        ship.isTowing = true;
        const BattleCommand command{.input = {.thrust = _isThrusting}, .aimPosition = {1000.0F, 0.0F}};
        for (std::uint32_t i = 0; i < 10 * SECOND; ++i)
        {
          StepShipFlight(ship, command, {});
        }
        return ship;
      };
      Assert::IsTrue(towWith({}, true).ShownHeat() == HeatState::Warm);
      Assert::AreEqual(CombatShip::SEEN_WARM_UNITS, towWith({}, true).SeenFromUnits());
      Assert::AreEqual(CombatShip::SEEN_COLD_UNITS, towWith(WithHeatStore(), true).SeenFromUnits());
      Assert::AreEqual(0.0F, towWith({}, false).heat); // Only the engine makes it.
    }

    TEST_METHOD(EachThingWantsTheKeyPressedAgain)
    {
      Alone alone(Trail::ListRead);
      alone.Hold(5.0F);
      Assert::IsTrue(alone.Where() == Trail::LetterFound); // And the letter stays on the screen.
      alone.PressAgain(0.5F);
      Assert::IsTrue(alone.Where() == Trail::LetterFound && alone.State() == CourierState::Adrift);
      alone.Hold(5.0F);
      Assert::IsTrue(alone.Where() == Trail::CourierTowed && alone.State() == CourierState::Towed && alone.ship.isTowing);
      alone.PressAgain(TICK_SECONDS);
      Assert::IsTrue(alone.State() == CourierState::Adrift && !alone.ship.isTowing);
      alone.Hold(5.0F);
      Assert::IsTrue(alone.State() == CourierState::Adrift); // It does not go on again by itself.
    }

    TEST_METHOD(InTheOtherWrecksIsNothing)
    {
      for (const std::size_t other : {std::size_t{1}, std::size_t{2}})
      {
        Alone alone(Trail::ListRead);
        alone.ship.flight.position = DRIFTING_WRECK_PLACES[other];
        alone.Hold(5.0F);
        Assert::IsTrue(alone.Where() == Trail::ListRead);
      }
    }

    TEST_METHOD(NobodyFindsTheCourierBeforeTheListIsRead)
    {
      Alone alone(Trail::KeyAboard);
      alone.Hold(5.0F);
      Assert::IsTrue(alone.Where() == Trail::KeyAboard);
    }

    TEST_METHOD(ItFollowsOnTheCableAndWaitsWhereItWasLetGo)
    {
      Alone alone(Trail::LetterFound);
      alone.Hold(2.0F);
      alone.ship.flight.position = FAR_FROM_HOME;
      alone.Hold(1.0F, false);
      const XMFLOAT2 place = alone.run.SeenCourier().position;
      Assert::AreEqual(CABLE_UNITS, std::hypot(place.x - FAR_FROM_HOME.x, place.y - FAR_FROM_HOME.y), 1.0F);
      alone.run.LetGo(); // A lost ship does this too.
      alone.ship.flight.position = DOCK_PLACE;
      alone.Hold(2.0F, false);
      Assert::IsTrue(alone.State() == CourierState::Adrift && alone.run.SeenCourier().position.x == place.x);
      alone.PressAgain(2.0F); // Home without it: in goes only the ship.
      Assert::IsTrue(alone.run.IsDocked() && alone.Where() == Trail::CourierTowed);
    }

    TEST_METHOD(AtHomeTheKeyGoesInsideWithTheCourier)
    {
      Alone alone(Trail::LetterFound);
      alone.Hold(2.0F);
      alone.ship.flight.position = DOCK_PLACE;
      alone.Hold(0.5F, false);
      alone.PressAgain(2.0F);
      Assert::IsTrue(alone.run.IsDocked() && alone.Where() == Trail::CourierHome && alone.State() == CourierState::Nowhere);
    }

    TEST_METHOD(AfterARestartItLiesWhereItWasFound)
    {
      const Alone alone(Trail::CourierTowed);
      Assert::IsTrue(alone.State() == CourierState::Adrift);
      Assert::AreEqual(DRIFTING_WRECK_PLACES[0].y, alone.run.SeenCourier().position.y, 0.0F);
      for (const Trail after : {Trail::CourierHome, Trail::CourierSent})
      {
        Assert::IsTrue(Alone(after).State() == CourierState::Nowhere);
      }
    }

    TEST_METHOD(NoRockHidesTheWrecks)
    {
      const auto isInTheWay = [](const Rock& _rock)
      { return std::hypot(_rock.position.x - WRECKS_PLACE.x, _rock.position.y - WRECKS_PLACE.y) < WRECKS_CLEAR_UNITS; };
      Assert::IsTrue(std::ranges::none_of(BuildRockField(), isInTheWay));
    }

    TEST_METHOD(TheCableMakesAShipSlow)
    {
      const auto speedOf = [](bool _isTowing)
      {
        CombatShip ship;
        ship.isTowing = _isTowing;
        const BattleCommand command{.input = {.thrust = true}, .aimPosition = {1000.0F, 0.0F}};
        for (std::uint32_t i = 0; i < 5 * SECOND; ++i)
        {
          StepShipFlight(ship, command, {});
        }
        return std::hypot(ship.flight.velocity.x, ship.flight.velocity.y);
      };
      Assert::IsTrue(speedOf(true) < 0.5F * speedOf(false) && speedOf(true) > 0.3F * speedOf(false));
    }
  };

} // namespace GameLogicTests
