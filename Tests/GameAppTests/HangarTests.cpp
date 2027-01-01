#include "pch.h"

#include "GameCanvas.h"
#include "HangarView.h"
#include "TestTextures.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    /// At the dock, with these at home.
    BattleSnapshot AtHome(std::initializer_list<FindKind> _stored)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = DOCK_PLACE;
      state.isDocked = true;
      state.story.power = Power::Full;
      state.story.caller = CallerState::WithSuri;
      for (const FindKind kind : _stored)
      {
        state.finds[static_cast<std::size_t>(kind)].state = FindState::Stored;
      }
      return state;
    }

  } // namespace

  TEST_CLASS(HangarTests)
  {
  public:
    TEST_METHOD(ItOpensWhenSomethingIsBroughtHomeAndClosesWhenTheShipLeaves)
    {
      HangarView hangar;
      BattleSnapshot state = AtHome({});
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

    TEST_METHOD(OnTheFirstEveningItWaitsForTheStory)
    {
      HangarView hangar;
      BattleSnapshot state = AtHome({FindKind::Plate});
      state.story.caller = CallerState::Aboard;
      state.hangarVisits = 1;
      static_cast<void>(hangar.Step(state, {}));
      Assert::IsFalse(hangar.IsOpen());
      hangar.Open();
      static_cast<void>(hangar.Step(state, {}));
      Assert::IsTrue(hangar.IsOpen());
    }

    TEST_METHOD(UpAndDownSkipWhatIsNotThereAndEnterAsksForTheChange)
    {
      HangarView hangar;
      BattleSnapshot state = AtHome({FindKind::Plate, FindKind::DeepShield});
      state.hangarVisits = 1;
      Assert::IsTrue(hangar.Step(state, {}) == NO_FIND);
      Assert::IsTrue(hangar.Selected() == FindKind::Plate);
      Assert::IsTrue(hangar.Step(state, {.goesDown = true}) == NO_FIND);
      Assert::IsTrue(hangar.Selected() == FindKind::DeepShield);
      Assert::IsTrue(hangar.Step(state, {.confirms = true}) == static_cast<std::uint8_t>(FindKind::DeepShield));
      static_cast<void>(hangar.Step(state, {.goesDown = true}));
      Assert::IsTrue(hangar.Selected() == FindKind::Plate);
      static_cast<void>(hangar.Step(state, {.goesUp = true}));
      Assert::IsTrue(hangar.Selected() == FindKind::DeepShield);
    }

    TEST_METHOD(TheButtonPutsTheChosenOneOnTheShip)
    {
      HangarView hangar;
      BattleSnapshot state = AtHome({FindKind::Plate});
      state.hangarVisits = 1;
      const auto button = HangarView::AreaOfFitting().Middle();
      Assert::IsTrue(hangar.Step(state, {.clickPixel = button}) == static_cast<std::uint8_t>(FindKind::Plate));
      state.finds[static_cast<std::size_t>(FindKind::Plate)].state = FindState::Unknown;
      Assert::IsTrue(hangar.Step(state, {.clickPixel = button}) == NO_FIND);
    }

    TEST_METHOD(WithNothingAtHomeThereIsNothingToChoose)
    {
      HangarView hangar;
      BattleSnapshot state = AtHome({});
      state.hangarVisits = 1;
      Assert::IsTrue(hangar.Step(state, {.goesDown = true, .confirms = true, .clickPixel = DirectX::XMINT2{60, 60}}) == NO_FIND);
      Assert::IsTrue(hangar.IsOpen() && !hangar.Selected().has_value());
    }

    TEST_METHOD(TheFirstClickChoosesAndTheSecondAsksForTheChange)
    {
      HangarView hangar;
      BattleSnapshot state = AtHome({FindKind::Scanner, FindKind::Plate});
      state.hangarVisits = 1;
      static_cast<void>(hangar.Step(state, {}));
      std::vector<std::uint8_t> answers;
      for (std::int32_t y = 0; y < 360; ++y) // Down the whole list, and only what is there answers.
      {
        const std::uint8_t first = hangar.Step(state, {.clickPixel = DirectX::XMINT2{60, y}});
        answers.push_back(first);
      }
      Assert::IsTrue(hangar.Selected() == FindKind::Plate);
      Assert::IsTrue(std::ranges::count(answers, static_cast<std::uint8_t>(FindKind::Plate)) > 5);
      Assert::IsTrue(std::ranges::count(answers, static_cast<std::uint8_t>(FindKind::Radiator)) == 0);
    }

    TEST_METHOD(EveryFindAtHomeHasItsPictureAndTheFittedOneACheckMark)
    {
      BattleSnapshot state = AtHome({FindKind::Plate, FindKind::Radiator});
      state.finds[static_cast<std::size_t>(FindKind::Plate)].state = FindState::Fitted;
      state.ship.fitted.Add(FindKind::Plate);
      HangarView hangar;
      hangar.Open();
      static_cast<void>(hangar.Step(state, {}));
      GameCanvas canvas(LoadTextures());
      hangar.Draw(canvas, state);
      const auto countOf = [&](const Neuron::SpriteRect& _icon)
      {
        return std::ranges::count_if(canvas.Sprites(),
                                     [&](const Neuron::Sprite& _sprite)
                                     {
                                       return _sprite.textureIndex == static_cast<std::uint32_t>(TextureId::MvpUi) &&
                                              _sprite.source.x == _icon.x && _sprite.source.y == _icon.y;
                                     });
      };
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const bool isAtHome = state.finds[i].state != FindState::Unknown;
        Assert::AreEqual(isAtHome ? 1 : 0, static_cast<int>(countOf(FIND_ICONS[i])));
      }
      Assert::AreEqual(1, static_cast<int>(countOf(FITTED_ICON)));
    }

    TEST_METHOD(WhatLightsUpIsWhatCanBeClicked)
    {
      const BattleSnapshot state = AtHome({FindKind::Scanner, FindKind::Plate});
      HangarView fresh;
      fresh.Open();
      static_cast<void>(fresh.Step(state, {}));
      HangarView other = fresh;
      static_cast<void>(other.Step(state, {.goesDown = true}));
      GameCanvas canvas(LoadTextures());
      other.Draw(canvas, state);
      const auto isLight = [](const Neuron::Sprite& _sprite) { return _sprite.x == 10 && _sprite.width == 200; };
      const auto light = std::ranges::find_if(canvas.Sprites(), isLight);
      Assert::IsTrue(light != canvas.Sprites().end());
      for (std::int32_t y = 0; y < 360; ++y)
      {
        HangarView hangar = fresh;
        static_cast<void>(hangar.Step(state, {.clickPixel = DirectX::XMINT2{60, y}}));
        const bool isLit = y >= light->y && y < light->y + light->height;
        Assert::AreEqual(isLit, hangar.Selected() == other.Selected());
      }
    }
  };

} // namespace GameAppTests
