#include "pch.h"

#include "EveningPlayer.h"
#include "PartsRun.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    constexpr BattleCommand HOLD_F{.input = {}, .aimPosition = {}, .work = true};
    constexpr DirectX::XMFLOAT2 HERE{100.0F, 50.0F};
    constexpr DirectX::XMFLOAT2 FAR_AWAY{900.0F, 50.0F};

    CombatShip ShipAt(const DirectX::XMFLOAT2& _place)
    {
      CombatShip ship;
      ship.flight.position = _place;
      return ship;
    }

    void Hold(PartsRun& _run, const CombatShip& _ship, float _seconds, bool _isCrewBusy = false)
    {
      for (int i = 0; i < static_cast<int>(_seconds * static_cast<float>(TICKS_PER_SECOND)); ++i)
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
      Parts parts{{2, 0, 250}};
      parts.Add({{1, 1, 100}});
      Assert::IsTrue(parts == Parts{{3, 1, 255}});
      Assert::IsTrue(parts.Has({{3, 1, 0}}) && !parts.Has({{0, 2, 0}}));
      parts.Remove({{1, 5, 255}});
      Assert::IsTrue(parts == Parts{{2, 0, 0}} && !parts.IsEmpty() && Parts{}.IsEmpty());
    }

    TEST_METHOD(OneRoundIsEnoughForInesOrMarrowAndTwoForBoth)
    {
      Story story;
      story.power = Power::Full;
      story.caller = CallerState::WithRenn;
      story.raiderCount = MOST_RAIDERS;
      Assert::IsTrue(WantOf(story, Person::Ines).IsEmpty()); // Nobody has asked.
      story.Learn(Word::Coils);
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        story.Ask(static_cast<Person>(i), Word::Coils);
      }
      const Parts ines = WantOf(story, Person::Ines);
      const Parts marrow = WantOf(story, Person::Marrow);
      Assert::IsTrue(WantOf(story, Person::Suri).IsEmpty() && WantOf(story, Person::Renn).IsEmpty());
      Parts both = ines;
      both.Add(marrow);
      Parts round;
      const auto isEnoughForSomebody = [&] { return round.Has(ines) || round.Has(marrow); };
      round.Add(PartsCarriedBy(RaiderKind::Lurker, false));
      Assert::IsFalse(isEnoughForSomebody()); // One Raider makes nobody happy yet.
      round.Add(PartsCarriedBy(RaiderKind::Ram, false));
      round.Add(PartsCarriedBy(RaiderKind::Lurker, false));
      Assert::IsFalse(round.Has(ines)); // For the lens somebody has to go to the Warren.
      round.Add(PartsCarriedBy(RaiderKind::Ram, true));
      Assert::IsTrue(round.Has(ines) && round.Has(marrow));
      Assert::IsTrue(PartsCarriedBy(RaiderKind::Lurker, true) == PartsCarriedBy(RaiderKind::Ram, true));
      Assert::IsTrue(PartsCarriedBy(RaiderKind::Unknown, false).IsEmpty());
    }

    TEST_METHOD(OnePullTakesEverythingInReach)
    {
      PartsRun run;
      run.Leave(HERE, {{2, 0, 0}});
      run.Leave({HERE.x + 30.0F, HERE.y}, {{0, 1, 0}});
      run.Leave(FAR_AWAY, {{0, 0, 1}});
      run.Leave(HERE, {}); // Nothing is not a pile.
      Assert::AreEqual(std::size_t{3}, run.Piles().size());
      const CombatShip ship = ShipAt(HERE);
      Hold(run, ship, 1.0F);
      Assert::IsTrue(run.Locker().IsEmpty() && run.WorkFraction() > 0.5F);
      Hold(run, ship, 2.0F, true); // The crew is busy with a find, and begins again after that.
      Assert::IsTrue(run.Locker().IsEmpty() && run.WorkFraction() == 0.0F);
      CombatShip fast = ship;
      fast.flight.velocity = {150.0F, 0.0F};
      Hold(run, fast, 2.0F);
      Assert::IsTrue(run.Locker().IsEmpty());
      Hold(run, ship, 2.0F);
      Assert::IsTrue(run.Locker() == Parts{{2, 1, 0}} && run.Piles().size() == 1);
      Hold(run, ship, 2.0F);
      Assert::IsTrue(run.Piles().size() == 1 && run.WorkFraction() == 0.0F);
    }

    TEST_METHOD(ALostShipLeavesItsLockerBehindAndWhatIsAtHomeIsSafe)
    {
      PartsRun run(Parts{{1, 1, 1}});
      run.Leave(HERE, {{2, 0, 0}});
      Hold(run, ShipAt(HERE), 2.0F);
      run.LoseShip(FAR_AWAY);
      Assert::IsTrue(run.Locker().IsEmpty() && run.Stored() == Parts{{1, 1, 1}});
      Assert::IsTrue(run.Piles().size() == 1 && run.Piles()[0].position.x == FAR_AWAY.x);
      Hold(run, ShipAt(FAR_AWAY), 2.0F);
      run.Unload();
      Assert::IsTrue(run.Locker().IsEmpty() && run.Stored() == Parts{{3, 1, 1}});
      Assert::IsFalse(run.Pay({{4, 0, 0}}) || run.Pay({}));
      Assert::IsTrue(run.Pay({{2, 0, 1}}) && run.Stored() == Parts{{1, 1, 0}});
      for (std::uint8_t i = 1; i <= MOST_PILES + 1; ++i)
      {
        run.Leave(FAR_AWAY, {{i, 0, 0}});
      }
      Assert::IsTrue(run.Piles().size() == MOST_PILES && run.Piles()[0].parts == Parts{{2, 0, 0}}); // The oldest is gone.
    }

    TEST_METHOD(OnlyWhoeverAskedCanPayAndEachWantOnce)
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::Coils); // Otherwise that waits until somebody has the caller.
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), {}, {.stored = {}, .fitted = {}, .parts = {{9, 9, 9}}}, story);
      const auto step = [&](const BattleCommand& _command) { battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{_command}); };
      const auto tell = [&](StoryAction _action, Person _person)
      {
        step({.input = {}, .aimPosition = {}, .story = {.action = _action, .person = _person, .word = Word::Coils}});
        return battle.Snapshot(0);
      };
      Assert::IsTrue(battle.Snapshot(0).storedParts == Parts{{9, 9, 9}});
      for (int i = 0; i < 2 * static_cast<int>(TICKS_PER_SECOND) && !battle.Snapshot(0).isDocked; ++i)
      {
        step(HOLD_F);
      }
      Assert::IsTrue(battle.Snapshot(0).isDocked);
      Assert::IsTrue(tell(StoryAction::Pay, Person::Marrow).storedParts == Parts{{9, 9, 9}});
      Assert::IsTrue(tell(StoryAction::Ask, Person::Marrow).story.Knows(Word::Coils));
      Assert::IsTrue(tell(StoryAction::Ask, Person::Ines).story.HasAsked(Person::Ines, Word::Coils));
      const BattleSnapshot paid = tell(StoryAction::Pay, Person::Marrow);
      Assert::IsTrue(paid.story.Knows(Word::Still) && paid.storedParts == Parts{{7, 8, 9}});
      Assert::IsTrue(tell(StoryAction::Pay, Person::Marrow).storedParts == paid.storedParts);
      // Nobody has a caller that Ines could share.
      Assert::IsFalse(tell(StoryAction::Pay, Person::Ines).story.isCallerShared);
      Assert::IsTrue(IsPossible(battle.Snapshot(0).story));
    }
  };

} // namespace GameLogicTests
