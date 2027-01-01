#include "pch.h"

#include "FlightModel.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  namespace
  {

    constexpr float STEP_SECONDS = 1.0F / 120.0F;

    ShipState Fly(ShipState _ship, const FlightInput& _input, float _seconds)
    {
      const auto steps = static_cast<int>(_seconds / STEP_SECONDS);
      for (int i = 0; i < steps; ++i)
      {
        StepFlight(_ship, _input, FlightTuning{}, STEP_SECONDS);
      }
      return _ship;
    }

    float SpeedOf(const ShipState& _ship)
    {
      return DirectX::XMVectorGetX(DirectX::XMVector2Length(DirectX::XMLoadFloat2(&_ship.velocity)));
    }

  } // namespace

  TEST_CLASS(FlightModelTests)
  {
  public:
    TEST_METHOD(ReverseBrakesFirstAndThenFliesBackwards)
    {
      constexpr FlightTuning TUNING;
      ShipState ship;
      ship.velocity = {TUNING.maxSpeedUnitsPerSecond, 0.0F};
      Assert::IsTrue(Fly(ship, {.reverse = true}, 0.3F).velocity.x > 0.0F);
      Assert::AreEqual(-TUNING.reverseUnitsPerSecond, Fly(ship, {.reverse = true}, 3.0F).velocity.x, 0.5F);
      Assert::AreEqual(0.0F, Fly(ship, {.brake = true, .reverse = true}, 3.0F).velocity.x, 0.5F);
    }

    TEST_METHOD(ThrustReachesTopSpeedAndNeverPassesIt)
    {
      const ShipState ship = Fly({}, {.thrust = true}, 5.0F);
      Assert::AreEqual(FlightTuning{}.maxSpeedUnitsPerSecond, SpeedOf(ship), 0.5F);
    }

    TEST_METHOD(BrakingStopsTheShipAndDoesNotReverseIt)
    {
      ShipState ship = Fly({}, {.thrust = true}, 2.0F);
      ship = Fly(ship, {.brake = true}, 2.0F);
      Assert::AreEqual(0.0F, SpeedOf(ship), 0.01F);
    }

    TEST_METHOD(TurningRightTurnsFromXTowardsY)
    {
      // On the screen X runs to the lower right and Y to the lower left, so this is clockwise.
      const ShipState ship = Fly({}, {.turn = 1.0F}, 0.2F);
      Assert::IsTrue(ship.headingRadians > 0.1F && ship.headingRadians < DirectX::XM_PIDIV2);
    }

    TEST_METHOD(SlidingRightKeepsTheNoseAndGoesTowardsY)
    {
      const ShipState ship = Fly({}, {.slideRight = true}, 0.5F);
      Assert::AreEqual(0.0F, ship.headingRadians);
      Assert::IsTrue(ship.position.y > 30.0F);
      Assert::AreEqual(0.0F, ship.position.x, 0.01F);
    }

    TEST_METHOD(SidewaysDriftDiesOutAndForwardSpeedMostlyStays)
    {
      // The nose points along X while the ship slides along both.
      ShipState ship;
      ship.velocity = {100.0F, 100.0F};
      ship = Fly(ship, {}, 1.0F);
      Assert::IsTrue(ship.velocity.y < 20.0F);
      Assert::IsTrue(ship.velocity.x > 70.0F);
    }
  };

} // namespace GameCommonTests
