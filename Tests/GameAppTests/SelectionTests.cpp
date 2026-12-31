#include "pch.h"

#include "Helm.h"
#include "Selection.h"
#include "TargetTexts.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

/// Near the wreck, with a Ram in sight and something warm behind a rock.
Game::BattleSnapshot NearTheWreck()
{
  Game::BattleSnapshot state;
  state.outcome = Game::Outcome::Fighting;
  state.ship.flight.position = {1000.0F, -1000.0F};
  state.contacts[0] = {
    .kind = Game::RaiderKind::Ram, .state = Game::ContactState::Seen, .position = {900.0F, -1000.0F}, .hullFraction = 0.5F};
  state.contacts[1] = {.state = Game::ContactState::Trace, .position = {1000.0F, -700.0F}, .heat = Game::HeatTrait::Warm};
  state.finds[0] = {.state = Game::FindState::Floating, .position = Game::FIND_PLACES[0]};
  return state;
}

/// The text of the window, or an empty one when there is no window.
Game::TargetText Describe(const Game::BattleSnapshot& _state, const Game::Selection& _selection, bool _areGunsLive = false)
{
  return Game::DescribeSelected(_state, _selection, _areGunsLive).value_or(Game::TargetText{});
}

bool Says(const Game::TargetText& _text, std::string_view _line)
{
  return std::ranges::any_of(_text.lines, [&](const Game::TargetText::Line& _l) { return _l.text == _line; });
}

float HeadingOfAim(const Game::Helm& _helm, const Game::BattleSnapshot& _state)
{
  const DirectX::XMFLOAT2& ship = _state.ship.flight.position;
  return std::atan2(_helm.AimPosition().y - ship.y, _helm.AimPosition().x - ship.x);
}

} // namespace

