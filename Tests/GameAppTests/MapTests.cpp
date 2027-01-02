#include "pch.h"

#include "ExploredRegion.h"
#include "MapView.h"
#include "TestTexts.h"
#include "TestTextures.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace Neuron;

namespace GameAppTests
{

  namespace
  {

    BattleSnapshot InFlightAt(const DirectX::XMFLOAT2& _place)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = _place;
      return state;
    }

    /// Whether the picture has a bar or a letter of this color.
    bool HasColor(std::span<const Sprite> _frame, Tint _tint)
    {
      return std::ranges::any_of(
        _frame, [&](const Sprite& _sprite)
        { return _sprite.tint.red == _tint.red && _sprite.tint.green == _tint.green && _sprite.tint.blue == _tint.blue; });
    }

  } // namespace

  TEST_CLASS(MapTests)
  {
  public:
    TEST_METHOD(WhatTheShipFliesPastGetsLightAndTheRestStaysDark)
    {
      ExploredRegion explored;
      explored.Step(InFlightAt(DOCK_PLACE));
      Assert::IsTrue(explored.Has(DOCK_PLACE) && explored.Has(OUTPOST_PLACE));
      Assert::IsFalse(explored.Has(WRECK_PLACE));
      explored.Step(InFlightAt(WRECK_PLACE));
      Assert::IsTrue(explored.Has(WRECK_PLACE) && explored.Has(DOCK_PLACE));
      Assert::IsFalse(explored.Has({550.0F, -500.0F})); // Halfway, where nobody was.
      Assert::IsFalse(explored.Has({1.0e9F, 1.0e9F}));
    }

    TEST_METHOD(NothingIsExploredInTheStationOrOutsideTheRegion)
    {
      ExploredRegion explored;
      BattleSnapshot state = InFlightAt(DOCK_PLACE);
      state.isDocked = true;
      explored.Step(state);
      state.isDocked = false;
      state.ship.sector.x = 1;
      explored.Step(state);
      state.ship.sector.x = 0;
      state.ship.flight.position = {30000.0F, 30000.0F};
      explored.Step(state);
      Assert::IsTrue(explored == ExploredRegion{});
    }

    TEST_METHOD(TheTextGivesBackWhatWasExplored)
    {
      ExploredRegion explored;
      explored.Step(InFlightAt(WRECK_PLACE));
      const std::string text = explored.ToText();
      Assert::IsTrue(ExploredRegion::FromText(text) == explored);
      for (const std::string& broken :
           {std::string{}, std::string("{}"), text.substr(0, text.size() / 2), "[" + text + "]",
            std::string("{\"version\": 1, \"rows\": [\"0\"]}"), std::string(text).replace(text.find('f'), 1, "x")})
      {
        Assert::IsFalse(ExploredRegion::FromText(broken).has_value());
      }
    }

    TEST_METHOD(ItOpensAndClosesInFlightAndNotInTheStation)
    {
      MapView map(LoadTextures());
      BattleSnapshot state = InFlightAt(DOCK_PLACE);
      map.Step(state, {.toggles = true});
      Assert::IsTrue(map.IsOpen());
      map.Step(state, {});
      Assert::IsTrue(map.IsOpen());
      map.Step(state, {.toggles = true});
      Assert::IsFalse(map.IsOpen());
      map.Step(state, {.toggles = true});
      map.Step(state, {.closes = true});
      Assert::IsFalse(map.IsOpen());
      map.Step(state, {.toggles = true});
      state.isDocked = true;
      map.Step(state, {});
      Assert::IsFalse(map.IsOpen());
      map.Step(state, {.toggles = true});
      Assert::IsFalse(map.IsOpen());
    }

    TEST_METHOD(ItClosesWhenARaiderAttacksAndCanBeOpenedAgain)
    {
      MapView map(LoadTextures());
      BattleSnapshot state = InFlightAt(DOCK_PLACE);
      state.contacts[0] = {.state = ContactState::Seen, .isSeeingYou = true, .noticeFraction = 0.5F};
      map.Step(state, {.toggles = true});
      map.Step(state, {});
      Assert::IsTrue(map.IsOpen()); // It only watches.
      state.contacts[0].noticeFraction = 1.0F;
      map.Step(state, {});
      Assert::IsFalse(map.IsOpen());
      map.Step(state, {.toggles = true});
      map.Step(state, {});
      Assert::IsTrue(map.IsOpen());
      state.ship.sinceHurtSeconds = 0.0F; // A hit, also from somebody out of sight.
      map.Step(state, {});
      Assert::IsFalse(map.IsOpen());
    }

    TEST_METHOD(APlaceIsNamedOnceItIsFound)
    {
      MapView map(LoadTextures());
      const ExploredRegion explored;
      BattleSnapshot state = InFlightAt(DOCK_PLACE);
      const auto spriteCount = [&] { return map.Build(state, explored, {}).size(); };
      const std::size_t before = spriteCount();
      for (std::size_t i = 0; i < WRECK_FIND_COUNT; ++i)
      {
        state.finds[i] = {.state = FindState::Floating, .position = FIND_PLACES[i]};
      }
      const std::size_t found = spriteCount();
      Assert::IsTrue(found > before);
      state.finds[0].position = {300.0F, 300.0F}; // Somebody dropped it there.
      Assert::IsTrue(spriteCount() > found);
    }

    TEST_METHOD(TheHidingPlaceIsNamedOnceTheCommanderHasSeenIt)
    {
      MapView map(LoadTextures());
      const ExploredRegion explored;
      BattleSnapshot state = InFlightAt(DOCK_PLACE);
      state.story.trail = Trail::RaiderGotAway;
      Assert::IsFalse(HasColor(map.Build(state, explored, {}), ENEMY_COLOR));
      state.story.trail = Trail::WarrenSeen; // Also for somebody who was never in the wreck.
      Assert::IsTrue(HasColor(map.Build(state, explored, {}), ENEMY_COLOR));
    }

    TEST_METHOD(TheMapShowsWhereTheCourierWent)
    {
      MapView map(LoadTextures());
      const ExploredRegion explored;
      BattleSnapshot state = InFlightAt(DOCK_PLACE);
      state.story.power = Power::Full;
      state.story.Learn(Word::MadeBeds);
      state.story.raiderCount = 1;
      state.story.hasReadLog = true;
      const auto spriteCount = [&](Trail _trail)
      {
        state.story.trail = _trail;
        return map.Build(state, explored, {}).size();
      };
      Assert::IsTrue(spriteCount(Trail::ListRead) > spriteCount(Trail::CourierTowed)); // With the line, and with what Ines says.
      Assert::IsTrue(spriteCount(Trail::CourierTowed) > spriteCount(Trail::CourierSent));
    }

    TEST_METHOD(ARockShowsOnlyWhereSomebodyWas)
    {
      constexpr Tint ROCK_COLOR{150, 140, 138, 255};
      MapView map(LoadTextures());
      const BattleSnapshot state = InFlightAt(WRECK_PLACE);
      ExploredRegion explored;
      Assert::IsFalse(HasColor(map.Build(state, explored, {}), ROCK_COLOR));
      explored.Step(state);
      Assert::IsTrue(HasColor(map.Build(state, explored, {}), ROCK_COLOR));
    }

    TEST_METHOD(EveryPlaceAndAWholeKnownRegionFitOnTheScreen)
    {
      constexpr std::array<DirectX::XMFLOAT2, 4> FAR_AWAY{{{9000.0F, 0.0F}, {-9000.0F, 0.0F}, {9000.0F, 9000.0F}, {-9000.0F, -9000.0F}}};
      MapView map(LoadTextures());
      ExploredRegion explored;
      for (int x = -2000; x <= 2000; x += 100)
      {
        for (int y = -2000; y <= 2000; y += 100)
        {
          explored.Step(InFlightAt({static_cast<float>(x), static_cast<float>(y)}));
        }
      }
      for (const DirectX::XMFLOAT2& place : FAR_AWAY)
      {
        for (const Sprite& sprite : map.Build(InFlightAt(place), explored, {CENTER_X, CENTER_Y}))
        {
          Assert::IsTrue(sprite.x >= 0 && sprite.y >= 0 && sprite.x + sprite.width <= SCREEN_WIDTH &&
                         sprite.y + sprite.height <= SCREEN_HEIGHT);
        }
      }
      constexpr std::size_t MAX_SPRITES = 8192; // Of the renderer.
      Assert::IsTrue(map.Build(InFlightAt({}), explored, {}).size() < MAX_SPRITES / 2);
    }
  };

} // namespace GameAppTests
