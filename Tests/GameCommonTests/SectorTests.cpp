#include "pch.h"

#include "CombatShip.h"
#include "Sector.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace DirectX;

namespace GameCommonTests
{

  namespace
  {

    constexpr std::int64_t FAR_AWAY = 4'000'000'000'000'000'000;
    constexpr std::int64_t FIRST = std::numeric_limits<std::int64_t>::min();
    constexpr std::int64_t LAST = std::numeric_limits<std::int64_t>::max();

  } // namespace

  TEST_CLASS(SectorTests)
  {
  public:
    TEST_METHOD(ASlowShipFliesAsSmoothlyAtTheFarEndAsAtHome)
    {
      // One unit per second. A single float stands still at that speed long before it gets this far. Both keys to the side cancel each other,
      // and without a key the ship would brake.
      CombatShip home;
      CombatShip away;
      away.sector = {FAR_AWAY, -FAR_AWAY};
      for (CombatShip* ship : {&home, &away})
      {
        for (std::uint32_t i = 0; i < 10 * TICKS_PER_SECOND; ++i)
        {
          ship->flight.velocity = {1.0F, 0.0F};
          StepShipFlight(*ship, {.input = {.thrust = false, .slideLeft = true, .slideRight = true}}, {});
        }
      }
      Assert::IsTrue(home.flight.position.x > 8.0F);
      Assert::AreEqual(home.flight.position.x, away.flight.position.x, 0.0F);
    }

    TEST_METHOD(NobodyFeelsTheEdgeOfASector)
    {
      // The same flight with the edge in the middle of it and without. It points at a place on the other side all the time.
      CombatShip crossing;
      crossing.sector = {FAR_AWAY, 7};
      crossing.flight.position = {SECTOR_UNITS / 2.0F - 50.0F, 0.0F};
      CombatShip plain;
      plain.flight.position = {-50.0F, 0.0F};
      for (std::uint32_t i = 0; i < 2 * TICKS_PER_SECOND; ++i)
      {
        BattleCommand command{.input = {.thrust = true}, .aimPosition = {500.0F, 200.0F}, .burst = i == 30};
        StepShipFlight(plain, command, {});
        command.aimPosition.x += i < 60 ? SECTOR_UNITS / 2.0F : -SECTOR_UNITS / 2.0F; // Named from either side.
        StepShipFlight(crossing, command, {});
      }
      Assert::IsTrue(plain.flight.position.x > 50.0F);
      Assert::IsTrue(crossing.sector == Sector{FAR_AWAY + 1, 7});
      Assert::AreEqual(plain.flight.position.x, crossing.flight.position.x + SECTOR_UNITS / 2.0F, 0.2F);
      Assert::AreEqual(plain.flight.position.y, crossing.flight.position.y, 0.2F);
      Assert::AreEqual(plain.flight.headingRadians, crossing.flight.headingRadians, 0.001F);
    }

    TEST_METHOD(TheUniverseEndsAtTheLastSector)
    {
      Sector sector{LAST, FIRST};
      XMFLOAT2 place{40000.0F, -40000.0F};
      SettleIn(sector, place);
      Assert::IsTrue(sector == Sector{LAST, FIRST});
      Assert::AreEqual(SECTOR_UNITS / 2.0F, place.x, 0.0F);
      Assert::AreEqual(-SECTOR_UNITS / 2.0F, place.y, 0.0F);
    }

    TEST_METHOD(APlaceIsSeenFromEverySector)
    {
      const XMFLOAT2 place{12.345F, -6.789F};
      const XMFLOAT2 same = PlaceSeenFrom({FAR_AWAY, 3}, {FAR_AWAY, 3}, place);
      Assert::IsTrue(same.x == place.x && same.y == place.y);
      const XMFLOAT2 next = PlaceSeenFrom({FAR_AWAY, 3}, {FAR_AWAY + 1, 2}, place);
      Assert::AreEqual(SECTOR_UNITS + place.x, next.x, 0.01F);
      Assert::AreEqual(place.y - SECTOR_UNITS, next.y, 0.01F);
      // From one end of the universe to the other, and still a number that the screen can work with.
      const XMFLOAT2 end = PlaceSeenFrom({FIRST, LAST}, {LAST, FIRST}, place);
      Assert::AreEqual(FARTHEST_UNITS, end.x, 1.0F);
      Assert::AreEqual(-FARTHEST_UNITS, end.y, 1.0F);
    }
  };

} // namespace GameCommonTests
