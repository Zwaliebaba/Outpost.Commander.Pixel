#include "pch.h"

#include "GameTexts.h"
#include "Helm.h"
#include "Selection.h"
#include "TargetTexts.h"

#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace DirectX;

namespace GameAppTests
{

  namespace
  {

    /// Near the wreck, with a Ram in sight and something warm behind a rock.
    BattleSnapshot NearTheWreck()
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = {1000.0F, -1000.0F};
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {900.0F, -1000.0F}, .hullFraction = 0.5F};
      state.contacts[1] = {.state = ContactState::Trace, .position = {1000.0F, -700.0F}, .heat = HeatTrait::Warm};
      state.finds[0] = {.state = FindState::Floating, .position = FIND_PLACES[0]};
      return state;
    }

    /// The text of the window, or an empty one when there is no window.
    TargetText Describe(const BattleSnapshot& _state, const Selection& _selection, bool _isAttacking = false)
    {
      return DescribeSelected(_state, _selection, _isAttacking).value_or(TargetText{});
    }

    bool Says(const TargetText& _text, std::string_view _line)
    {
      return std::ranges::any_of(_text.lines, [&](const TargetText::Line& _l) { return _l.text == _line; });
    }

    float HeadingOfAim(const Helm& _helm, const BattleSnapshot& _state)
    {
      const XMFLOAT2& ship = _state.ship.flight.position;
      return std::atan2(_helm.AimPosition().y - ship.y, _helm.AimPosition().x - ship.x);
    }

  } // namespace

  TEST_CLASS(SelectionTests)
  {
  public:
    TEST_METHOD(AClickSelectsWhatIsBelowItOrNothing)
    {
      const BattleSnapshot state = NearTheWreck();
      Selection selection;
      selection.Step(state, {.clickPlace = XMFLOAT2{910.0F, -990.0F}});
      Assert::IsTrue(selection.Kind() == SelectedKind::Raider && selection.ContactIndex() == 0);
      // The find floats beside the wreck, so a click on it must not give the wreck.
      selection.Step(state, {.clickPlace = FIND_PLACES[0]});
      Assert::IsTrue(selection.Kind() == SelectedKind::Find && selection.Index() == 0);
      Assert::IsTrue(selection.ContactIndex() == NO_TARGET);
      selection.Step(state, {.clickPlace = WRECK_PLACE});
      Assert::IsTrue(selection.Kind() == SelectedKind::Wreck);
      selection.Step(state, {.clickPlace = DOCK_PLACE});
      Assert::IsTrue(selection.Kind() == SelectedKind::Outpost);
      selection.Step(state, {.clickPlace = XMFLOAT2{500.0F, 500.0F}});
      Assert::IsTrue(selection.Kind() == SelectedKind::Nothing);
    }

    TEST_METHOD(TabGoesAroundTheRaidersThatAreKnown)
    {
      BattleSnapshot state = NearTheWreck();
      Selection selection;
      for (const std::uint8_t expected : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{0}})
      {
        selection.Step(state, {.wantsNext = true});
        Assert::IsTrue(selection.ContactIndex() == expected);
      }
      state.contacts[0].state = ContactState::Destroyed;
      selection.Step(state, {});
      Assert::IsTrue(selection.Kind() == SelectedKind::Nothing);
    }

    TEST_METHOD(AtTheWrecksTabGoesAroundThemUntilARaiderComes)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story.power = Power::Full;
      state.story.Learn(Word::MadeBeds);
      state.story.raiderCount = 1;
      state.story.hasReadLog = true;
      state.story.trail = Trail::ListRead;
      state.ship.flight.position = {WRECKS_PLACE.x, WRECKS_PLACE.y + 165.0F};
      Selection selection;
      std::set<std::size_t> seen;
      for (std::size_t i = 0; i < DRIFTING_WRECK_COUNT; ++i)
      {
        selection.Step(state, {.wantsNext = true});
        Assert::IsTrue(selection.Kind() == SelectedKind::DriftingWreck && selection.ContactIndex() == NO_TARGET);
        seen.insert(selection.Index());
      }
      Assert::AreEqual(DRIFTING_WRECK_COUNT, seen.size());
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = WRECKS_PLACE};
      selection.Step(state, {.wantsNext = true});
      Assert::IsTrue(selection.ContactIndex() == 0);
    }

    TEST_METHOD(ACloserLookLastsUntilSomethingElseIsSelected)
    {
      const BattleSnapshot state = NearTheWreck();
      Selection selection;
      selection.Step(state, {.wantsCloserLook = true});
      Assert::IsFalse(selection.IsConsidering()); // At what?
      selection.Step(state, {.wantsNext = true, .wantsCloserLook = true});
      selection.Step(state, {});
      Assert::IsTrue(selection.IsConsidering());
      selection.Step(state, {.wantsNext = true});
      Assert::IsFalse(selection.IsConsidering());
    }

    TEST_METHOD(TheDetailsOfARaiderOpenAndCloseWithoutStoppingTheLook)
    {
      const BattleSnapshot state = NearTheWreck();
      Selection selection;
      selection.Step(state, {.wantsNext = true});
      Assert::IsFalse(selection.ShowsDetails());
      selection.Step(state, {.wantsCloserLook = true});
      selection.Step(state, {});
      Assert::IsTrue(selection.ShowsDetails() && selection.IsConsidering());
      selection.Step(state, {.wantsCloserLook = true});
      Assert::IsTrue(!selection.ShowsDetails() && selection.IsConsidering());
      selection.Step(state, {.wantsCloserLook = true});
      selection.Step(state, {.wantsNext = true});
      Assert::IsFalse(selection.ShowsDetails()); // The next one begins without them.
    }

    TEST_METHOD(TheWindowSaysOnlyWhatIsKnown)
    {
      BattleSnapshot state = NearTheWreck();
      Assert::IsFalse(DescribeSelected(state, {}).has_value());
      Selection selection;
      selection.Step(state, {.wantsNext = true});
      const TargetText stranger = Describe(state, selection);
      Assert::IsTrue(stranger.title == "Ram" && stranger.isSeeingYou == false && Says(stranger, "C: look closer"));
      Assert::IsTrue(!Says(stranger, "Open after its charge") && stranger.odds == Odds::Unknown);
      state.contacts[0].isUnderstood = true;
      state.contacts[0].isSeeingYou = true;
      state.contacts[0].noticeFraction = 0.5F;
      const TargetText watching = Describe(state, selection);
      Assert::IsTrue(watching.isSeeingYou == true && Says(watching, "Watches you"));
      state.contacts[0].noticeFraction = 1.0F;
      state.contacts[0].odds = Odds::Even;
      const TargetText known = Describe(state, selection);
      Assert::IsTrue(known.isSeeingYou == true && !Says(known, "Watches you"));
      Assert::IsTrue(Says(known, "Open after its charge") && known.lines[known.oddsLine].text == "Even fight");
      state.contacts[0].isSeeingYou = false; // Behind a rock.
      const TargetText searching = Describe(state, selection);
      Assert::IsTrue(searching.isSeeingYou == false && Says(searching, "Looks for you"));
      Assert::IsTrue(searching.lines[searching.oddsLine].text == "Even fight");
      selection.Step(state, {.wantsNext = true});
      const TargetText trace = Describe(state, selection);
      Assert::IsTrue(trace.title == "Something" && Says(trace, "Warm") && !trace.hullFraction.has_value() &&
                     !trace.isSeeingYou.has_value());
      state.contacts[1].motion = MotionTrait::UnderPower;
      Assert::IsTrue(Says(Describe(state, selection), "Warm, under power"));
    }

    TEST_METHOD(TheTargetWindowDoesNotSayTheCannonFiresWhileItWaits)
    {
      BattleSnapshot state = NearTheWreck();
      state.ship.flight.headingRadians = XM_PI; // The Ram is to the left of the ship.
      Selection selection;
      selection.Step(state, {.wantsNext = true});
      Assert::IsTrue(Says(Describe(state, selection, true), TextOf(TextId::TargetFires)));
      state.ship.cannonSeconds = 0.5F;
      Assert::IsTrue(Says(Describe(state, selection, true), TextOf(TextId::TargetReloading)));
      state.ship.abilities.sharedSeconds = 0.5F;
      Assert::IsTrue(Says(Describe(state, selection, true), TextOf(TextId::TargetSharedCooldown)));
      state.ship.isOverheated = true;
      Assert::IsTrue(Says(Describe(state, selection, true), TextOf(TextId::TargetHeatSlowed)));
      selection.Step(state, {.wantsNext = true});
      Assert::IsTrue(Says(Describe(state, selection, true), TextOf(TextId::TargetOutOfSight)));
    }

    TEST_METHOD(TheWindowSaysWhatARaiderCarries)
    {
      BattleSnapshot state;
      state.contacts[0] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .position = {100.0F, 0.0F}};
      Selection selection;
      selection.Step(state, {.wantsNext = true});
      Assert::IsFalse(Says(Describe(state, selection), "Carries 2 coils"));
      state.contacts[0].cargo = PartsCarriedBy(RaiderKind::Lurker, false); // The server knows who may be told.
      Assert::IsTrue(Says(Describe(state, selection), "Carries 2 coils"));
    }

    TEST_METHOD(TheNoseStaysUntilTheRightButtonIsHeld)
    {
      BattleSnapshot state = NearTheWreck();
      state.ship.flight.headingRadians = 1.0F;
      const XMFLOAT2 mouse{0.0F, -1000.0F};
      Helm helm;
      helm.Step(state, {.mousePlace = mouse});
      Assert::IsFalse(helm.IsAttacking());
      Assert::AreEqual(1.0F, HeadingOfAim(helm, state), 0.01F);
      // A push of the ship changes nothing about where the nose should be.
      state.ship.flight.headingRadians = 1.3F;
      helm.Step(state, {.mousePlace = mouse});
      Assert::AreEqual(1.0F, HeadingOfAim(helm, state), 0.01F);
      helm.Step(state, {.holdsRight = true, .mousePlace = mouse});
      Assert::IsTrue(helm.IsSteering());
      Assert::AreEqual(mouse.x, helm.AimPosition().x);
      helm.Step(state, {.mousePlace = mouse}); // Let go: it stays where it got to.
      Assert::AreEqual(1.3F, HeadingOfAim(helm, state), 0.01F);
    }

    TEST_METHOD(TheKeysTurnTheShipAndTheNoseStaysWhereTheyLetGo)
    {
      BattleSnapshot state = NearTheWreck();
      constexpr FlightInput RIGHT_AND_BACK{.brake = true, .slideRight = true};
      Helm helm;
      helm.Step(state, {});
      // As the server does it: the command says where to point, and the ship turns there.
      for (int i = 0; i < 60; ++i)
      {
        helm.Step(state, {.keys = RIGHT_AND_BACK});
        StepShipFlight(state.ship, {.input = {}, .aimPosition = helm.AimPosition()}, {});
      }
      const float turned = state.ship.flight.headingRadians;
      Assert::IsTrue(turned > 1.0F && turned < 1.8F); // Half a second is about a quarter of a turn.
      float furthest = turned;
      for (int i = 0; i < 60; ++i)
      {
        helm.Step(state, {});
        StepShipFlight(state.ship, {.input = {}, .aimPosition = helm.AimPosition()}, {});
        furthest = std::max(furthest, state.ship.flight.headingRadians);
      }
      Assert::AreEqual(furthest, state.ship.flight.headingRadians, 0.03F); // It does not swing back.
      Assert::IsTrue(furthest - turned < 0.15F);

      const FlightInput input = helm.InputFrom(RIGHT_AND_BACK, false);
      Assert::IsTrue(input.reverse && !input.brake && !input.slideRight);
      Assert::IsTrue(helm.InputFrom(RIGHT_AND_BACK, true).slideRight); // A burst goes to that side.
      helm.Step(state, {.holdsRight = true, .keys = RIGHT_AND_BACK});
      Assert::IsFalse(helm.InputFrom(RIGHT_AND_BACK, false).slideRight); // Nothing slides, also not while the mouse turns.
    }

    TEST_METHOD(TheAttackGoesOnUntilItIsSwitchedOffOrTheTargetIsGone)
    {
      BattleSnapshot state = NearTheWreck();
      Helm helm;
      helm.Step(state, {.switchesAttack = true, .targetIndex = 0});
      helm.Step(state, {.holdsRight = true, .targetIndex = 0});
      Assert::IsTrue(helm.IsAttacking() && helm.IsSteering());
      helm.Step(state, {.switchesAttack = true, .targetIndex = 0}); // The Raider is behind the ship, so this is not a wish to stop.
      Assert::IsTrue(helm.IsAttacking());
      state.ship.flight.headingRadians = XM_PI;
      helm.Step(state, {.switchesAttack = true, .targetIndex = 0});
      Assert::IsFalse(helm.IsAttacking());
      helm.Step(state, {.usesWeapon = true, .targetIndex = 0}); // Whoever fires the lance means it.
      helm.Step(state, {.usesWeapon = true, .targetIndex = 0});
      Assert::IsTrue(helm.IsAttacking());
      state.contacts[0].state = ContactState::Destroyed;
      helm.Step(state, {.targetIndex = 0});
      Assert::IsFalse(helm.IsAttacking());
    }

    TEST_METHOD(AnAttackOnNobodyDoesNotWaitForTheNextThingThatIsSelected)
    {
      const BattleSnapshot state = NearTheWreck();
      Helm helm;
      helm.Step(state, {.switchesAttack = true});
      Assert::IsTrue(helm.IsAttacking()); // For as long as the selection needs to find the nearest one.
      helm.Step(state, {});
      Assert::IsFalse(helm.IsAttacking());
    }

    TEST_METHOD(AttackingWithoutATargetTakesTheNearestInSight)
    {
      BattleSnapshot state = NearTheWreck();
      state.contacts[1].position = {1010.0F, -1000.0F}; // Nearer, but only a trace.
      Selection selection;
      selection.Step(state, {.wantsNearest = true});
      Assert::AreEqual(0, static_cast<int>(selection.ContactIndex()));
    }

    TEST_METHOD(TheWindowSaysWhyTheCannonIsSilent)
    {
      BattleSnapshot state = NearTheWreck();
      Selection selection;
      selection.Step(state, {.wantsNext = true});
      Assert::IsTrue(Says(Describe(state, selection, false), "1: attack"));
      Assert::IsTrue(Says(Describe(state, selection, true), "Turn the nose towards it"));
      state.ship.flight.headingRadians = XM_PI;
      Assert::IsTrue(Says(Describe(state, selection, true), "The guns fire"));
      state.contacts[0].position.x = 400.0F;
      Assert::IsTrue(Says(Describe(state, selection, true), "Too far for the guns"));
      state.contacts[0].state = ContactState::Trace;
      Assert::IsTrue(Says(Describe(state, selection, true), "Out of sight, the guns wait"));
      Assert::IsFalse(Says(Describe(state, selection, false), "1: attack"));
    }

    TEST_METHOD(TheWindowSaysWhetherAnotherOneWouldHear)
    {
      BattleSnapshot state = NearTheWreck();
      Selection selection;
      selection.Step(state, {.clickPlace = XMFLOAT2{910.0F, -990.0F}});
      const std::string_view wouldCall = TextOf(TextId::TargetWouldCall);
      const std::string_view isAlone = TextOf(TextId::TargetIsAlone);
      Assert::IsTrue(Says(Describe(state, selection), isAlone));
      state.contacts[0].wouldBringOthers = true;
      Assert::IsTrue(Says(Describe(state, selection), wouldCall) && !Says(Describe(state, selection), isAlone));
      // Who fights already, or has nobody to call, leaves the line out.
      state.contacts[0].wouldBringOthers = false;
      state.contacts[0].noticeFraction = 1.0F;
      Assert::IsFalse(Says(Describe(state, selection), isAlone));
      state.contacts[0].noticeFraction = 0.0F;
      state.contacts[1] = {};
      Assert::IsFalse(Says(Describe(state, selection), isAlone));
    }

    TEST_METHOD(ANewShipIsNotTurnedToWhereTheLostOneLooked)
    {
      BattleSnapshot state = NearTheWreck();
      Helm helm;
      state.ship.flight.headingRadians = 2.0F;
      helm.Step(state, {});
      state.ship.isPod = true; // It points where the ship did, and is steered away.
      state.ship.flight.headingRadians = 1.0F;
      helm.Step(state, {});
      state.ship.isPod = false;
      state.ship.flight.headingRadians = -0.5F;
      helm.Step(state, {});
      Assert::AreEqual(-0.5F, HeadingOfAim(helm, state), 0.01F);
    }
  };

} // namespace GameAppTests
