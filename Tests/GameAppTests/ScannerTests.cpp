#include "pch.h"

#include "GameCanvas.h"
#include "Scanner.h"
#include "TestTextures.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;
using namespace DirectX;

namespace GameAppTests
{

  namespace
  {

    BattleSnapshot Flying()
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = {3000.0F, 3000.0F}; // Far from the station and from everything else.
      return state;
    }

    std::vector<Sprite> Drawn(GameCanvas& _canvas, const BattleSnapshot& _state)
    {
      const std::size_t before = _canvas.Sprites().size();
      AddScanner(_canvas, _state, {});
      const auto all = _canvas.Sprites();
      return {all.begin() + static_cast<std::ptrdiff_t>(before), all.end()};
    }

    std::size_t PixelsOf(const std::vector<Sprite>& _sprites, Tint _tint)
    {
      return static_cast<std::size_t>(std::ranges::count_if(
        _sprites, [&](const Sprite& _sprite)
        { return _sprite.tint.red == _tint.red && _sprite.tint.green == _tint.green && _sprite.tint.blue == _tint.blue; }));
    }

  } // namespace

  TEST_CLASS(ScannerTests)
  {
  public:
    TEST_METHOD(ItShowsOnlyWhatTheCommanderKnows)
    {
      const GameTextures textures = LoadTextures();
      GameCanvas canvas(textures);
      BattleSnapshot state = Flying();
      const XMFLOAT2 ship = state.ship.flight.position;
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Unknown, .position = {ship.x + 100.0F, ship.y}};
      state.contacts[1] = {.kind = RaiderKind::Ram, .state = ContactState::Destroyed, .position = {ship.x, ship.y + 100.0F}};
      Assert::AreEqual(std::size_t{0}, PixelsOf(Drawn(canvas, state), ENEMY_COLOR));
      Assert::AreEqual(std::size_t{0}, PixelsOf(Drawn(canvas, state), WARM_COLOR));
      state.contacts[0].state = ContactState::Seen;
      Assert::AreEqual(std::size_t{5}, PixelsOf(Drawn(canvas, state), ENEMY_COLOR));
      // One that got lost has another color, and another shape as well.
      state.contacts[0].state = ContactState::LastKnown;
      Assert::AreEqual(std::size_t{0}, PixelsOf(Drawn(canvas, state), ENEMY_COLOR));
      Assert::AreEqual(std::size_t{4}, PixelsOf(Drawn(canvas, state), WARM_COLOR));
    }

    TEST_METHOD(ItLiesAsTheRegionLiesAndEndsAtItsReach)
    {
      const GameTextures textures = LoadTextures();
      GameCanvas canvas(textures);
      BattleSnapshot state = Flying();
      const XMFLOAT2 ship = state.ship.flight.position;
      const auto middleOf = [&](float _x, float _y)
      {
        state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {ship.x + _x, ship.y + _y}};
        auto sprites = Drawn(canvas, state);
        std::erase_if(sprites, [](const Sprite& _sprite) { return _sprite.tint.red != ENEMY_COLOR.red; });
        Assert::AreEqual(std::size_t{5}, sprites.size());
        for (const Sprite& sprite : sprites)
        {
          Assert::IsTrue(SCANNER_AREA.Contains({sprite.x, sprite.y}));
        }
        return XMINT2{sprites[2].x, sprites[2].y}; // The one in the middle of the cross.
      };
      const XMINT2 middle = SCANNER_AREA.Middle();
      const XMINT2 alongX = middleOf(300.0F, 0.0F); // To the lower right on the screen, two pixels across for one down.
      Assert::IsTrue(alongX.x > middle.x && alongX.y > middle.y);
      Assert::IsTrue(std::abs(alongX.x - middle.x - 2 * (alongX.y - middle.y)) <= 1);
      const XMINT2 alongY = middleOf(0.0F, 300.0F);
      Assert::AreEqual(middle.x - alongY.x, alongX.x - middle.x);
      Assert::AreEqual(alongY.y, alongX.y);

      state.contacts[0].position = {ship.x + SCANNER_REACH_UNITS, ship.y};
      Assert::AreEqual(std::size_t{0}, PixelsOf(Drawn(canvas, state), ENEMY_COLOR));
    }

    TEST_METHOD(OnTheFirstEveningItWaitsForSomethingToFind)
    {
      BattleSnapshot state = Flying();
      Assert::IsTrue(ShowsScanner(state, false));
      Assert::IsFalse(ShowsScanner(state, true));
      state.contacts[2].state = ContactState::Trace;
      Assert::IsTrue(ShowsScanner(state, true));
      state.ship.isPod = true;
      Assert::IsFalse(ShowsScanner(state, false));
      state.ship.isPod = false;
      state.outcome = Outcome::Lost;
      Assert::IsFalse(ShowsScanner(state, false));
    }
  };

} // namespace GameAppTests
