#include "pch.h"

#include "EveningPlayer.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr std::uint32_t SECOND = Game::TICKS_PER_SECOND;

constexpr std::uint32_t TicksOf(float _seconds) noexcept
{
  return static_cast<std::uint32_t>(_seconds * static_cast<float>(SECOND)) + 1;
}

/// The story of somebody who has given the caller away.
Game::Story StoryAfterGiving(Game::CallerState _receiver)
{
  Game::Story story;
  story.power = Game::Power::Full;
  story.caller = _receiver;
  story.lineCount = 1;
  story.Learn(Game::Word::Caller);
  story.Learn(Game::Word::FirstLine);
  return story;
}

/// One commander who plays by hand.
class SoloStory
{
public:
  explicit SoloStory(const Game::Story& _story = {}, const Game::Belongings& _belongings = {})
  {
    m_battle.Introduce(m_battle.Join().value_or(0), {}, _belongings, _story);
  }

  void Step(const Game::BattleCommand& _command)
  {
    m_battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{_command});
  }
  void Do(Game::StoryAction _action, Game::Person _person = {}, Game::Word _word = {})
  {
    Step({.input = {}, .aimPosition = {}, .story = {.action = _action, .person = _person, .word = _word}});
  }
  void Hold(float _seconds, const Game::BattleCommand& _command)
  {
    for (std::uint32_t tick = 0; tick < TicksOf(_seconds); ++tick)
    {
      Step(_command);
    }
  }
  [[nodiscard]] Game::BattleSnapshot Snapshot() const
  {
    return m_battle.Snapshot(0);
  }
  [[nodiscard]] Game::Story Story() const
  {
    return Snapshot().story;
  }
  /// Lets somebody play until something is true, or until time is up.
  template <typename PlayerT, typename Fn> bool PlayUntil(PlayerT& _player, std::uint32_t _seconds, Fn _isDone)
  {
    for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
    {
      const Game::BattleSnapshot state = Snapshot();
      if (_isDone(state))
      {
        return true;
      }
      Step(_player.Decide(state, m_rocks));
    }
    return false;
  }
  [[nodiscard]] std::span<const Game::Rock> Rocks() const noexcept
  {
    return m_rocks;
  }

private:
  Game::Battle m_battle;
  std::vector<Game::Rock> m_rocks = Game::BuildRockField();
};

constexpr Game::BattleCommand HOLD_F{.input = {}, .aimPosition = {}, .work = true};

bool IsDocked(const Game::BattleSnapshot& _state)
{
  return _state.isDocked;
}
/// Everything from the wreck is home and the scanner is on the ship, so all three Raiders are at their posts.
constexpr Game::Belongings SCANNER_ON{.stored = Game::FindSet::FromBits(0b111110), .fitted = Game::FindSet::FromBits(0b1)};

