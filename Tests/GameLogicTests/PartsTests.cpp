#include "pch.h"

#include "EveningPlayer.h"
#include "PartsRun.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr Game::BattleCommand HOLD_F{.input = {}, .aimPosition = {}, .work = true};
constexpr DirectX::XMFLOAT2 HERE{100.0F, 50.0F};
constexpr DirectX::XMFLOAT2 FAR_AWAY{900.0F, 50.0F};

Game::CombatShip ShipAt(const DirectX::XMFLOAT2& _place)
{
  Game::CombatShip ship;
  ship.flight.position = _place;
  return ship;
}

void Hold(Game::PartsRun& _run, const Game::CombatShip& _ship, float _seconds, bool _isCrewBusy = false)
{
  for (int i = 0; i < static_cast<int>(_seconds * static_cast<float>(Game::TICKS_PER_SECOND)); ++i)
  {
    _run.Step(_ship, HOLD_F, _isCrewBusy);
  }
}

} // namespace

TEST_CLASS(PartsTests)
{
public:
  TEST_METHOD(PartsAreCountedAndNeverLessThanNothing)
  {
    Game::Parts parts{{2, 0, 250}};
    parts.Add({{1, 1, 100}});
    Assert::IsTrue(parts == Game::Parts{{3, 1, 255}});
    Assert::IsTrue(parts.Has({{3, 1, 0}}) && !parts.Has({{0, 2, 0}}));
    parts.Remove({{1, 5, 255}});
    Assert::IsTrue(parts == Game::Parts{{2, 0, 0}} && !parts.IsEmpty() && Game::Parts{}.IsEmpty());
  }

  TEST_METHOD(OneRoundIsEnoughForInesOrMarrowAndTwoForBoth)
  {
    Game::Story story;
    story.power = Game::Power::Full;
    story.caller = Game::CallerState::WithRenn;
    Assert::IsTrue(Game::WantOf(story, Game::Person::Ines).IsEmpty()); // Nobody has asked.
    story.Learn(Game::Word::Coils);
    for (std::size_t i = 0; i < Game::PERSON_COUNT; ++i)
    {
      story.Ask(static_cast<Game::Person>(i), Game::Word::Coils);
    }
    const Game::Parts ines = Game::WantOf(story, Game::Person::Ines);
    const Game::Parts marrow = Game::WantOf(story, Game::Person::Marrow);
    Assert::IsTrue(Game::WantOf(story, Game::Person::Suri).IsEmpty() && Game::WantOf(story, Game::Person::Renn).IsEmpty());
    Game::Parts both = ines;
    both.Add(marrow);
    Game::Parts round;
    const auto isEnoughForSomebody = [&] { return round.Has(ines) || round.Has(marrow); };
    round.Add(Game::PartsLeftBy(0));
    Assert::IsFalse(isEnoughForSomebody()); // The first Raider of the first evening makes nobody happy yet.
    round.Add(Game::PartsLeftBy(1));
    round.Add(Game::PartsLeftBy(2));
    Assert::IsTrue(round.Has(ines) && round.Has(marrow) && !round.Has(both));
    round.Add(round);
    Assert::IsTrue(round.Has(both));
    Assert::IsTrue(Game::PartsLeftBy(3).IsEmpty());
  }

  TEST_METHOD(OnePullTakesEverythingInReach)
  {
    Game::PartsRun run;
    run.Leave(HERE, {{2, 0, 0}});
    run.Leave({HERE.x + 30.0F, HERE.y}, {{0, 1, 0}});
    run.Leave(FAR_AWAY, {{0, 0, 1}});
    run.Leave(HERE, {}); // Nothing is not a pile.
    Assert::AreEqual(std::size_t{3}, run.Piles().size());
    const Game::CombatShip ship = ShipAt(HERE);
    Hold(run, ship, 1.0F);
    Assert::IsTrue(run.Locker().IsEmpty() && run.WorkFraction() > 0.5F);
    Hold(run, ship, 2.0F, true); // The crew is busy with a find, and begins again after that.
    Assert::IsTrue(run.Locker().IsEmpty() && run.WorkFraction() == 0.0F);
    Game::CombatShip fast = ship;
    fast.flight.velocity = {150.0F, 0.0F};
    Hold(run, fast, 2.0F);
    Assert::IsTrue(run.Locker().IsEmpty());
    Hold(run, ship, 2.0F);
    Assert::IsTrue(run.Locker() == Game::Parts{{2, 1, 0}} && run.Piles().size() == 1);
    Hold(run, ship, 2.0F);
    Assert::IsTrue(run.Piles().size() == 1 && run.WorkFraction() == 0.0F);
  }

  TEST_METHOD(ALostShipLeavesItsLockerBehindAndWhatIsAtHomeIsSafe)
  {
    Game::PartsRun run(Game::Parts{{1, 1, 1}});
    run.Leave(HERE, {{2, 0, 0}});
    Hold(run, ShipAt(HERE), 2.0F);
    run.LoseShip(FAR_AWAY);
    Assert::IsTrue(run.Locker().IsEmpty() && run.Stored() == Game::Parts{{1, 1, 1}});
    Assert::IsTrue(run.Piles().size() == 1 && run.Piles()[0].position.x == FAR_AWAY.x);
    Hold(run, ShipAt(FAR_AWAY), 2.0F);
    run.Unload();
    Assert::IsTrue(run.Locker().IsEmpty() && run.Stored() == Game::Parts{{3, 1, 1}});
    Assert::IsFalse(run.Pay({{4, 0, 0}}) || run.Pay({}));
    Assert::IsTrue(run.Pay({{2, 0, 1}}) && run.Stored() == Game::Parts{{1, 1, 0}});
    for (std::uint8_t i = 1; i <= Game::MOST_PILES + 1; ++i)
    {
      run.Leave(FAR_AWAY, {{i, 0, 0}});
    }
    Assert::IsTrue(run.Piles().size() == Game::MOST_PILES && run.Piles()[0].parts == Game::Parts{{2, 0, 0}}); // The oldest is gone.
  }

  TEST_METHOD(OnlyWhoeverAskedCanPayAndEachWantOnce)
  {
    Game::Story story;
    story.power = Game::Power::Full;
    Game::Battle battle;
    battle.Introduce(battle.Join().value_or(0), {}, {.stored = {}, .fitted = {}, .parts = {{9, 9, 9}}}, story);
    const auto step = [&](const Game::BattleCommand& _command)
    { battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{_command}); };
    const auto tell = [&](Game::StoryAction _action, Game::Person _person)
    {
      step({.input = {}, .aimPosition = {}, .story = {.action = _action, .person = _person, .word = Game::Word::Coils}});
      return battle.Snapshot(0);
    };
    Assert::IsTrue(battle.Snapshot(0).storedParts == Game::Parts{{9, 9, 9}});
    for (int i = 0; i < 2 * static_cast<int>(Game::TICKS_PER_SECOND) && !battle.Snapshot(0).isDocked; ++i)
    {
      step(HOLD_F);
    }
    Assert::IsTrue(battle.Snapshot(0).isDocked);
    Assert::IsTrue(tell(Game::StoryAction::Pay, Game::Person::Marrow).storedParts == Game::Parts{{9, 9, 9}});
    Assert::IsTrue(tell(Game::StoryAction::Ask, Game::Person::Marrow).story.Knows(Game::Word::Coils));
    Assert::IsTrue(tell(Game::StoryAction::Ask, Game::Person::Ines).story.HasAsked(Game::Person::Ines, Game::Word::Coils));
    const Game::BattleSnapshot paid = tell(Game::StoryAction::Pay, Game::Person::Marrow);
    Assert::IsTrue(paid.story.Knows(Game::Word::Still) && paid.storedParts == Game::Parts{{7, 8, 9}});
    Assert::IsTrue(tell(Game::StoryAction::Pay, Game::Person::Marrow).storedParts == paid.storedParts);
    // Nobody has a caller that Ines could share.
    Assert::IsFalse(tell(Game::StoryAction::Pay, Game::Person::Ines).story.isCallerShared);
    Assert::IsTrue(Game::IsPossible(battle.Snapshot(0).story));
  }
};

} // namespace GameLogicTests
