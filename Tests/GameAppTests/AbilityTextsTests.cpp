#include "pch.h"

#include "AbilityTexts.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

/// A Ram nearby, a Lurker further away, and a second one that nobody sees.
Game::BattleSnapshot TwoInSight()
{
  Game::BattleSnapshot state;
  state.outcome = Game::Outcome::Fighting;
  state.contacts[0] = {.kind = Game::RaiderKind::Ram, .state = Game::ContactState::Seen, .position = {100.0F, 0.0F}};
  state.contacts[1] = {.kind = Game::RaiderKind::Lurker, .state = Game::ContactState::Seen, .position = {0.0F, 200.0F}};
  state.contacts[2] = {.kind = Game::RaiderKind::Lurker, .state = Game::ContactState::Trace, .position = {50.0F, 0.0F}};
  return state;
}

} // namespace

TEST_CLASS(AbilityTextsTests)
{
public:
  TEST_METHOD(OnlyTheJamReachesBesideTheNose)
  {
    const Game::BattleSnapshot state = TwoInSight(); // The nose points at the Ram.
    Assert::IsTrue(Game::CanUse(Game::Ability::Lance, state, 0) && Game::TargetProblemText(state, 0).empty());
    Assert::IsTrue(!Game::CanUse(Game::Ability::Lance, state, 1) && Game::CanUse(Game::Ability::Jam, state, 1));
    Assert::IsFalse(Game::TargetProblemText(state, 1).empty());
    Assert::IsFalse(Game::CanUse(Game::Ability::Jam, state, 2)); // Nobody sees it.
    Assert::IsTrue(Game::CanUse(Game::Ability::Vent, state, Game::NO_TARGET));
  }

  TEST_METHOD(TheBarLightsUpWhenTheJamWouldWork)
  {
    Game::BattleSnapshot state = TwoInSight();
    Assert::IsFalse(Game::IsMomentFor(Game::Ability::Jam, state, 1));
    state.contacts[1].castFraction = 0.4F;
    Assert::IsTrue(Game::IsMomentFor(Game::Ability::Jam, state, 1));
    Assert::IsFalse(Game::IsMomentFor(Game::Ability::Jam, state, 0)); // The other one is selected.
    Assert::IsTrue(Game::VolleyCallout(state, 1) != Game::VolleyCallout(state, 0));
    state.ship.abilities.jamSeconds = 5.0F;
    Assert::IsFalse(Game::IsMomentFor(Game::Ability::Jam, state, 1));
  }
};

} // namespace GameAppTests
