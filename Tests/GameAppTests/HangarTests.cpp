#include "pch.h"

#include "HangarView.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

/// At the dock, with these at home.
Game::BattleSnapshot AtHome(std::initializer_list<Game::FindKind> _stored)
{
  Game::BattleSnapshot state;
  state.outcome = Game::Outcome::Fighting;
  state.ship.flight.position = Game::DOCK_PLACE;
  state.isDocked = true;
  for (const Game::FindKind kind : _stored)
  {
    state.finds[static_cast<std::size_t>(kind)].state = Game::FindState::Stored;
  }
  return state;
}

} // namespace

TEST_CLASS(HangarTests)
{
public:
  TEST_METHOD(ItOpensWhenSomethingIsBroughtHomeAndClosesWhenTheShipLeaves)
  {
    Game::HangarView hangar;
    Game::BattleSnapshot state = AtHome({});
    static_cast<void>(hangar.Step(state, {}));
    Assert::IsFalse(hangar.IsOpen());
    state.hangarVisits = 1;
    static_cast<void>(hangar.Step(state, {}));
    static_cast<void>(hangar.Step(state, {}));
    Assert::IsTrue(hangar.IsOpen());
    static_cast<void>(hangar.Step(state, {.leaves = true}));
    static_cast<void>(hangar.Step(state, {}));
    Assert::IsFalse(hangar.IsOpen()); // The same visit does not open it again.
    state.hangarVisits = 2;
    static_cast<void>(hangar.Step(state, {}));
    state.isDocked = false;
    static_cast<void>(hangar.Step(state, {}));
    Assert::IsFalse(hangar.IsOpen());
    state.isDocked = true;
    state.hangarVisits = 0; // Another game.
    static_cast<void>(hangar.Step(state, {}));
    Assert::IsFalse(hangar.IsOpen());
    hangar.Open(); // From the station.
    static_cast<void>(hangar.Step(state, {}));
    Assert::IsTrue(hangar.IsOpen());
  }

  TEST_METHOD(UpAndDownSkipWhatIsNotThereAndEnterAsksForTheChange)
  {
    Game::HangarView hangar;
    Game::BattleSnapshot state = AtHome({Game::FindKind::Plate, Game::FindKind::DeepShield});
    state.hangarVisits = 1;
    Assert::IsTrue(hangar.Step(state, {}) == Game::NO_FIND);
    Assert::IsTrue(hangar.Selected() == Game::FindKind::Plate);
    Assert::IsTrue(hangar.Step(state, {.goesDown = true}) == Game::NO_FIND);
    Assert::IsTrue(hangar.Selected() == Game::FindKind::DeepShield);
    Assert::IsTrue(hangar.Step(state, {.confirms = true}) == static_cast<std::uint8_t>(Game::FindKind::DeepShield));
    static_cast<void>(hangar.Step(state, {.goesDown = true}));
    Assert::IsTrue(hangar.Selected() == Game::FindKind::Plate);
    static_cast<void>(hangar.Step(state, {.goesUp = true}));
    Assert::IsTrue(hangar.Selected() == Game::FindKind::DeepShield);
  }

  TEST_METHOD(WithNothingAtHomeThereIsNothingToChoose)
  {
    Game::HangarView hangar;
    Game::BattleSnapshot state = AtHome({});
    state.hangarVisits = 1;
    Assert::IsTrue(hangar.Step(state, {.goesDown = true, .confirms = true, .clickPixel = DirectX::XMINT2{60, 60}}) == Game::NO_FIND);
    Assert::IsTrue(hangar.IsOpen() && !hangar.Selected().has_value());
  }

  TEST_METHOD(TheFirstClickChoosesAndTheSecondAsksForTheChange)
  {
    Game::HangarView hangar;
    Game::BattleSnapshot state = AtHome({Game::FindKind::Scanner, Game::FindKind::Plate});
    state.hangarVisits = 1;
    static_cast<void>(hangar.Step(state, {}));
    std::vector<std::uint8_t> answers;
    for (std::int32_t y = 0; y < 360; ++y) // Down the whole list, and only what is there answers.
    {
      const std::uint8_t first = hangar.Step(state, {.clickPixel = DirectX::XMINT2{60, y}});
      answers.push_back(first);
    }
    Assert::IsTrue(hangar.Selected() == Game::FindKind::Plate);
    Assert::IsTrue(std::ranges::count(answers, static_cast<std::uint8_t>(Game::FindKind::Plate)) > 5);
    Assert::IsTrue(std::ranges::count(answers, static_cast<std::uint8_t>(Game::FindKind::Radiator)) == 0);
  }
};

} // namespace GameAppTests
