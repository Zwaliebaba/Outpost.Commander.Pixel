#include "pch.h"

#include "EveningPlayer.h"
#include "Solids.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;

    constexpr std::uint32_t TicksOf(float _seconds) noexcept
    {
      return static_cast<std::uint32_t>(_seconds * static_cast<float>(SECOND)) + 1;
    }

    void LearnClues(Story& _story)
    {
      for (std::size_t i = 0; i < THING_COUNT; ++i)
      {
        _story.Learn(static_cast<Word>(i));
      }
    }

    /// The story of somebody who has given the caller away.
    Story StoryAfterGiving(CallerState _receiver)
    {
      Story story;
      story.power = Power::Full;
      story.caller = _receiver;
      story.raiderCount = MOST_RAIDERS;
      story.lineCount = 1;
      LearnClues(story);
      story.Learn(Word::Caller);
      story.Learn(Word::FirstLine);
      return story;
    }

    /// One commander who plays by hand.
    class SoloStory
    {
    public:
      explicit SoloStory(const Story& _story = {}, const Belongings& _belongings = {})
      {
        m_battle.Introduce(m_battle.Join().value_or(0), {}, _belongings, _story);
      }

      void Step(const BattleCommand& _command)
      {
        m_battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{_command});
      }
      void Do(StoryAction _action, Person _person = {}, Word _word = {})
      {
        Step({.input = {}, .aimPosition = {}, .story = {.action = _action, .person = _person, .word = _word}});
      }
      void Hold(float _seconds, const BattleCommand& _command)
      {
        for (std::uint32_t tick = 0; tick < TicksOf(_seconds); ++tick)
        {
          Step(_command);
        }
      }
      [[nodiscard]] BattleSnapshot Snapshot() const
      {
        return m_battle.Snapshot(0);
      }
      [[nodiscard]] Story Story() const
      {
        return Snapshot().story;
      }
      /// Lets somebody play until something is true, or until time is up.
      template <typename PlayerT, typename Fn> bool PlayUntil(PlayerT& _player, std::uint32_t _seconds, Fn _isDone)
      {
        for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
        {
          const BattleSnapshot state = Snapshot();
          if (_isDone(state))
          {
            return true;
          }
          Step(_player.Decide(state, m_rocks));
        }
        return false;
      }
      [[nodiscard]] std::span<const Rock> Rocks() const noexcept
      {
        return m_rocks;
      }

    private:
      Battle m_battle;
      std::vector<Rock> m_rocks = BuildSolids(BuildRockField());
    };

    constexpr BattleCommand HOLD_F{.input = {}, .aimPosition = {}, .work = true};

    bool IsDocked(const BattleSnapshot& _state)
    {
      return _state.isDocked;
    }
    /// Everything from the wreck is home and the scanner is on the ship, so all three Raiders are at their posts.
    constexpr Belongings SCANNER_ON{.stored = FindSet::FromBits(0b111110), .fitted = FindSet::FromBits(0b1)};

    bool HasCaller(const BattleSnapshot& _state)
    {
      return _state.story.caller == CallerState::Aboard;
    }

  } // namespace

  TEST_CLASS(StoryRunTests)
  {
  public:
    TEST_METHOD(SomebodyWhoPlaysForTheFirstTimeGetsThroughTheWholeEvening)
    {
      constexpr std::uint32_t EVENING_COUNT = 20;
      constexpr std::uint32_t LIMIT_SECONDS = 300;
      std::uint32_t doneCount = 0;
      int lossCount = 0;
      std::wstring report;
      for (std::uint32_t i = 0; i < EVENING_COUNT; ++i)
      {
        SoloStory game;
        EveningPlayer player(i);
        StoryStep last = StoryStep::Arrive;
        bool wasLost = false;
        const auto isDone = [&](const BattleSnapshot& _s)
        {
          const StoryStep step = StepOf(_s.story);
          Assert::IsTrue(step == last || static_cast<int>(step) == static_cast<int>(last) + 1); // No step is skipped, and none comes back.
          last = step;
          lossCount += _s.ship.isPod && !wasLost ? 1 : 0;
          wasLost = _s.ship.isPod;
          const bool isAlone = std::ranges::all_of(_s.contacts, [](const Contact& _c) { return _c.state == ContactState::Unknown; });
          Assert::IsTrue(step >= StoryStep::FirstRaider || (isAlone && !_s.isSeen && _s.marks.empty())); // One thing at a time.
          Assert::IsTrue(step == StoryStep::Open ||
                         std::ranges::all_of(_s.finds, [](const Find& _f) { return _f.state == FindState::Unknown; }));
          Assert::IsTrue(!_s.isDocked || step == StoryStep::SeeBeds || step == StoryStep::ComeHome);
          Assert::IsTrue(_s.piles.empty() && _s.story.caller == CallerState::Nowhere);
          Assert::IsTrue(std::ranges::count_if(_s.contacts, [](const Contact& _c) { return _c.state != ContactState::Unknown; }) <= 1);
          return step == StoryStep::Open;
        };
        doneCount += game.PlayUntil(player, LIMIT_SECONDS, isDone) ? 1U : 0U;
        Assert::IsTrue(IsPossible(game.Story()));
        report += std::to_wstring(static_cast<int>(game.Snapshot().elapsedSeconds)) + L" ";
      }
      report += L"lost " + std::to_wstring(lossCount);
      Logger::WriteMessage(report.c_str());
      Assert::IsTrue(doneCount == EVENING_COUNT && lossCount * 10 <= static_cast<int>(EVENING_COUNT), report.c_str());
    }

    TEST_METHOD(WhoeverOnlyPressesAttackAndTurnsToItDestroysTheFirstRaider)
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      SoloStory game(story);
      bool isComing = false;
      for (std::uint32_t i = 0; i < 90 * SECOND && StepOf(game.Story()) == StoryStep::FirstRaider; ++i)
      {
        const BattleSnapshot state = game.Snapshot();
        Assert::IsFalse(state.ship.isPod);
        isComing = isComing || state.contacts[0].state == ContactState::Seen;
        Assert::IsTrue(isComing || i < 15 * SECOND); // Nobody has to look for it.
        BattleCommand command{.input = {}, .aimPosition = {}, .fire = true};
        command.targetIndex = 0;
        command.aimPosition = state.contacts[0].position;
        game.Step(command);
      }
      Assert::IsTrue(StepOf(game.Story()) == StoryStep::ComeHome);
    }

    TEST_METHOD(SomebodySlowStillStopsTheFirstVolley)
    {
      // Stefan pressed E 2.1 seconds after the Raider began to aim. This one needs 3, and misses once before it aims at all.
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      SoloStory game(story);
      float aimingSeconds = 0.0F;
      bool hasMissed = false;
      bool isStopped = false;
      for (std::uint32_t i = 0; i < 60 * SECOND && !isStopped; ++i)
      {
        const BattleSnapshot state = game.Snapshot();
        const Contact& raider = state.contacts[0];
        Assert::IsTrue(state.ship.shield >= state.ship.FullShield() - 0.01F); // Nothing has hit it yet.
        aimingSeconds = raider.castFraction > 0.0F ? aimingSeconds + TICK_SECONDS : 0.0F;
        const bool isMiss = !hasMissed && raider.state == ContactState::Seen && raider.castFraction <= 0.0F;
        BattleCommand command{.input = {}, .aimPosition = raider.position, .fire = true};
        command.targetIndex = 0;
        command.pressedAbility = isMiss || aimingSeconds > 3.0F ? Ability::Jam : Ability::None;
        game.Step(command);
        hasMissed = hasMissed || (isMiss && game.Snapshot().ship.abilities.jamSeconds > 0.0F);
        isStopped = aimingSeconds > 3.0F && game.Snapshot().contacts[0].isOpen;
      }
      Assert::IsTrue(hasMissed && isStopped);
    }

    TEST_METHOD(TheFirstRaiderAtTheWreckIsNoStrongerThanTheCommander)
    {
      SoloStory game;
      EveningPlayer player(2);
      Assert::IsTrue(game.PlayUntil(player, 300, [](const BattleSnapshot& _s) { return StepOf(_s.story) == StoryStep::Open; }));
      Newcomer pilot(4, 0.4F, false);
      const auto isSecondSeen = [&] { return game.Snapshot().contacts[1].state == ContactState::Seen; };
      for (std::uint32_t i = 0; i < 90 * SECOND && !isSecondSeen(); ++i)
      {
        const ShipState ship = game.Snapshot().ship.flight;
        const bool isThere = DistanceBetween(ship.position, FIND_PLACES[0]) < 20.0F;
        BattleCommand command;
        pilot.Fly(command, ship, FIND_PLACES[0], isThere, game.Rocks());
        command.work = isThere;
        game.Step(command);
      }
      const BattleSnapshot state = game.Snapshot();
      Assert::IsTrue(isSecondSeen() && state.ship.holdCount == 1);
      Assert::AreEqual(state.ship.progress.level, state.contacts[1].level);
    }

    TEST_METHOD(ABeginnerWhoJoinsACommanderOfLevelFourHasAnEveningOfTheirOwn)
    {
      // Before this was looked after, the Raiders that waited for the other one came first, and a beginner lost about two ships.
      constexpr std::uint32_t PLAYER_COUNT = 12;
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      int lossCount = 0;
      for (std::uint32_t seed = 0; seed < PLAYER_COUNT; ++seed)
      {
        Battle battle;
        Story done = StoryAfterTheEvening();
        done.trail = Trail::CourierSent;
        done.secondShip.isLookedAt = true;
        const std::size_t other = battle.Join().value_or(0);
        battle.Introduce(other, ProgressAt(4, 0.5F), Wearing({FindKind::Scanner}), done);
        // Half of them are in the station, and the others fight. Then somebody begins, and the other one does nothing any more.
        Newcomer fighter(seed + 500, 0.5F, true);
        for (std::uint32_t tick = 0; tick < (seed % 2 == 0 ? 5 : 90) * SECOND; ++tick)
        {
          std::array<BattleCommand, MAX_COMMANDERS> commands{};
          commands[other] = seed % 2 == 0 ? HOLD_F : fighter.Decide(battle.Snapshot(other), rocks);
          battle.Step(commands);
        }
        const std::size_t beginner = battle.Join().value_or(0);
        battle.Introduce(beginner, {});
        EveningPlayer player(seed);
        bool wasPod = false;
        bool isDone = false;
        for (std::uint32_t tick = 0; tick < 240 * SECOND && !isDone; ++tick)
        {
          const BattleSnapshot state = battle.Snapshot(beginner);
          isDone = StepOf(state.story) == StoryStep::Open;
          lossCount += state.ship.isPod && !wasPod ? 1 : 0;
          wasPod = state.ship.isPod;
          std::array<BattleCommand, MAX_COMMANDERS> commands{};
          commands[beginner] = player.Decide(state, rocks);
          battle.Step(commands);
        }
        Assert::IsTrue(isDone, std::to_wstring(seed).c_str());
      }
      Assert::IsTrue(lossCount <= 2, std::to_wstring(lossCount).c_str());
    }

    TEST_METHOD(ALostShipDoesNotEndTheFirstFight)
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      SoloStory game(story);
      const BattleCommand idle{.input = {}, .aimPosition = {100.0F, 0.0F}};
      game.Hold(6.0F, {.input = {.thrust = true}, .aimPosition = {400.0F, -400.0F}}); // At the dock the crew repairs faster than it shoots.
      bool isLost = false;
      for (int i = 0; i < 240 && !isLost; ++i)
      {
        game.Hold(1.0F, idle);
        isLost = game.Snapshot().ship.isPod;
      }
      Assert::IsTrue(isLost && StepOf(game.Story()) == StoryStep::FirstRaider);
      EveningPlayer player(2);
      Assert::IsTrue(game.PlayUntil(player, 120, [](const BattleSnapshot& _s) { return StepOf(_s.story) == StoryStep::Open; }));
    }

    TEST_METHOD(SomebodyWhoPlaysOnBringsInesAndMarrowWhatTheyWant)
    {
      constexpr std::uint32_t PLAYER_COUNT = 8;
      constexpr std::uint32_t LIMIT_SECONDS = 1200;
      std::uint32_t doneCount = 0;
      std::wstring report;
      for (std::uint32_t i = 0; i < PLAYER_COUNT; ++i)
      {
        const CallerState receiver = i % 2 == 0 ? CallerState::WithSuri : CallerState::WithRenn;
        SoloStory game(StoryAfterGiving(receiver));
        EveningPlayer player(i, i % 2 == 0 ? Person::Suri : Person::Renn);
        std::uint32_t ticks = 0;
        std::uint32_t firstTicks = 0;
        int lossCount = 0;
        int roundCount = 0;
        bool wasPod = false;
        Outcome before = Outcome::Waiting;
        const auto isDone = [&](const BattleSnapshot& _s)
        {
          ++ticks;
          lossCount += _s.ship.isPod && !wasPod ? 1 : 0;
          wasPod = _s.ship.isPod;
          roundCount += _s.outcome != before && _s.outcome == Outcome::Won ? 1 : 0;
          before = _s.outcome;
          const bool hasStill = _s.story.Knows(Word::Still);
          firstTicks = firstTicks == 0 && (hasStill || _s.story.isCallerShared) ? ticks : firstTicks;
          return hasStill && _s.story.isCallerShared;
        };
        doneCount += game.PlayUntil(player, LIMIT_SECONDS, isDone) ? 1U : 0U;
        Assert::IsTrue(IsPossible(game.Story()));
        report += std::to_wstring(firstTicks / SECOND) + L"/" + std::to_wstring(ticks / SECOND) + L"s, won " + std::to_wstring(roundCount) +
                  L", lost " + std::to_wstring(lossCount) + L"; ";
      }
      Logger::WriteMessage(report.c_str());
      Assert::IsTrue(doneCount == PLAYER_COUNT, report.c_str());
    }

    TEST_METHOD(ANewCommanderArrivesAtADarkStationAndStartsIt)
    {
      SoloStory game;
      const float arrivalUnits = DistanceBetween(game.Snapshot().ship.flight.position, DOCK_PLACE);
      Assert::IsTrue(arrivalUnits > 300.0F && arrivalUnits < 600.0F);
      EveningPlayer player(3);
      Assert::IsTrue(game.PlayUntil(player, 40, [](const BattleSnapshot& _s) { return _s.story.power == Power::Emergency; }));
      game.Hold(3.0F, HOLD_F); // In red light there is nothing to see inside.
      Assert::IsFalse(game.Snapshot().isDocked);
      // Whoever was here before starts at the dock.
      Story known;
      known.power = Power::Full;
      Assert::AreEqual(0.0F, DistanceBetween(SoloStory(known).Snapshot().ship.flight.position, DOCK_PLACE), 0.01F);
    }

    TEST_METHOD(TheBreakerFromTheWreckBringsTheLightBack)
    {
      Story dark;
      dark.power = Power::Emergency;
      SoloStory game(dark);
      EveningPlayer player(3);
      const auto isTaken = [](const BattleSnapshot& _s) { return _s.story.power == Power::BreakerAboard; };
      Assert::IsTrue(game.PlayUntil(player, 60, isTaken));
      // It takes no room, calls nobody, and is still there with the next ship.
      Assert::IsTrue(game.Snapshot().ship.holdCount == 0);
      Assert::IsTrue(std::ranges::all_of(game.Snapshot().contacts, [](const Contact& _c) { return _c.state == ContactState::Unknown; }));
      SoloStory next(game.Story());
      Assert::IsTrue(next.PlayUntil(player, 10, IsDocked));
      Assert::IsTrue(next.Story().power == Power::Full && StepOf(next.Story()) == StoryStep::SeeBeds);
      next.Do(StoryAction::GoOn);
      Assert::IsTrue(!next.Snapshot().isDocked && StepOf(next.Story()) == StoryStep::FirstRaider);
      next.Do(StoryAction::GoOn); // Outside there is nothing to see like that.
      Assert::IsTrue(StepOf(next.Story()) == StoryStep::FirstRaider);
    }

    TEST_METHOD(WithoutLightTheWreckKeepsItsFindsAndNobodyComes)
    {
      const auto reachesForScanner = [](const Story& _story, const Belongings& _belongings = {})
      {
        SoloStory game(_story, _belongings);
        Newcomer pilot(4, 0.4F, false);
        for (std::uint32_t i = 0; i < 40 * SECOND; ++i)
        {
          const ShipState ship = game.Snapshot().ship.flight;
          const bool isThere = DistanceBetween(ship.position, FIND_PLACES[0]) < 20.0F;
          BattleCommand command;
          pilot.Fly(command, ship, FIND_PLACES[0], isThere, game.Rocks());
          command.work = isThere;
          game.Step(command);
        }
        return game.Snapshot();
      };
      const auto isAlone = [](const BattleSnapshot& _state)
      { return std::ranges::all_of(_state.contacts, [](const Contact& _c) { return _c.state == ContactState::Unknown; }); };
      Story story;
      for (const Power power : {Power::Emergency, Power::BreakerAboard})
      {
        story.power = power;
        const BattleSnapshot state = reachesForScanner(story);
        Assert::IsTrue(state.ship.holdCount == 0 && state.finds[0].state == FindState::Unknown && isAlone(state));
        // Somebody who owns everything from an earlier story starts over in peace as well.
        Assert::IsTrue(isAlone(reachesForScanner(story, {.stored = FindSet::FromBits(0b111111), .fitted = {}})));
      }
      story.power = Power::Full;
      Assert::IsTrue(reachesForScanner(story).ship.holdCount == 0); // Forty beds come first.
      story.Learn(Word::MadeBeds);
      story.raiderCount = 1;
      Assert::IsTrue(reachesForScanner(story).ship.holdCount == 0); // And what Commander Halden wrote.
      story.hasReadLog = true;
      Assert::IsTrue(reachesForScanner(story).finds[0].state != FindState::Unknown);
    }

    TEST_METHOD(TheBreakerLiesFreeAndOutOfReachOfEveryFind)
    {
      for (const DirectX::XMFLOAT2& find : FIND_PLACES)
      {
        Assert::IsTrue(DistanceBetween(find, BREAKER_PLACE) > 2.0F * WORK_REACH_UNITS);
      }
      for (const Rock& rock : BuildRockField())
      {
        Assert::IsTrue(DistanceBetween(rock.position, BREAKER_PLACE) > rock.radiusUnits + WORK_REACH_UNITS);
      }
    }

    TEST_METHOD(InTheStationTheControlsDoNothingAndLeavingGivesThemBack)
    {
      Story known;
      known.power = Power::Full;
      SoloStory game(known);
      game.Hold(1.0F, HOLD_F);
      Assert::IsTrue(game.Snapshot().isDocked);
      const DirectX::XMFLOAT2 place = game.Snapshot().ship.flight.position;
      const BattleCommand fly{.input = {.thrust = true}, .aimPosition = {1000.0F, 0.0F}, .burst = true};
      game.Hold(1.0F, fly);
      Assert::AreEqual(0.0F, DistanceBetween(place, game.Snapshot().ship.flight.position), 0.01F);
      game.Do(StoryAction::Leave);
      Assert::IsFalse(game.Snapshot().isDocked);
      game.Hold(1.0F, fly);
      Assert::IsTrue(DistanceBetween(place, game.Snapshot().ship.flight.position) > 30.0F);
    }

    TEST_METHOD(OnlyWhatIsKnownCanBeAskedAndOnlyThere)
    {
      Story known;
      known.power = Power::Full;
      SoloStory game(known);
      game.Do(StoryAction::Look, {}, Word::MadeBeds); // Not in the station yet.
      Assert::IsTrue(game.Story() == known);
      game.Hold(1.0F, HOLD_F);
      game.Do(StoryAction::Ask, Person::Ines, Word::MadeBeds); // Nobody has seen them.
      game.Do(StoryAction::Look, {}, Word::Caller);            // That is not a thing in a room.
      game.Do(StoryAction::Give, Person::Suri);                // There is nothing to give.
      Assert::IsTrue(game.Story() == known);
      game.Do(StoryAction::Look, {}, Word::MadeBeds);
      game.Do(StoryAction::Ask, Person::Ines, Word::MadeBeds);
      Assert::IsTrue(game.Story().HasAsked(Person::Ines, Word::MadeBeds));
      Assert::IsFalse(game.Story().HasAsked(Person::Renn, Word::MadeBeds));
    }

    TEST_METHOD(TheCallerOnBoardIsNeverLost)
    {
      Story taken;
      taken.power = Power::Full;
      taken.raiderCount = MOST_RAIDERS;
      taken.caller = CallerState::Aboard;
      taken.Learn(Word::Caller);
      SoloStory game(taken);
      EveningPlayer player(5);
      // Somebody who lies still in the open until the ship is lost, or for two minutes.
      game.Hold(120.0F, {.input = {}, .aimPosition = {}, .restart = false});
      Assert::IsTrue(HasCaller(game.Snapshot()));
      // Only Suri and Renn know what to do with it.
      Assert::IsTrue(game.PlayUntil(player, 120, IsDocked));
      Assert::IsTrue(StepOf(game.Story()) == StoryStep::GiveCaller);
      game.Do(StoryAction::Give, Person::Ines);
      Assert::IsTrue(HasCaller(game.Snapshot()));
      game.Do(StoryAction::Give, Person::Renn);
      Assert::IsTrue(game.Story().caller == CallerState::WithRenn);
      game.Do(StoryAction::Give, Person::Suri); // There is only one.
      Assert::IsTrue(game.Story().caller == CallerState::WithRenn);
      Assert::IsTrue(game.Story().lineCount == 1 && IsPossible(game.Story()));
    }

    TEST_METHOD(SuriHearsALineWhenTheShipLiesColdAndStillNearARaiderThatFeelsAlone)
    {
      for (const CallerState receiver : {CallerState::WithSuri, CallerState::WithRenn})
      {
        SoloStory game(StoryAfterGiving(receiver), SCANNER_ON);
        game.Step(HOLD_F);                                           // The first key starts the fight.
        constexpr DirectX::XMFLOAT2 LISTENING_PLACE{140.0F, -60.0F}; // Near the dock, and in reach of what the camp says.
        Newcomer pilot(4, 0.4F, false);
        for (std::uint32_t i = 0; i < 40 * SECOND && game.Story().lineCount < 2; ++i)
        {
          const ShipState& ship = game.Snapshot().ship.flight;
          BattleCommand command;
          pilot.Fly(command, ship, LISTENING_PLACE, DistanceBetween(ship.position, LISTENING_PLACE) < 25.0F, game.Rocks());
          game.Step(command);
        }
        Assert::AreEqual(receiver == CallerState::WithSuri ? 2 : 1, static_cast<int>(game.Story().lineCount));
      }
    }

    TEST_METHOD(OnlyTheRaiderThatRennCallsComes)
    {
      SoloStory game(StoryAfterGiving(CallerState::WithRenn), SCANNER_ON);
      game.Step(HOLD_F);
      // At the dock, with the nose to the first Lurker, so the scanner shows where it hides.
      BattleCommand command{.input = {}, .aimPosition = {-320.0F, 260.0F}};
      command.targetIndex = 0;
      game.Hold(15.0F, command); // Until everybody has found a rock to hide behind.
      const ContactState found = game.Snapshot().contacts[0].state;
      Assert::IsTrue(found == ContactState::Seen || found == ContactState::Trace, std::to_wstring(static_cast<int>(found)).c_str());
      command.callsRaider = true;
      game.Step(command);
      const BattleSnapshot called = game.Snapshot();
      Assert::IsTrue(called.callSeconds > CALL_AGAIN_SECONDS - 1.0F);
      command.callsRaider = false;
      float nearest = 1000.0F;
      float nearestOther = 1000.0F;
      for (int i = 0; i < 25; ++i)
      {
        game.Hold(1.0F, command);
        nearest = std::min(nearest, DistanceBetween(game.Snapshot().contacts[0].position, called.ship.flight.position));
        nearestOther = std::min(nearestOther, DistanceBetween(game.Snapshot().contacts[2].position, called.ship.flight.position));
      }
      Assert::IsTrue(nearest < 150.0F, std::to_wstring(nearest).c_str());
      Assert::IsTrue(nearestOther > 250.0F, std::to_wstring(nearestOther).c_str()); // It goes from rock to rock, and stays where it was.
    }

    TEST_METHOD(AfterTheLastRaiderNewOnesComeWhileTheShipIsInside)
    {
      Story story = StoryAfterTheEvening();
      story.trail = Trail::CourierSent; // Before that, two fly their rounds and show the way.
      SoloStory game(story);
      SalvagePilot pilot{FindKind::Scanner, FindKind::Radiator, FindKind::Afterburner}; // All three Raiders come.
      Assert::IsTrue(game.PlayUntil(pilot, 420, [](const BattleSnapshot& _s) { return _s.outcome == Outcome::Won; }));
      Assert::IsTrue(game.Snapshot().piles.empty() && game.Story().caller == CallerState::Nowhere); // Nobody has a use for those yet.
      game.Do(StoryAction::Leave);
      const Belongings owned = BelongingsIn(game.Snapshot().finds);
      Newcomer homing(2, 0.4F, false);
      for (std::uint32_t i = 0; i < 60 * SECOND && !game.Snapshot().isDocked; ++i)
      {
        const ShipState ship = game.Snapshot().ship.flight;
        BattleCommand command;
        command.work = DistanceBetween(ship.position, DOCK_PLACE) < 20.0F;
        homing.Fly(command, ship, DOCK_PLACE, command.work, game.Rocks());
        game.Step(command);
      }
      game.Step({});
      Assert::IsTrue(game.Snapshot().isDocked && game.Snapshot().outcome == Outcome::Fighting);
      Assert::IsTrue(BelongingsIn(game.Snapshot().finds) == owned);
    }

    TEST_METHOD(TheRegionNeverStaysEmptyForWhoeverGoesHome)
    {
      // Everything is home, so all three stand at their posts, and only the station brings the next three.
      constexpr Belongings ALL{.stored = FindSet::FromBits(0xFF), .fitted = {}};
      Story story = StoryAfterTheEvening();
      story.trail = Trail::CourierSent; // Before that, two fly their rounds and show the way.
      SoloStory game(story, ALL);
      const auto isWon = [](const BattleSnapshot& _s) { return _s.outcome == Outcome::Won; };
      for (int round = 0; round < 2; ++round)
      {
        Pilot pilot;
        Assert::IsTrue(game.PlayUntil(pilot, 400, isWon), std::to_wstring(round).c_str());
        game.Hold(5.0F, {.input = {}, .aimPosition = {}, .restart = true});
        Assert::IsTrue(isWon(game.Snapshot())); // Nobody comes while somebody looks, and no key calls them.
        EveningPlayer homing(3);
        Assert::IsTrue(game.PlayUntil(homing, 90, IsDocked));
        game.Step({});
        game.Do(StoryAction::Leave);
        Assert::IsTrue(game.Snapshot().outcome == Outcome::Fighting);
      }
    }

    TEST_METHOD(ACallerThatFloatsAwayCanBeLeftAgain)
    {
      StoryRun run;
      run.LeaveCaller({10.0F, 20.0F});
      run.LeaveCaller({500.0F, 500.0F}); // There is only one caller.
      Assert::AreEqual(20.0F, run.CallerPlace().y);
      run.BeginRound();
      Assert::IsTrue(run.Known().caller == CallerState::Nowhere);
      run.LeaveCaller({30.0F, 40.0F});
      Assert::IsTrue(run.Known().caller == CallerState::Floating);
      for (int i = 0; i < 5; ++i)
      {
        run.DestroyRaider();
      }
      Assert::IsTrue(run.Known().raiderCount == MOST_RAIDERS);
    }

    TEST_METHOD(SuriHearsEachRaiderOnceInARoundAndOnlyWithTheCaller)
    {
      constexpr float NEAR_UNITS = 200.0F;
      constexpr float FAR_UNITS = 500.0F;
      constexpr float AWAY_UNITS = 5000.0F;
      const auto listen = [](StoryRun& _run, std::size_t _raider, float _seconds)
      {
        std::array<float, RAIDER_COUNT> distances{AWAY_UNITS, AWAY_UNITS, AWAY_UNITS};
        distances[_raider] = NEAR_UNITS;
        for (std::uint32_t tick = 0; tick < TicksOf(_seconds); ++tick)
        {
          _run.Listen(distances, true);
        }
      };
      StoryRun run;
      run.Continue(StoryAfterGiving(CallerState::WithSuri));
      listen(run, 1, 2.5F);
      Assert::IsTrue(run.Heard() == Hearing::Listening && run.ListenFraction() > 0.7F);
      run.Listen(std::array{AWAY_UNITS, NEAR_UNITS}, false); // It has to go on without a break.
      Assert::IsTrue(run.Heard() == Hearing::Disturbed);
      run.Listen(std::array{AWAY_UNITS, FAR_UNITS}, true);
      Assert::IsTrue(run.Heard() == Hearing::Far);
      listen(run, 1, 2.5F);
      Assert::AreEqual(1, static_cast<int>(run.Known().lineCount));
      listen(run, 1, 20.0F);
      Assert::AreEqual(2, static_cast<int>(run.Known().lineCount));
      listen(run, 2, 20.0F);
      Assert::AreEqual(3, static_cast<int>(run.Known().lineCount));
      for (int i = 0; i < 10; ++i)
      {
        run.BeginRound();
        listen(run, 0, 4.0F);
      }
      Assert::IsTrue(run.Known().lineCount == LINE_COUNT && IsPossible(run.Known()));
      run.Continue(StoryAfterGiving(CallerState::WithRenn));
      listen(run, 0, 20.0F);
      Assert::AreEqual(1, static_cast<int>(run.Known().lineCount));
    }
  };

} // namespace GameLogicTests
