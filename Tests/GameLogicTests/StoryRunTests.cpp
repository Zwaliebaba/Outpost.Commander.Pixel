#include "pch.h"

#include "EveningPlayer.h"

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
      story.raiderCount = RAIDERS_BEFORE_CALLER;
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
      std::vector<Rock> m_rocks = BuildRockField();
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
      constexpr std::uint32_t LIMIT_SECONDS = 480;
      std::uint32_t doneCount = 0;
      std::wstring report;
      for (std::uint32_t i = 0; i < EVENING_COUNT; ++i)
      {
        SoloStory game;
        EveningPlayer player(i, i % 2 == 0 ? Person::Suri : Person::Renn, i % 4 >= 2);
        const auto isDone = [](const BattleSnapshot& _s)
        {
          const bool isPeaceful = std::ranges::none_of(_s.finds, [](const Find& _f) { return _f.state >= FindState::Carried; });
          const bool hasLight = _s.story.power == Power::Full;
          Assert::IsTrue(hasLight || (isPeaceful && _s.story.words == 0 && !_s.isSeen)); // One thing at a time.
          Assert::IsTrue(!_s.story.IsGiven() || ClueCount(_s.story) == THING_COUNT);
          Assert::IsTrue(!_s.story.Knows(Word::Coils) || _s.story.IsGiven());
          Assert::IsTrue(!isPeaceful || (!_s.isSeen && _s.marks.empty()) || _s.story.raiderCount > 0);
          Assert::IsTrue(_s.story.caller == CallerState::Nowhere || _s.story.raiderCount == RAIDERS_BEFORE_CALLER);
          return !_s.isDocked && _s.story.power == Power::Full && _s.story.lineCount > 0 &&
                 std::ranges::all_of(_s.story.asked, [](std::uint8_t _asked) { return (_asked & 63) == 63; });
        };
        doneCount += game.PlayUntil(player, LIMIT_SECONDS, isDone) ? 1U : 0U;
        Assert::IsTrue(IsPossible(game.Story()));
        report += std::to_wstring(static_cast<int>(game.Snapshot().elapsedSeconds)) + L" ";
      }
      Logger::WriteMessage(report.c_str());
      Assert::IsTrue(doneCount * 10 >= EVENING_COUNT * 9, report.c_str());
    }

    TEST_METHOD(SomebodyWhoPlaysOnBringsInesAndMarrowWhatTheyWant)
    {
      constexpr std::uint32_t PLAYER_COUNT = 8;
      constexpr std::uint32_t LIMIT_SECONDS = 1200;
      std::uint32_t doneCount = 0;
      std::wstring report;
      for (std::uint32_t i = 0; i < PLAYER_COUNT; ++i)
      {
        SoloStory game;
        EveningPlayer player(i, i % 2 == 0 ? Person::Suri : Person::Renn);
        std::uint32_t ticks = 0;
        std::uint32_t firstTicks = 0;
        int lossCount = 0;
        int roundCount = 0;
        Outcome before = Outcome::Waiting;
        const auto isDone = [&](const BattleSnapshot& _s)
        {
          ++ticks;
          lossCount += _s.outcome != before && _s.outcome == Outcome::Lost ? 1 : 0;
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
      EveningPlayer player(3, Person::Suri);
      Assert::IsTrue(game.PlayUntil(player, 40,
                                    [](const BattleSnapshot& _s)
                                    {
                                      Assert::IsTrue(!_s.isSeen && _s.marks.empty());
                                      Assert::AreEqual(_s.isDocked, _s.story.power == Power::Emergency);
                                      return _s.isDocked;
                                    }));
      // Whoever was here before starts at the dock.
      Story known;
      known.power = Power::Full;
      Assert::AreEqual(0.0F, DistanceBetween(SoloStory(known).Snapshot().ship.flight.position, DOCK_PLACE), 0.01F);
    }

    TEST_METHOD(TheBreakerFromTheWreckBringsTheLightBack)
    {
      SoloStory game;
      EveningPlayer player(3, Person::Suri);
      Assert::IsTrue(game.PlayUntil(player, 40, IsDocked));
      game.Do(StoryAction::Look, {}, Word::MadeBeds); // It is dark in there.
      game.Do(StoryAction::Repair);                   // With what?
      Assert::IsTrue(game.Story().words == 0 && game.Story().power == Power::Emergency);
      game.Do(StoryAction::Look, {}, Word::Fire); // In red light soot is only a dark wall.
      Assert::IsTrue(game.Story().words == 0);
      const auto isTaken = [](const BattleSnapshot& _s) { return _s.story.power == Power::BreakerAboard; };
      Assert::IsTrue(game.PlayUntil(player, 60, isTaken));
      // It takes no room, calls nobody, and is still there with the next ship.
      Assert::IsTrue(game.Snapshot().ship.holdCount == 0);
      Assert::IsTrue(std::ranges::all_of(game.Snapshot().contacts, [](const Contact& _c) { return _c.state == ContactState::Unknown; }));
      SoloStory next(game.Story());
      Assert::AreEqual(0.0F, DistanceBetween(next.Snapshot().ship.flight.position, DOCK_PLACE), 0.01F);
      Assert::IsTrue(next.PlayUntil(player, 10, IsDocked));
      Assert::IsTrue(isTaken(next.Snapshot()));
      next.Do(StoryAction::Repair);
      next.Do(StoryAction::Look, {}, Word::MadeBeds);
      Assert::IsTrue(next.Story().power == Power::Full && next.Story().Knows(Word::MadeBeds));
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
        Assert::IsTrue(state.ship.holdCount == 0 && state.finds[0].state == FindState::Floating && isAlone(state));
        // Somebody who owns everything from an earlier story starts over in peace as well.
        Assert::IsTrue(isAlone(reachesForScanner(story, {.stored = FindSet::FromBits(0b111111), .fitted = {}})));
      }
      story.power = Power::Full;
      Assert::IsTrue(reachesForScanner(story).finds[0].state != FindState::Floating);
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
      // From before the four things had to come first.
      Story taken;
      taken.power = Power::Full;
      taken.raiderCount = RAIDERS_BEFORE_CALLER;
      taken.caller = CallerState::Aboard;
      taken.Learn(Word::Caller);
      SoloStory game(taken);
      EveningPlayer player(5, Person::Suri, true);
      // Somebody who lies still in the open until the ship is lost, or for two minutes.
      game.Hold(120.0F, {.input = {}, .aimPosition = {}, .restart = false});
      game.Step({.input = {}, .aimPosition = {}, .restart = true});
      Assert::IsTrue(HasCaller(game.Snapshot()));
      // Only Suri and Renn know what to do with it.
      Assert::IsTrue(game.PlayUntil(player, 120, IsDocked));
      game.Do(StoryAction::Give, Person::Suri); // First the four things in the rooms.
      Assert::IsTrue(HasCaller(game.Snapshot()) && ClueCount(game.Story()) == 0);
      for (std::size_t i = 0; i < THING_COUNT; ++i)
      {
        Assert::IsTrue(StepOf(game.Story()) == StoryStep::LookAround);
        game.Do(StoryAction::Look, {}, static_cast<Word>(i));
      }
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
        game.Step(HOLD_F);                                          // The first key starts the fight.
        constexpr DirectX::XMFLOAT2 LISTENING_PLACE{-75.0F, 80.0F}; // Within sight of the dock, 300 units from the first Lurker.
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

    TEST_METHOD(AfterTheLastRaiderTheStationIsStillThere)
    {
      Story known;
      known.power = Power::Full;
      SoloStory game(known);
      SalvagePilot pilot{FindKind::Scanner, FindKind::Radiator, FindKind::Afterburner}; // All three Raiders come.
      Assert::IsTrue(game.PlayUntil(pilot, 420, [](const BattleSnapshot& _s) { return _s.outcome == Outcome::Won; }));
      EveningPlayer player(2, Person::Renn);
      const auto isGiven = [](const BattleSnapshot& _s) { return _s.story.caller == CallerState::WithRenn && !_s.isDocked; };
      Assert::IsTrue(game.PlayUntil(player, 120, isGiven));
      Assert::IsTrue(game.Snapshot().outcome == Outcome::Won);
    }

    TEST_METHOD(TheThirdRaiderLeavesTheCallerAndTheNextOneAgainWhenItFloatedAway)
    {
      StoryRun run;
      run.DestroyRaider({1.0F, 2.0F});
      run.BeginRound(); // They count over all rounds.
      run.DestroyRaider({3.0F, 4.0F});
      Assert::IsTrue(run.Known().caller == CallerState::Nowhere && run.Known().raiderCount == 2);
      run.DestroyRaider({10.0F, 20.0F});
      run.DestroyRaider({500.0F, 500.0F}); // There is only one caller.
      Assert::AreEqual(20.0F, run.CallerPlace().y);
      run.BeginRound();
      Assert::IsTrue(run.Known().caller == CallerState::Nowhere);
      run.DestroyRaider({30.0F, 40.0F});
      Assert::IsTrue(run.Known().caller == CallerState::Floating);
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
