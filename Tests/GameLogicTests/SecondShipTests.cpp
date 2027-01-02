#include "pch.h"

#include "Battle.h"
#include "Parallel.h"
#include "Pilot.h"
#include "SalvageRun.h"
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

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;
    constexpr std::array<bool, RAM_SECTION_COUNT> WHOLE{true, true, true, true};

    Story StoryOfTheShip(const SecondShip& _ship)
    {
      Story story = StoryAfterTheEvening();
      story.trail = Trail::CourierSent;
      story.secondShip = _ship;
      return story;
    }

    SecondShip WholeShip(OwnShip _flown)
    {
      return {.isLookedAt = true, .isDone = WHOLE, .hasChosen = true, .flown = _flown};
    }

    struct Journey
    {
      SecondShip ship;
      int lossCount = 0;
      float seconds = 0.0F;
    };

    /// From the evening when the wreck stands in the hangar until somebody flies out in it: before the key, or for some after the courier.
    Journey Repair(std::uint32_t _seed)
    {
      constexpr std::uint32_t MOST_SECONDS = 900;
      static const std::vector<Rock> ROCKS = BuildSolids(BuildRockField());
      Battle battle;
      Story story = StoryOfTheShip({});
      story.trail = _seed % 8 < 6 ? Trail::WallSeen : Trail::CourierSent;
      battle.Introduce(battle.Join().value_or(0), {}, {.stored = {}, .fitted = FindSet::FromBits(0b1)}, story);
      TrailPlayer player(_seed, _seed % 2 == 0 ? WarrenWay::Left : WarrenWay::Right, TrailPlayer::Habit::Fights,
                         TrailPlayer::WhenStopped::LetsGo, _seed % 4 < 2 ? OwnShip::RamWithShield : OwnShip::RamWithCallSign);
      Journey journey;
      bool wasPod = false;
      for (std::uint32_t i = 0; i < MOST_SECONDS * SECOND; ++i)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        journey.ship = state.story.secondShip;
        journey.seconds = static_cast<float>(i) * TICK_SECONDS;
        journey.lossCount += state.ship.isPod && !wasPod ? 1 : 0;
        wasPod = state.ship.isPod;
        if (state.ship.kind != OwnShip::Wren && !state.isDocked)
        {
          return journey;
        }
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{player.Decide(state, ROCKS)});
      }
      return journey;
    }

    /// One commander who flies where the test wants.
    struct Flight
    {
      Battle battle;
      std::vector<Rock> rocks = BuildSolids(BuildRockField());
      BattleSnapshot state;

      explicit Flight(const SecondShip& _ship, const Belongings& _belongings = {.stored = {}, .fitted = FindSet::FromBits(0b1)})
      {
        battle.Introduce(battle.Join().value_or(0), {}, _belongings, StoryOfTheShip(_ship));
        state = battle.Snapshot(0);
      }

      void Step(const BattleCommand& _command)
      {
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{_command});
        state = battle.Snapshot(0);
      }

      /// Goes to the nearest Raider, and stays beside it. Returns how long it was seen, in seconds.
      float StayBesideARaider(float _seconds, bool _isAttacking)
      {
        Newcomer hand(1, 0.9F, true);
        float seenSeconds = 0.0F;
        for (int i = 0; i < static_cast<int>(_seconds * static_cast<float>(SECOND)); ++i)
        {
          const auto raider = std::ranges::find(state.contacts, ContactState::Seen, &Contact::state);
          const bool isThere = raider != state.contacts.end();
          const XMFLOAT2 place = isThere ? raider->position : FAR_PATROL_PLACE;
          BattleCommand command;
          hand.Fly(command, state.ship.flight, place, DistanceBetween(place, state.ship.flight.position) < 110.0F, rocks);
          command.aimPosition = place;
          command.fire = _isAttacking && isThere;
          command.targetIndex = isThere ? static_cast<std::uint8_t>(raider - state.contacts.begin()) : NO_TARGET;
          Step(command);
          seenSeconds += isThere ? TICK_SECONDS : 0.0F;
        }
        return seenSeconds;
      }
    };

    /// One ship in front of the ice, or in the hangar.
    struct Alone
    {
      StoryRun run;
      CombatShip ship;

      explicit Alone(const SecondShip& _ship)
      {
        run.Continue(StoryOfTheShip(_ship));
        ship.flight.position = ICE_PLACE;
      }

      void Hold(float _seconds, const StoryCommand& _deed = {})
      {
        for (int i = 0; i < static_cast<int>(_seconds * static_cast<float>(SECOND)); ++i)
        {
          run.Step(ship, {.input = {}, .aimPosition = {}, .work = true, .story = _deed}, false, true);
        }
      }

      const SecondShip& Ram() const
      {
        return run.Known().secondShip;
      }
    };

  } // namespace

  TEST_CLASS(SecondShipTests)
  {
  public:
    TEST_METHOD(EverybodyRepairsTheShipAndFliesIt)
    {
      // Of 200 players one never came to an end: a clumsy pilot between two rocks. The others took four to eight minutes.
      constexpr std::uint32_t COUNT = 16;
      int lossCount = 0;
      std::uint32_t doneCount = 0;
      for (const Journey& journey : PlayAll(COUNT, [](std::uint32_t _i) { return Repair(_i); }))
      {
        doneCount += journey.ship.IsWhole() && journey.ship.hasChosen ? 1 : 0;
        Assert::IsTrue(journey.seconds > 180.0F, std::to_wstring(journey.seconds).c_str());
        lossCount += journey.lossCount;
      }
      Assert::IsTrue(doneCount + 1 >= COUNT, std::to_wstring(doneCount).c_str());
      Assert::IsTrue(lossCount < 2 * static_cast<int>(COUNT), std::to_wstring(lossCount).c_str());
    }

    TEST_METHOD(TheIceIsCutOnceAndSurvivesALostShip)
    {
      Alone unseen({});
      unseen.Hold(5.0F);
      Assert::IsFalse(unseen.Ram().isIceAboard); // Nobody knows yet what it is for.
      Alone alone({.isLookedAt = true});
      alone.Hold(2.5F);
      Assert::IsTrue(!alone.Ram().isIceAboard && alone.run.WorkFraction() > 0.7F);
      alone.Hold(1.0F);
      Assert::IsTrue(alone.Ram().isIceAboard && !alone.Ram().Has(RamSection::Fuel));
      alone.run.LetGo();
      alone.run.BeginRound();
      Assert::IsTrue(alone.Ram().isIceAboard);
      alone.ship.flight.position = DOCK_PLACE;
      alone.Hold(2.0F);
      Assert::IsTrue(alone.run.IsDocked() && alone.Ram().Has(RamSection::Fuel) && !alone.Ram().isIceAboard);
      Assert::IsFalse(alone.Ram().NeedsIce());
    }

    TEST_METHOD(OnlyAWholeShipFliesAndItWaitsForTheChoice)
    {
      Alone alone({.isLookedAt = true, .isDone = {true, true, true, false}});
      alone.ship.flight.position = DOCK_PLACE;
      alone.Hold(2.0F);
      Assert::IsTrue(alone.run.IsDocked());
      const StoryCommand fly{.action = StoryAction::Fly, .ship = OwnShip::RamWithCallSign};
      alone.Hold(0.1F, fly);
      Assert::IsTrue(alone.Ram().flown == OwnShip::Wren && !alone.Ram().hasChosen);
      alone.run.Finish(RamSection::Eyes);
      alone.Hold(0.1F, {.action = StoryAction::Fly, .ship = OwnShip::Wren});
      Assert::IsFalse(alone.Ram().hasChosen);
      alone.Hold(0.1F, fly);
      Assert::IsTrue(alone.Ram().flown == OwnShip::RamWithCallSign && alone.Ram().hasChosen);
      alone.Hold(0.1F, {.action = StoryAction::Fly, .ship = OwnShip::Wren}); // Any time again.
      Assert::IsTrue(alone.Ram().flown == OwnShip::Wren && alone.Ram().hasChosen && IsPossible(alone.run.Known()));
    }

    TEST_METHOD(PartsGoStraightInWhenTheyComeHome)
    {
      Flight flight({.isLookedAt = true}, {.stored = {}, .fitted = {}, .parts = {{5, 3, 0}}});
      for (std::uint32_t i = 0; i < 2 * SECOND && !flight.state.isDocked; ++i)
      {
        flight.Step({.input = {}, .aimPosition = {}, .work = true});
      }
      flight.Step({});
      const SecondShip& ram = flight.state.story.secondShip;
      Assert::IsTrue(ram.Has(RamSection::Cooling) && !ram.Has(RamSection::Engine) && !ram.Has(RamSection::Eyes));
      Assert::IsTrue(flight.state.storedParts == Parts{{1, 3, 0}}); // Three of four do nothing yet, and wait.
    }

    TEST_METHOD(TheCallSignFoolsRaidersUntilTheyAreShot)
    {
      Flight wren(WholeShip(OwnShip::Wren));
      static_cast<void>(wren.StayBesideARaider(20.0F, false));
      Assert::IsTrue(wren.state.ship.sinceHurtSeconds < 20.0F);

      Flight ram(WholeShip(OwnShip::RamWithCallSign));
      constexpr float LONG_SECONDS = 40.0F;
      Assert::IsTrue(ram.StayBesideARaider(LONG_SECONDS, false) > 15.0F);
      Assert::IsTrue(ram.state.ship.kind == OwnShip::RamWithCallSign && ram.state.ship.HullFraction() == 1.0F);
      Assert::IsTrue(std::ranges::none_of(ram.state.contacts, &Contact::isSeeingYou));
      Assert::IsTrue(std::ranges::any_of(ram.state.contacts, &Contact::isFooled));
      static_cast<void>(ram.StayBesideARaider(15.0F, true));
      Assert::IsTrue(ram.state.ship.HullFraction() < 1.0F || ram.state.ship.isPod);
    }

    TEST_METHOD(ALostRamLeavesTheFindsOfTheWrenAtHome)
    {
      SalvageRun run({.stored = {}, .fitted = FindSet::FromBits(0b1)});
      CombatShip ram;
      ram.kind = OwnShip::RamWithShield;
      run.Load(ram);
      Assert::IsTrue(ram.fitted.IsEmpty());
      run.LoseShip({500.0F, 500.0F}, ram.fitted);
      CombatShip wren;
      run.Load(wren);
      Assert::IsTrue(wren.fitted == FindSet::FromBits(0b1));
      run.LoseShip({500.0F, 500.0F}, wren.fitted);
      run.Load(wren);
      Assert::IsTrue(wren.fitted.IsEmpty() && run.Finds()[0].state == FindState::Floating);
    }

    TEST_METHOD(RaidersCarryPartsOnlyForWhoeverNeedsThem)
    {
      const auto cargoOf = [](const SecondShip& _ship)
      {
        Flight flight(_ship);
        static_cast<void>(flight.StayBesideARaider(20.0F, false));
        return std::ranges::any_of(flight.state.contacts, [](const Contact& _contact) { return !_contact.cargo.IsEmpty(); });
      };
      Assert::IsFalse(cargoOf({}));
      Assert::IsTrue(cargoOf({.isLookedAt = true}));
      Assert::IsFalse(cargoOf(WholeShip(OwnShip::Wren)));
    }
  };

} // namespace GameLogicTests