TEST_CLASS(SelectionTests)
{
public:
  TEST_METHOD(AClickSelectsWhatIsBelowItOrNothing)
  {
    const Game::BattleSnapshot state = NearTheWreck();
    Game::Selection selection;
    selection.Step(state, {.clickPlace = DirectX::XMFLOAT2{910.0F, -990.0F}});
    Assert::IsTrue(selection.Kind() == Game::SelectedKind::Raider && selection.ContactIndex() == 0);
    // The find floats beside the wreck, so a click on it must not give the wreck.
    selection.Step(state, {.clickPlace = Game::FIND_PLACES[0]});
    Assert::IsTrue(selection.Kind() == Game::SelectedKind::Find && selection.Index() == 0);
    Assert::IsTrue(selection.ContactIndex() == Game::NO_TARGET);
    selection.Step(state, {.clickPlace = Game::WRECK_PLACE});
    Assert::IsTrue(selection.Kind() == Game::SelectedKind::Wreck);
    selection.Step(state, {.clickPlace = Game::DOCK_PLACE});
    Assert::IsTrue(selection.Kind() == Game::SelectedKind::Outpost);
    selection.Step(state, {.clickPlace = DirectX::XMFLOAT2{500.0F, 500.0F}});
    Assert::IsTrue(selection.Kind() == Game::SelectedKind::Nothing);
  }

  TEST_METHOD(TabGoesAroundTheRaidersThatAreKnown)
  {
    Game::BattleSnapshot state = NearTheWreck();
    Game::Selection selection;
    for (const std::uint8_t expected : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{0}})
    {
      selection.Step(state, {.wantsNext = true});
      Assert::IsTrue(selection.ContactIndex() == expected);
    }
    state.contacts[0].state = Game::ContactState::Destroyed;
    selection.Step(state, {});
    Assert::IsTrue(selection.Kind() == Game::SelectedKind::Nothing);
  }

  TEST_METHOD(ACloserLookLastsUntilSomethingElseIsSelected)
  {
    const Game::BattleSnapshot state = NearTheWreck();
    Game::Selection selection;
    selection.Step(state, {.wantsCloserLook = true});
    Assert::IsFalse(selection.IsConsidering()); // At what?
    selection.Step(state, {.wantsNext = true, .wantsCloserLook = true});
    selection.Step(state, {});
    Assert::IsTrue(selection.IsConsidering());
    selection.Step(state, {.wantsNext = true});
    Assert::IsFalse(selection.IsConsidering());
  }

  TEST_METHOD(TheWindowSaysOnlyWhatIsKnown)
  {
    Game::BattleSnapshot state = NearTheWreck();
    Assert::IsFalse(Game::DescribeSelected(state, {}).has_value());
    Game::Selection selection;
    selection.Step(state, {.wantsNext = true});
    const Game::TargetText stranger = Describe(state, selection);
    Assert::IsTrue(stranger.title == "Ram" && Says(stranger, "Has not seen you") && Says(stranger, "C: look closer"));
    Assert::IsTrue(!Says(stranger, "Armored in front") && stranger.odds == Game::Odds::Unknown);
    state.contacts[0].isUnderstood = true;
    state.contacts[0].isSeeingYou = true;
    state.contacts[0].noticeFraction = 0.5F;
    Assert::IsTrue(Says(Describe(state, selection), "Watches you"));
    state.contacts[0].noticeFraction = 1.0F;
    state.contacts[0].odds = Game::Odds::Even;
    const Game::TargetText known = Describe(state, selection);
    Assert::IsTrue(Says(known, "Sees you") && Says(known, "Armored in front") && Says(known, "Even fight"));
    selection.Step(state, {.wantsNext = true});
    const Game::TargetText trace = Describe(state, selection);
    Assert::IsTrue(trace.title == "Something" && Says(trace, "Warm") && !trace.hullFraction.has_value());
    state.contacts[1].motion = Game::MotionTrait::UnderPower;
    Assert::IsTrue(Says(Describe(state, selection), "Warm, under power"));
  }

  TEST_METHOD(WithSafeGunsTheNoseStaysUntilTheRightButtonIsHeld)
  {
    Game::BattleSnapshot state = NearTheWreck();
    state.ship.flight.headingRadians = 1.0F;
    const DirectX::XMFLOAT2 mouse{0.0F, -1000.0F};
    Game::Helm helm;
    helm.Step(state, {.mousePlace = mouse});
    Assert::IsFalse(helm.AreGunsLive());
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

  TEST_METHOD(QSwitchesTheGunsButNotWhileTheRightButtonIsHeld)
  {
    Game::BattleSnapshot state = NearTheWreck();
    state.scenario = Game::Scenario::FightOnly;
    Game::Helm helm;
    helm.Step(state, {});
    Assert::IsTrue(helm.AreGunsLive() && helm.IsSteering() && !helm.IsMouseFree()); // This fight begins as it always did.
    helm.Step(state, {.switchesGuns = true, .holdsRight = true});                   // The lance is charging, and letting go would fire it.
    Assert::IsTrue(helm.AreGunsLive());
    helm.Step(state, {.switchesGuns = true});
    Assert::IsTrue(!helm.AreGunsLive() && helm.IsMouseFree());
  }

  TEST_METHOD(WithGunnersTheKeysTurnTheShipAndTheNoseStaysWhereTheyLetGo)
  {
    Game::BattleSnapshot state = NearTheWreck();
    constexpr Game::FlightInput RIGHT_AND_BACK{.brake = true, .slideRight = true};
    Game::Helm helm;
    helm.Step(state, {});
    // As the server does it: the command says where to point, and the ship turns there.
    for (int i = 0; i < 60; ++i)
    {
      helm.Step(state, {.keys = RIGHT_AND_BACK});
      Game::StepShipFlight(state.ship, {.input = {}, .aimPosition = helm.AimPosition()}, {});
    }
    const float turned = state.ship.flight.headingRadians;
    Assert::IsTrue(turned > 1.0F && turned < 1.8F); // Half a second is about a quarter of a turn.
    float furthest = turned;
    for (int i = 0; i < 60; ++i)
    {
      helm.Step(state, {});
      Game::StepShipFlight(state.ship, {.input = {}, .aimPosition = helm.AimPosition()}, {});
      furthest = std::max(furthest, state.ship.flight.headingRadians);
    }
    Assert::AreEqual(furthest, state.ship.flight.headingRadians, 0.03F); // It does not swing back.
    Assert::IsTrue(furthest - turned < 0.15F);

    const Game::FlightInput input = helm.InputFrom(RIGHT_AND_BACK, false);
    Assert::IsTrue(input.reverse && !input.brake && !input.slideRight);
    Assert::IsTrue(helm.InputFrom(RIGHT_AND_BACK, true).slideRight); // A burst goes to that side.
    helm.Step(state, {.holdsRight = true, .keys = RIGHT_AND_BACK});
    Assert::IsFalse(helm.InputFrom(RIGHT_AND_BACK, false).slideRight); // Nothing slides, also not while the mouse turns.
  }

  TEST_METHOD(InTheFightWithTheMouseTheKeysAreWhatTheyWere)
  {
    Game::BattleSnapshot state = NearTheWreck();
    state.scenario = Game::Scenario::FightOnly;
    Game::Helm helm;
    helm.Step(state, {.keys = {.slideLeft = true}});
    const Game::FlightInput input = helm.InputFrom({.brake = true, .slideLeft = true}, false);
    Assert::IsTrue(input.brake && !input.reverse && input.slideLeft);
  }

  TEST_METHOD(WithGunnersTheMouseStaysFreeAndTheGunsStopWithTheirTarget)
  {
    Game::BattleSnapshot state = NearTheWreck();
    Game::Helm helm;
    helm.Step(state, {.switchesGuns = true, .targetIndex = 0});
    Assert::IsTrue(helm.AreGunsLive() && helm.IsMouseFree() && !helm.IsSteering());
    helm.Step(state, {.holdsRight = true, .targetIndex = 0});
    Assert::IsTrue(helm.IsSteering());
    state.contacts[0].state = Game::ContactState::Destroyed;
    helm.Step(state, {.targetIndex = 0});
    Assert::IsFalse(helm.AreGunsLive());
  }

  TEST_METHOD(TheHeavyShotWaitsUntilTheTargetIsInFrontOfTheGuns)
  {
    Game::BattleSnapshot state = NearTheWreck(); // The nose points along +X, and the Ram is behind it.
    Game::Helm helm;
    helm.Step(state, {.wantsHeavyShot = true}); // At nothing.
    Assert::IsFalse(helm.IsCharging());
    helm.Step(state, {.wantsHeavyShot = true, .targetIndex = 0});
    Assert::IsTrue(helm.IsCharging() && helm.AreGunsLive());
    state.ship.lanceSeconds = 10.0F;
    helm.Step(state, {.targetIndex = 0});
    Assert::IsTrue(helm.IsCharging());
    state.ship.flight.headingRadians = DirectX::XM_PI;
    helm.Step(state, {.targetIndex = 0});
    Assert::IsFalse(helm.IsCharging());
  }

  TEST_METHOD(OpeningFireWithoutATargetTakesTheNearestInSight)
  {
    Game::BattleSnapshot state = NearTheWreck();
    state.contacts[1].position = {1010.0F, -1000.0F}; // Nearer, but only a trace.
    Game::Selection selection;
    selection.Step(state, {.wantsNearest = true});
    Assert::AreEqual(0, static_cast<int>(selection.ContactIndex()));
  }

  TEST_METHOD(TheWindowSaysWhyTheGunsAreSilent)
  {
    Game::BattleSnapshot state = NearTheWreck();
    Game::Selection selection;
    selection.Step(state, {.wantsNext = true});
    Assert::IsTrue(Says(Describe(state, selection, false), "Q: open fire"));
    Assert::IsTrue(Says(Describe(state, selection, true), "Turn the nose towards it"));
    state.ship.flight.headingRadians = DirectX::XM_PI;
    Assert::IsTrue(Says(Describe(state, selection, true), "The guns fire"));
    state.contacts[0].position.x = 400.0F;
    Assert::IsTrue(Says(Describe(state, selection, true), "Too far for the guns"));
    state.contacts[0].state = Game::ContactState::Trace;
    Assert::IsTrue(Says(Describe(state, selection, true), "Out of sight, the guns wait"));
    Assert::IsFalse(Says(Describe(state, selection, false), "Q: open fire"));
  }

  TEST_METHOD(ANewShipIsNotTurnedToWhereTheLostOneLooked)
  {
    Game::BattleSnapshot state = NearTheWreck();
    Game::Helm helm;
    state.ship.flight.headingRadians = 2.0F;
    helm.Step(state, {});
    state.outcome = Game::Outcome::Lost;
    helm.Step(state, {});
    state.outcome = Game::Outcome::Fighting;
    state.ship.flight.headingRadians = -0.5F;
    helm.Step(state, {});
    Assert::AreEqual(-0.5F, HeadingOfAim(helm, state), 0.01F);
  }
};

} // namespace GameAppTests
