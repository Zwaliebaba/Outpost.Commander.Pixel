#include "pch.h"

#include "AbilityTexts.h"
#include "TargetLock.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

/// A Ram nearby, a Lurker further away, and a second one that nobody sees.
Game::BattleSnapshot TwoInSight()
{
  Game::BattleSnapshot state;
  state.scenario = Game::Scenario::LockedFight;
  state.outcome = Game::Outcome::Fighting;
  state.contacts[0] = {.kind = Game::RaiderKind::Ram, .state = Game::ContactState::Seen, .position = {100.0F, 0.0F}};
  state.contacts[1] = {.kind = Game::RaiderKind::Lurker, .state = Game::ContactState::Seen, .position = {0.0F, 200.0F}};
  state.contacts[2] = {.kind = Game::RaiderKind::Lurker, .state = Game::ContactState::Trace, .position = {50.0F, 0.0F}};
  return state;
}

} // namespace

TEST_CLASS(TargetLockTests)
{
public:
  TEST_METHOD(TabGoesAroundWhatIsInSight)
  {
    const Game::BattleSnapshot state = TwoInSight();
    Game::TargetLock lock;
    for (const std::size_t expected : {std::size_t{0}, std::size_t{1}, std::size_t{0}})
    {
      lock.Step(state, {.wantsNext = true});
      Assert::IsTrue(lock.Index() == expected);
    }
  }

  TEST_METHOD(AClickLocksWhatIsBelowItOrLetsGo)
  {
    const Game::BattleSnapshot state = TwoInSight();
    Game::TargetLock lock;
    lock.Step(state, {.clickPlace = DirectX::XMFLOAT2{15.0F, 190.0F}});
    Assert::IsTrue(lock.Index() == 1);
    Assert::AreEqual(200.0F, lock.Place(state).value_or(DirectX::XMFLOAT2{}).y);
    lock.Step(state, {.clickPlace = DirectX::XMFLOAT2{-300.0F, 0.0F}});
    Assert::IsTrue(lock.Index() == Game::NO_TARGET && !lock.Place(state).has_value());
  }

  TEST_METHOD(AnAbilityLocksTheNearestAndADestroyedOneIsLetGo)
  {
    Game::BattleSnapshot state = TwoInSight();
    Game::TargetLock lock;
    lock.Step(state, {.wantsAny = true});
    Assert::IsTrue(lock.Index() == 0);
    state.contacts[0].state = Game::ContactState::LastKnown;
    lock.Step(state, {.wantsAny = true});
    Assert::IsTrue(lock.Index() == 0); // Behind a rock. That is no reason to forget it.
    state.contacts[0].state = Game::ContactState::Destroyed;
    lock.Step(state, {});
    Assert::IsTrue(lock.Index() == Game::NO_TARGET);
    lock.Step(state, {.wantsAny = true});
    Assert::IsTrue(lock.Index() == 1);
  }

  TEST_METHOD(TheBarLightsUpWhenTheJamWouldWork)
  {
    Game::BattleSnapshot state = TwoInSight();
    Assert::IsFalse(Game::IsMomentFor(Game::Ability::Jam, state, 1));
    state.contacts[1].castFraction = 0.4F;
    Assert::IsTrue(Game::IsMomentFor(Game::Ability::Jam, state, 1));
    Assert::IsFalse(Game::IsMomentFor(Game::Ability::Jam, state, 0)); // The other one is locked.
    Assert::IsTrue(Game::LockedFightCallout(state, 1) != Game::LockedFightCallout(state, 0));
    state.ship.abilities.jamSeconds = 5.0F;
    Assert::IsFalse(Game::IsMomentFor(Game::Ability::Jam, state, 1));
  }
};

} // namespace GameAppTests
