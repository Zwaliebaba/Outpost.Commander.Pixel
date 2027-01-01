#include "pch.h"

#include "AbilityTexts.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    /// A Ram nearby, a Lurker further away, and a second one that nobody sees.
    BattleSnapshot TwoInSight()
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {100.0F, 0.0F}};
      state.contacts[1] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .position = {0.0F, 200.0F}};
      state.contacts[2] = {.kind = RaiderKind::Lurker, .state = ContactState::Trace, .position = {50.0F, 0.0F}};
      return state;
    }

  } // namespace

  TEST_CLASS(AbilityTextsTests)
  {
  public:
    TEST_METHOD(OnlyTheJamReachesBesideTheNose)
    {
      const BattleSnapshot state = TwoInSight(); // The nose points at the Ram.
      Assert::IsTrue(CanUse(Ability::Lance, state, 0));
      Assert::IsTrue(!CanUse(Ability::Lance, state, 1) && CanUse(Ability::Jam, state, 1));
      Assert::IsFalse(CanUse(Ability::Jam, state, 2)); // Nobody sees it.
      Assert::IsTrue(CanUse(Ability::Vent, state, NO_TARGET));
    }

    TEST_METHOD(ASilentCannonAlwaysHasAReason)
    {
      BattleSnapshot state = TwoInSight();
      const std::vector<Rock> rocks{{.position = {25.0F, 0.0F}, .radiusUnits = 10.0F}};
      Assert::IsTrue(WhySilent(state, NO_TARGET, true, {}) == Silence::NothingSelected);
      Assert::IsTrue(WhySilent(state, 0, false, {}) == Silence::SwitchedOff);
      Assert::IsTrue(WhySilent(state, 0, true, {}) == Silence::None);
      Assert::IsTrue(WhySilent(state, 1, true, {}) == Silence::BesideNose);
      Assert::IsTrue(AdviceFor(Silence::BesideNose, state, 1).starts_with("D"));
      state.contacts[1].position.y = -200.0F;
      Assert::IsTrue(AdviceFor(Silence::BesideNose, state, 1).starts_with("A"));
      Assert::IsTrue(WhySilent(state, 2, true, {}) == Silence::OutOfSight);
      Assert::IsTrue(WhySilent(state, 2, true, rocks) == Silence::BehindRock);
      state.contacts[0].position.x = 300.0F;
      Assert::IsTrue(WhySilent(state, 0, true, {}) == Silence::TooFar);
      state.contacts[0].position.x = 100.0F;
      state.ship.cannonSeconds = 0.5F;
      Assert::IsTrue(WhySilent(state, 0, true, {}) == Silence::Reloading);
    }

    TEST_METHOD(TheBarLightsUpWhenTheJamWouldWork)
    {
      BattleSnapshot state = TwoInSight();
      Assert::IsFalse(IsMomentFor(Ability::Jam, state, 1));
      state.contacts[1].castFraction = 0.4F;
      Assert::IsTrue(IsMomentFor(Ability::Jam, state, 1));
      Assert::IsFalse(IsMomentFor(Ability::Jam, state, 0)); // The other one is selected.
      Assert::IsTrue(VolleyCallout(state, 1) != VolleyCallout(state, 0));
      state.ship.abilities.jamSeconds = 5.0F;
      Assert::IsFalse(IsMomentFor(Ability::Jam, state, 1));
    }
  };

} // namespace GameAppTests
