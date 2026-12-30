#include "pch.h"

#include "FlightModel.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameTests
{

namespace
{

constexpr float STEP_SECONDS = 1.0F / 120.0F;

Game::ShipState Fly(Game::ShipState _ship, const Game::FlightInput& _input, Game::SteeringMode _mode, float _seconds)
{
  const auto steps = static_cast<int>(_seconds / STEP_SECONDS);
  for (int i = 0; i < steps; ++i)
  {
    Game::StepFlight(_ship, _input, _mode, Game::FlightTuning{}, STEP_SECONDS);
  }
  return _ship;
}

} // namespace

TEST_CLASS(FlightModelTests)
{
public:
  TEST_METHOD(ThrustReachesTopSpeedAndNeverPassesIt)
  {
    const Game::ShipState ship = Fly({}, {.up = true}, Game::SteeringMode::Ship, 5.0F);
    Assert::AreEqual(Game::FlightTuning{}.maxSpeedUnitsPerSecond, Game::Length(ship.velocity), 0.5F);
  }

  TEST_METHOD(BrakingStopsTheShipAndDoesNotReverseIt)
  {
    Game::ShipState ship = Fly({}, {.up = true}, Game::SteeringMode::Ship, 2.0F);
    ship = Fly(ship, {.down = true}, Game::SteeringMode::Ship, 2.0F);
    Assert::AreEqual(0.0F, Game::Length(ship.velocity), 0.01F);
  }

  TEST_METHOD(TurningRightIsClockwiseOnTheScreen)
  {
    const Game::ShipState ship = Fly({}, {.right = true}, Game::SteeringMode::Ship, 0.3F);
    const Game::Vector2 before = Game::WorldToScreen(Game::DirectionOf(0.0F));
    const Game::Vector2 after = Game::WorldToScreen(Game::DirectionOf(ship.headingRadians));
    // With Y pointing down, a positive cross product is a clockwise turn.
    Assert::IsTrue(before.x * after.y - before.y * after.x > 0.0F);
  }

  TEST_METHOD(ScreenSteeringPointsTheNoseWhereTheKeysSay)
  {
    for (const int across : {-1, 0, 1})
    {
      for (const int along : {-1, 0, 1})
      {
        if (across == 0 && along == 0)
        {
          continue;
        }
        const Game::FlightInput input{.up = along < 0, .down = along > 0, .left = across < 0, .right = across > 0};
        const Game::ShipState ship = Fly({}, input, Game::SteeringMode::Screen, 3.0F);
        const Game::Vector2 nose = Game::WorldToScreen(Game::DirectionOf(ship.headingRadians));
        const float wanted = std::atan2(static_cast<float>(along), static_cast<float>(across));
        Assert::AreEqual(0.0F, Game::AngleBetween(wanted, std::atan2(nose.y, nose.x)), 0.03F);
        Assert::IsTrue(Game::Length(ship.velocity) > 100.0F);
      }
    }
  }

  TEST_METHOD(CoastingTurnsWithoutThrust)
  {
    const Game::ShipState ship = Fly({}, {.left = true, .coast = true}, Game::SteeringMode::Screen, 2.0F);
    Assert::AreEqual(0.0F, Game::Length(ship.velocity), 0.01F);
    Assert::IsFalse(ship.isThrusting);
  }

  TEST_METHOD(ScreenAndWorldAreEachOthersInverse)
  {
    const Game::Vector2 there = Game::ScreenToWorld(Game::WorldToScreen({37.0F, -12.0F}));
    Assert::AreEqual(37.0F, there.x, 0.001F);
    Assert::AreEqual(-12.0F, there.y, 0.001F);
  }
};

} // namespace GameTests
