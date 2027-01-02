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

    TEST_METHOD(AbilityReadinessKeepsReachSeparateFromTheTimer)
    {
      BattleSnapshot state = TwoInSight();
      const std::vector<Rock> rocks{{.position = {25.0F, 0.0F}, .radiusUnits = 10.0F}};
      Assert::IsTrue(ReadinessOf(Ability::Cannon, state, 0, {}).targetBlock == Silence::None);
      Assert::IsTrue(ReadinessOf(Ability::Lance, state, 1, {}).targetBlock == Silence::BesideNose);
      Assert::IsTrue(ReadinessOf(Ability::Jam, state, 1, {}).targetBlock == Silence::None);
      Assert::IsTrue(ReadinessOf(Ability::Vent, state, NO_TARGET, {}).targetBlock == Silence::None);
      Assert::IsTrue(ReadinessOf(Ability::Jam, state, NO_TARGET, {}).targetBlock == Silence::NothingSelected);
      Assert::IsTrue(ReadinessOf(Ability::Jam, state, 2, {}).targetBlock == Silence::OutOfSight);
      Assert::IsTrue(ReadinessOf(Ability::Jam, state, 2, rocks).targetBlock == Silence::BehindRock);
      state.contacts[2].state = ContactState::Unknown; // There is no place at which the commander can look.
      Assert::IsTrue(ReadinessOf(Ability::Jam, state, 2, rocks).targetBlock == Silence::NothingSelected);
      state.contacts[0].position.x = 300.0F;
      state.ship.abilities.sharedSeconds = 0.5F;
      const AbilityReadiness blocked = ReadinessOf(Ability::Lance, state, 0, {});
      Assert::IsTrue(blocked.targetBlock == Silence::TooFar && blocked.delay == AbilityDelay::Shared);
      Assert::AreEqual(0.5F, blocked.waitSeconds);
      Assert::AreEqual(0.5F, blocked.waitFraction);
      const std::string detail = DescribeAbility(Ability::Lance, state, blocked, true);
      Assert::IsTrue(detail == "Lance - Target out of range / Shared cooldown 0.5s");
    }

    TEST_METHOD(TheActionBarDistinguishesReloadingSharedAndPersonalTime)
    {
      BattleSnapshot state = TwoInSight();
      state.ship.cannonSeconds = 0.75F;
      state.ship.abilities.sharedSeconds = 0.5F;
      state.ship.abilities.ventSeconds = VENT_COOLDOWN_SECONDS / 2.0F;
      state.ship.abilities.jamSeconds = JAM_COOLDOWN_SECONDS / 2.0F;
      const AbilityReadiness cannon = ReadinessOf(Ability::Cannon, state, 0, {});
      const AbilityReadiness vent = ReadinessOf(Ability::Vent, state, NO_TARGET, {});
      const AbilityReadiness jam = ReadinessOf(Ability::Jam, state, 0, {});
      Assert::IsTrue(cannon.delay == AbilityDelay::Reloading && vent.delay == AbilityDelay::Personal &&
                     jam.delay == AbilityDelay::Personal);
      Assert::AreEqual(0.75F, cannon.waitFraction);
      Assert::AreEqual(0.5F, vent.waitFraction);
      Assert::AreEqual(0.5F, jam.waitFraction);
      state.ship.cannonSeconds = state.ship.abilities.sharedSeconds;
      state.ship.abilities.ventSeconds = 0.0F;
      Assert::IsTrue(ReadinessOf(Ability::Cannon, state, 0, {}).delay == AbilityDelay::Shared);
      Assert::IsTrue(ReadinessOf(Ability::Vent, state, NO_TARGET, {}).delay == AbilityDelay::Shared);
      state.ship.abilities.sharedSeconds = 0.0F;
      state.ship.isOverheated = true;
      state.ship.cannonSeconds = CannonSeconds(state.ship) / 2.0F;
      const AbilityReadiness hot = ReadinessOf(Ability::Cannon, state, 0, {});
      Assert::IsTrue(hot.isHeatSlowed && hot.delay == AbilityDelay::Reloading);
      Assert::AreEqual(0.5F, hot.waitFraction);
      Assert::IsFalse(ReadinessOf(Ability::Jam, state, 0, {}).isHeatSlowed); // Its own clock does not slow down.
      Assert::IsFalse(ReadinessOf(Ability::Vent, state, NO_TARGET, {}).isHeatSlowed);
      Assert::IsTrue(DescribeAbility(Ability::Cannon, state, hot, true).find("Overheated, guns slow") != std::string::npos);
      Assert::IsTrue(AbilitySecondsText(0.01F) == "0.1");
    }

    TEST_METHOD(TheAbilityExplanationTellsWhatIsReadyAndWhatWasQueued)
    {
      BattleSnapshot state = TwoInSight();
      Assert::IsTrue(AbilityName(Ability::Cannon, false) == "Attack off" && AbilityName(Ability::Cannon, true) == "Attack on");
      Assert::IsTrue(DescribeAbility(Ability::Vent, state, ReadinessOf(Ability::Vent, state, NO_TARGET, {}), false) ==
                     "Vent - Ready. Turns heat into shield");
      state.ship.kind = OwnShip::RamWithCallSign;
      Assert::IsTrue(DescribeAbility(Ability::Vent, state, ReadinessOf(Ability::Vent, state, NO_TARGET, {}), false) ==
                     "Vent - Ready. Empties heat");
      state.ship.kind = OwnShip::Wren;
      state.ship.isTowing = true;
      Assert::IsTrue(DescribeAbility(Ability::Vent, state, ReadinessOf(Ability::Vent, state, NO_TARGET, {}), false) ==
                     "Vent - Ready. Empties heat, fills inactive shield");
      state.ship.isTowing = false;
      state.contacts[0].castFraction = 0.4F;
      Assert::IsTrue(DescribeAbility(Ability::Jam, state, ReadinessOf(Ability::Jam, state, 0, {}), false) ==
                     "Jam - Ready. Stop the attack now");
      state.ship.abilities.sharedSeconds = 0.25F;
      state.ship.abilities.queued = Ability::Lance;
      state.ship.abilities.queuedSeconds = 0.3F;
      const AbilityReadiness queued = ReadinessOf(Ability::Lance, state, 0, {});
      Assert::IsTrue(queued.isQueued && queued.delay == AbilityDelay::Shared);
      Assert::IsTrue(DescribeAbility(Ability::Lance, state, queued, false).ends_with(" / Queued"));
    }
  };

} // namespace GameAppTests