bool HasCaller(const Game::BattleSnapshot& _state)
{
  return _state.story.caller == Game::CallerState::Aboard;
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
      EveningPlayer player(i, i % 2 == 0 ? Game::Person::Suri : Game::Person::Renn, i % 4 >= 2);
      const auto isDone = [](const Game::BattleSnapshot& _s)
      {
        const bool isPeaceful = std::ranges::none_of(_s.finds, [](const Game::Find& _f) { return _f.state >= Game::FindState::Carried; });
        Assert::IsTrue(!isPeaceful || (!_s.isSeen && _s.marks.empty()) || _s.story.caller != Game::CallerState::Nowhere);
        return !_s.isDocked && _s.story.power == Game::Power::Full && _s.story.lineCount > 0 &&
               std::ranges::all_of(_s.story.asked, [](std::uint8_t _asked) { return (_asked & 63) == 63; });
      };
      doneCount += game.PlayUntil(player, LIMIT_SECONDS, isDone) ? 1U : 0U;
      Assert::IsTrue(Game::IsPossible(game.Story()));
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
      EveningPlayer player(i, i % 2 == 0 ? Game::Person::Suri : Game::Person::Renn);
      std::uint32_t ticks = 0;
      std::uint32_t firstTicks = 0;
      int lossCount = 0;
      int roundCount = 0;
      Game::Outcome before = Game::Outcome::Waiting;
      const auto isDone = [&](const Game::BattleSnapshot& _s)
      {
        ++ticks;
        lossCount += _s.outcome != before && _s.outcome == Game::Outcome::Lost ? 1 : 0;
        roundCount += _s.outcome != before && _s.outcome == Game::Outcome::Won ? 1 : 0;
        before = _s.outcome;
        const bool hasStill = _s.story.Knows(Game::Word::Still);
        firstTicks = firstTicks == 0 && (hasStill || _s.story.isCallerShared) ? ticks : firstTicks;
        return hasStill && _s.story.isCallerShared;
      };
      doneCount += game.PlayUntil(player, LIMIT_SECONDS, isDone) ? 1U : 0U;
      Assert::IsTrue(Game::IsPossible(game.Story()));
      report += std::to_wstring(firstTicks / SECOND) + L"/" + std::to_wstring(ticks / SECOND) + L"s, won " + std::to_wstring(roundCount) +
                L", lost " + std::to_wstring(lossCount) + L"; ";
    }
    Logger::WriteMessage(report.c_str());
    Assert::IsTrue(doneCount == PLAYER_COUNT, report.c_str());
  }

  TEST_METHOD(ANewCommanderArrivesAtADarkStationAndStartsIt)
  {
    SoloStory game;
    const float arrivalUnits = DistanceBetween(game.Snapshot().ship.flight.position, Game::DOCK_PLACE);
    Assert::IsTrue(arrivalUnits > 300.0F && arrivalUnits < 600.0F);
    EveningPlayer player(3, Game::Person::Suri);
    Assert::IsTrue(game.PlayUntil(player, 40,
                                  [](const Game::BattleSnapshot& _s)
                                  {
                                    Assert::IsTrue(!_s.isSeen && _s.marks.empty());
                                    Assert::AreEqual(_s.isDocked, _s.story.power == Game::Power::Emergency);
                                    return _s.isDocked;
                                  }));
    // Whoever was here before starts at the dock.
    Game::Story known;
    known.power = Game::Power::Full;
    Assert::AreEqual(0.0F, DistanceBetween(SoloStory(known).Snapshot().ship.flight.position, Game::DOCK_PLACE), 0.01F);
  }

  TEST_METHOD(TheBreakerFromTheWreckBringsTheLightBack)
  {
    SoloStory game;
    EveningPlayer player(3, Game::Person::Suri);
    Assert::IsTrue(game.PlayUntil(player, 40, IsDocked));
    game.Do(Game::StoryAction::Look, {}, Game::Word::MadeBeds); // It is dark in there.
    game.Do(Game::StoryAction::Repair);                         // With what?
    Assert::IsTrue(game.Story().words == 0 && game.Story().power == Game::Power::Emergency);
    game.Do(Game::StoryAction::Look, {}, Game::Word::Fire);
    Assert::IsTrue(game.Story().Knows(Game::Word::Fire));
    const auto isTaken = [](const Game::BattleSnapshot& _s) { return _s.story.power == Game::Power::BreakerAboard; };
    Assert::IsTrue(game.PlayUntil(player, 60, isTaken));
    // It takes no room, calls nobody, and is still there with the next ship.
    Assert::IsTrue(game.Snapshot().ship.holdCount == 0);
    Assert::IsTrue(
      std::ranges::all_of(game.Snapshot().contacts, [](const Game::Contact& _c) { return _c.state == Game::ContactState::Unknown; }));
    SoloStory next(game.Story());
    Assert::AreEqual(0.0F, DistanceBetween(next.Snapshot().ship.flight.position, Game::DOCK_PLACE), 0.01F);
    Assert::IsTrue(next.PlayUntil(player, 10, IsDocked));
    Assert::IsTrue(isTaken(next.Snapshot()));
    next.Do(Game::StoryAction::Repair);
    next.Do(Game::StoryAction::Look, {}, Game::Word::MadeBeds);
    Assert::IsTrue(next.Story().power == Game::Power::Full && next.Story().Knows(Game::Word::MadeBeds));
  }

  TEST_METHOD(TheBreakerLiesFreeAndOutOfReachOfEveryFind)
  {
    for (const DirectX::XMFLOAT2& find : Game::FIND_PLACES)
    {
      Assert::IsTrue(DistanceBetween(find, Game::BREAKER_PLACE) > 2.0F * Game::WORK_REACH_UNITS);
    }
    for (const Game::Rock& rock : Game::BuildRockField())
    {
      Assert::IsTrue(DistanceBetween(rock.position, Game::BREAKER_PLACE) > rock.radiusUnits + Game::WORK_REACH_UNITS);
    }
  }

  TEST_METHOD(InTheStationTheControlsDoNothingAndLeavingGivesThemBack)
  {
    Game::Story known;
    known.power = Game::Power::Full;
    SoloStory game(known);
    game.Hold(1.0F, HOLD_F);
    Assert::IsTrue(game.Snapshot().isDocked);
    const DirectX::XMFLOAT2 place = game.Snapshot().ship.flight.position;
    const Game::BattleCommand fly{.input = {.thrust = true}, .aimPosition = {1000.0F, 0.0F}, .burst = true};
    game.Hold(1.0F, fly);
    Assert::AreEqual(0.0F, DistanceBetween(place, game.Snapshot().ship.flight.position), 0.01F);
    game.Do(Game::StoryAction::Leave);
    Assert::IsFalse(game.Snapshot().isDocked);
    game.Hold(1.0F, fly);
    Assert::IsTrue(DistanceBetween(place, game.Snapshot().ship.flight.position) > 30.0F);
  }

  TEST_METHOD(OnlyWhatIsKnownCanBeAskedAndOnlyThere)
  {
    Game::Story known;
    known.power = Game::Power::Full;
    SoloStory game(known);
    game.Do(Game::StoryAction::Look, {}, Game::Word::MadeBeds); // Not in the station yet.
    Assert::IsTrue(game.Story() == known);
    game.Hold(1.0F, HOLD_F);
    game.Do(Game::StoryAction::Ask, Game::Person::Ines, Game::Word::MadeBeds); // Nobody has seen them.
    game.Do(Game::StoryAction::Look, {}, Game::Word::Caller);                  // That is not a thing in a room.
    game.Do(Game::StoryAction::Give, Game::Person::Suri);                      // There is nothing to give.
    Assert::IsTrue(game.Story() == known);
    game.Do(Game::StoryAction::Look, {}, Game::Word::MadeBeds);
    game.Do(Game::StoryAction::Ask, Game::Person::Ines, Game::Word::MadeBeds);
    Assert::IsTrue(game.Story().HasAsked(Game::Person::Ines, Game::Word::MadeBeds));
    Assert::IsFalse(game.Story().HasAsked(Game::Person::Renn, Game::Word::MadeBeds));
  }

  TEST_METHOD(TheCallerOnBoardIsNeverLost)
  {
    SoloStory game;
    EveningPlayer player(5, Game::Person::Suri);
    Assert::IsTrue(game.PlayUntil(player, 400, HasCaller));
    // Somebody who lies still in the open until the ship is lost, or for two minutes.
    game.Hold(120.0F, {.input = {}, .aimPosition = {}, .restart = false});
    game.Step({.input = {}, .aimPosition = {}, .restart = true});
    Assert::IsTrue(HasCaller(game.Snapshot()));
    // Only Suri and Renn know what to do with it.
    Assert::IsTrue(game.PlayUntil(player, 120, IsDocked));
    game.Do(Game::StoryAction::Give, Game::Person::Ines);
    Assert::IsTrue(HasCaller(game.Snapshot()));
    game.Do(Game::StoryAction::Give, Game::Person::Renn);
    Assert::IsTrue(game.Story().caller == Game::CallerState::WithRenn);
    game.Do(Game::StoryAction::Give, Game::Person::Suri); // There is only one.
    Assert::IsTrue(game.Story().caller == Game::CallerState::WithRenn);
    Assert::IsTrue(game.Story().lineCount == 1 && Game::IsPossible(game.Story()));
  }

  TEST_METHOD(SuriHearsALineWhenTheShipLiesColdAndStillNearARaiderThatFeelsAlone)
  {
    for (const Game::CallerState receiver : {Game::CallerState::WithSuri, Game::CallerState::WithRenn})
    {
      SoloStory game(StoryAfterGiving(receiver), SCANNER_ON);
      game.Step(HOLD_F);                                          // The first key starts the fight.
      constexpr DirectX::XMFLOAT2 LISTENING_PLACE{-75.0F, 80.0F}; // Within sight of the dock, 300 units from the first Lurker.
      Newcomer pilot(4, 0.4F, false);
      for (std::uint32_t i = 0; i < 40 * SECOND && game.Story().lineCount < 2; ++i)
      {
        const Game::ShipState& ship = game.Snapshot().ship.flight;
        Game::BattleCommand command;
        pilot.Fly(command, ship, LISTENING_PLACE, DistanceBetween(ship.position, LISTENING_PLACE) < 25.0F, game.Rocks());
        game.Step(command);
      }
      Assert::AreEqual(receiver == Game::CallerState::WithSuri ? 2 : 1, static_cast<int>(game.Story().lineCount));
    }
  }

  TEST_METHOD(OnlyTheRaiderThatRennCallsComes)
  {
    SoloStory game(StoryAfterGiving(Game::CallerState::WithRenn), SCANNER_ON);
    game.Step(HOLD_F);
    // At the dock, with the nose to the first Lurker, so the scanner shows where it hides.
    Game::BattleCommand command{.input = {}, .aimPosition = {-320.0F, 260.0F}};
    command.targetIndex = 0;
    game.Hold(15.0F, command); // Until everybody has found a rock to hide behind.
    const Game::ContactState found = game.Snapshot().contacts[0].state;
    Assert::IsTrue(found == Game::ContactState::Seen || found == Game::ContactState::Trace,
                   std::to_wstring(static_cast<int>(found)).c_str());
    command.callsRaider = true;
    game.Step(command);
    const Game::BattleSnapshot called = game.Snapshot();
    Assert::IsTrue(called.callSeconds > Game::CALL_AGAIN_SECONDS - 1.0F);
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
    Game::Story known;
    known.power = Game::Power::Full;
    SoloStory game(known);
    SalvagePilot pilot{Game::FindKind::Scanner, Game::FindKind::Radiator, Game::FindKind::Afterburner}; // All three Raiders come.
    Assert::IsTrue(game.PlayUntil(pilot, 420, [](const Game::BattleSnapshot& _s) { return _s.outcome == Game::Outcome::Won; }));
    EveningPlayer player(2, Game::Person::Renn);
    const auto isGiven = [](const Game::BattleSnapshot& _s) { return _s.story.caller == Game::CallerState::WithRenn && !_s.isDocked; };
    Assert::IsTrue(game.PlayUntil(player, 120, isGiven));
    Assert::IsTrue(game.Snapshot().outcome == Game::Outcome::Won);
  }

  TEST_METHOD(ACallerThatFloatedIsLeftByTheNextRaiderAgain)
  {
    Game::StoryRun run;
    run.LeaveCaller({10.0F, 20.0F});
    run.LeaveCaller({500.0F, 500.0F}); // Only the first one counts.
    Assert::AreEqual(20.0F, run.CallerPlace().y);
    run.BeginRound();
    Assert::IsTrue(run.Known().caller == Game::CallerState::Nowhere);
    run.LeaveCaller({30.0F, 40.0F});
    Assert::IsTrue(run.Known().caller == Game::CallerState::Floating);
  }

  TEST_METHOD(SuriHearsEachRaiderOnceInARoundAndOnlyWithTheCaller)
  {
    constexpr float NEAR_UNITS = 200.0F;
    constexpr float FAR_UNITS = 500.0F;
    constexpr float AWAY_UNITS = 5000.0F;
    const auto listen = [](Game::StoryRun& _run, std::size_t _raider, float _seconds)
    {
      std::array<float, Game::RAIDER_COUNT> distances{AWAY_UNITS, AWAY_UNITS, AWAY_UNITS};
      distances[_raider] = NEAR_UNITS;
      for (std::uint32_t tick = 0; tick < TicksOf(_seconds); ++tick)
      {
        _run.Listen(distances, true);
      }
    };
    Game::StoryRun run;
    run.Continue(StoryAfterGiving(Game::CallerState::WithSuri));
    listen(run, 1, 2.5F);
    Assert::IsTrue(run.Heard() == Game::Hearing::Listening && run.ListenFraction() > 0.7F);
    run.Listen(std::array{AWAY_UNITS, NEAR_UNITS}, false); // It has to go on without a break.
    Assert::IsTrue(run.Heard() == Game::Hearing::Disturbed);
    run.Listen(std::array{AWAY_UNITS, FAR_UNITS}, true);
    Assert::IsTrue(run.Heard() == Game::Hearing::Far);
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
    Assert::IsTrue(run.Known().lineCount == Game::LINE_COUNT && Game::IsPossible(run.Known()));
    run.Continue(StoryAfterGiving(Game::CallerState::WithRenn));
    listen(run, 0, 20.0F);
    Assert::AreEqual(1, static_cast<int>(run.Known().lineCount));
  }
};

} // namespace GameLogicTests
