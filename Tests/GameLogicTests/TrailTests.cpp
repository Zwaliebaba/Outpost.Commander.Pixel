#include "pch.h"

#include "Battle.h"
#include "Newcomer.h"
#include "Parallel.h"
#include "Pilot.h"
#include "Solids.h"
#include "StoryRun.h"
#include "TrailPlayer.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    using Habit = TrailPlayer::Habit;

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;
    constexpr Belongings SCANNER_HOME{.stored = {}, .fitted = FindSet::FromBits(0b1)};

    /// The first evening is over, and one Raider is destroyed.
    Story StoryOfTheTrail(Trail _trail)
    {
      Story story = StoryAfterTheEvening();
      story.raiderCount = 1;
      story.trail = _trail;
      return story;
    }

    struct Journey
    {
      bool isOver = false;
      int runnerCount = 0; // How many Raiders ran for home before the story went on.
      int lossCount = 0;
      std::ptrdiff_t destroyedCount = 0; // Before the story went on.
      bool hasHeatStore = false;
    };

    Journey Travel(std::uint32_t _seed, WarrenWay _way, Habit _habit, Trail _until, std::uint8_t _level = 1)
    {
      constexpr std::uint32_t MOST_SECONDS = 600;
      static const std::vector<Rock> ROCKS = BuildSolids(BuildRockField());
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), ProgressAt(_level, 0.5F), SCANNER_HOME, StoryOfTheTrail(Trail::None));
      TrailPlayer player(_seed, _way, _habit);
      Journey journey;
      bool wasRunning = false;
      bool wasPod = false;
      std::ptrdiff_t destroyedBefore = 0;
      for (std::uint32_t i = 0; i < MOST_SECONDS * SECOND && !journey.isOver; ++i)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        const bool isRunning = state.story.trail == Trail::None && std::ranges::any_of(state.contacts, &Contact::isRunningHome);
        journey.runnerCount += isRunning && !wasRunning ? 1 : 0;
        wasRunning = isRunning;
        journey.lossCount += state.ship.isPod && !wasPod ? 1 : 0;
        wasPod = state.ship.isPod;
        const auto destroyed = std::ranges::count(state.contacts, ContactState::Destroyed, &Contact::state);
        journey.destroyedCount += state.story.trail == Trail::None ? std::max<std::ptrdiff_t>(destroyed - destroyedBefore, 0) : 0;
        destroyedBefore = destroyed;
        journey.isOver = state.story.trail >= _until;
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{player.Decide(state, ROCKS)});
      }
      const Find box = battle.Snapshot(0).finds[static_cast<std::size_t>(FindKind::HeatStore)];
      journey.hasHeatStore = box.state == FindState::Stored;
      return journey;
    }

  } // namespace

  TEST_CLASS(TrailTests)
  {
  public:
    TEST_METHOD(MostPeopleLetTheFirstRaiderGetAway)
    {
      constexpr std::uint32_t COUNT = 60;
      const std::vector<Journey> journeys =
        PlayAll(COUNT, [](std::uint32_t _i) { return Travel(_i, WarrenWay::Left, Habit::Fights, Trail::RaiderGotAway); });
      Assert::IsTrue(std::ranges::all_of(journeys, &Journey::isOver));
      const auto atOnce = std::ranges::count_if(journeys, [](const Journey& _journey) { return _journey.runnerCount <= 1; });
      Logger::WriteMessage(std::format("{} of {} with the first one\n", atOnce, COUNT).c_str());
      Assert::IsTrue(static_cast<std::uint32_t>(atOnce) * 100 >= 80 * COUNT, std::to_wstring(atOnce).c_str());
    }

    TEST_METHOD(EverybodyBringsTheKeyHomeWhicheverWayTheyChoose)
    {
      constexpr std::uint32_t COUNT = 10;
      int lossCount = 0;
      for (const WarrenWay way : {WarrenWay::Left, WarrenWay::Right})
      {
        for (const Habit habit : {Habit::Fights, Habit::Slips})
        {
          const std::vector<Journey> journeys = PlayAll(COUNT, [&](std::uint32_t _i) { return Travel(_i, way, habit, Trail::ListRead); });
          for (const Journey& journey : journeys)
          {
            Assert::IsTrue(journey.isOver && journey.hasHeatStore);
            lossCount += journey.lossCount;
          }
        }
      }
      Assert::IsTrue(lossCount <= 6, std::to_wstring(lossCount).c_str());
    }

    TEST_METHOD(WhenBothOfThePatrolAreDestroyedTwoMoreCome)
    {
      // One ship alone never gets that far: the second one leads it to the Warren. Four of them can.
      constexpr std::uint32_t COUNT = 24;
      enum class End : std::uint8_t
      {
        LedToTheWarren,
        MetTwoMore,
        MetNobody
      };
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      const auto play = [&](std::uint32_t _seed)
      {
        Battle battle;
        std::deque<Newcomer> hunters; // Nobody has to move to make room for the next.
        for (std::uint32_t i = 0; i < MAX_COMMANDERS; ++i)
        {
          battle.Introduce(battle.Join().value_or(0), ProgressAt(5, 0.5F), SCANNER_HOME, StoryOfTheTrail(Trail::None));
          hunters.emplace_back(static_cast<std::uint32_t>(MAX_COMMANDERS * _seed + i), 0.3F, true);
        }
        const auto destroyedCount = [&]
        { return std::ranges::count(battle.Snapshot(0).contacts, ContactState::Destroyed, &Contact::state); };
        const auto isTracking = [&] { return battle.Snapshot(0).story.trail == Trail::None; };
        for (std::uint32_t i = 0; i < 60 * SECOND && destroyedCount() < 2 && isTracking(); ++i)
        {
          std::array<BattleCommand, MAX_COMMANDERS> commands{};
          for (std::size_t who = 0; who < MAX_COMMANDERS; ++who)
          {
            commands[who] = hunters[who].Decide(battle.Snapshot(who), rocks);
          }
          battle.Step(commands);
        }
        if (!isTracking() || destroyedCount() < 2)
        {
          return End::LedToTheWarren;
        }
        for (std::uint32_t i = 0; i < 20 * SECOND; ++i)
        {
          battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{});
        }
        return destroyedCount() == 0 ? End::MetTwoMore : End::MetNobody;
      };
      const std::vector<End> ends = PlayAll(COUNT, play);
      Assert::IsTrue(std::ranges::contains(ends, End::MetTwoMore) && !std::ranges::contains(ends, End::MetNobody));
    }

    TEST_METHOD(AFriendWhoKnowsTheWayShowsIt)
    {
      Battle battle;
      for (const Trail trail : {Trail::None, Trail::WarrenSeen})
      {
        battle.Introduce(battle.Join().value_or(0), {}, SCANNER_HOME, StoryOfTheTrail(trail));
      }
      battle.Step(
        std::array<BattleCommand, MAX_COMMANDERS>{BattleCommand{.input = {.thrust = true}, .aimPosition = {}}}); // Any key starts it.
      battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{});
      Assert::IsTrue(battle.Snapshot(0).story.trail == Trail::RaiderGotAway && battle.Snapshot(1).story.trail == Trail::WarrenSeen);
    }

    TEST_METHOD(WhoeverFindsTheWarrenAloneNeedsNobodyToFollow)
    {
      StoryRun run;
      run.Continue(StoryOfTheTrail(Trail::None));
      CombatShip ship;
      ship.flight.position = WarrenPlace(0.0F, -WARREN_SEEN_UNITS + 1.0F);
      run.Step(ship, {}, false, false);
      Assert::IsTrue(run.Known().trail == Trail::None); // Without a find at home it is only a heap of rocks.
      run.Step(ship, {}, false, true);
      Assert::IsTrue(run.Known().trail == Trail::WarrenSeen);
    }

    TEST_METHOD(ALostShipDoesNotLoseTheKey)
    {
      StoryRun run;
      run.Continue(StoryOfTheTrail(Trail::WarrenSeen));
      CombatShip ship;
      ship.flight.position = KEY_PLACE;
      const BattleCommand hold{.input = {}, .aimPosition = {}, .work = true};
      for (std::uint32_t i = 0; i < SECOND; ++i)
      {
        run.Step(ship, hold, false, true);
      }
      Assert::IsTrue(run.Known().trail == Trail::WarrenSeen && run.WorkFraction() > 0.0F);
      for (std::uint32_t i = 0; i < SECOND; ++i)
      {
        run.Step(ship, hold, false, true);
      }
      Assert::IsTrue(run.Known().trail == Trail::KeyAboard);
      run.BeginRound();
      Assert::IsTrue(run.Known().trail == Trail::KeyAboard);
    }
  };

} // namespace GameLogicTests
