#include "pch.h"

#include "FlightCourse.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameTests
{

namespace
{

constexpr float STEP_SECONDS = 1.0F / 120.0F;

/// The direction to fly in: towards the beacon, pushed aside by every rock that is close.
Game::Vector2 SteerAround(const Game::FlightCourse& _course)
{
  const Game::Vector2 here = _course.Ship().position;
  const Game::Vector2 toBeacon = _course.BeaconPosition(_course.ScannedCount()) - here;
  const float distance = Game::Length(toBeacon);
  Game::Vector2 wanted = toBeacon * (1.0F / distance);
  for (const Game::Rock& rock : _course.Rocks())
  {
    const Game::Vector2 away = here - rock.position;
    const float gap = Game::Length(away) - rock.radiusUnits - Game::FlightCourse::SHIP_RADIUS_UNITS;
    if (gap < 45.0F)
    {
      const Game::Vector2 push = away * (1.0F / Game::Length(away));
      const Game::Vector2 around{-push.y, push.x}; // A little sideways as well, or it stops head-on.
      wanted = wanted + (push + around * 0.6F) * (0.9F * (1.0F - std::max(gap, 0.0F) / 45.0F));
    }
  }
  return wanted;
}

/// A plain pilot, only good enough to prove that the course can be flown with these keys.
Game::FlightInput Pilot(const Game::FlightCourse& _course)
{
  const Game::ShipState& ship = _course.Ship();
  const Game::Vector2 toBeacon = _course.BeaconPosition(_course.ScannedCount()) - ship.position;
  const bool isNear = Game::Length(toBeacon) < Game::FlightCourse::SCAN_RANGE_UNITS * 0.8F;
  const Game::Vector2 wanted = isNear ? toBeacon : SteerAround(_course);
  Game::FlightInput input;
  if (_course.Steering() == Game::SteeringMode::Ship)
  {
    const float error = Game::AngleBetween(ship.headingRadians, std::atan2(wanted.y, wanted.x));
    input.right = error > 0.06F;
    input.left = error < -0.06F;
    input.up = !isNear && std::abs(error) < 0.7F;
    input.down = isNear;
    return input;
  }
  // Eight directions only, exactly what a keyboard can say.
  const Game::Vector2 screen = Game::WorldToScreen(wanted);
  const float size = Game::Length(screen);
  constexpr float DIAGONAL = 0.38F;
  input.right = screen.x > size * DIAGONAL;
  input.left = screen.x < -size * DIAGONAL;
  input.down = screen.y > size * DIAGONAL;
  input.up = screen.y < -size * DIAGONAL;
  return input;
}

void FinishCourse(Game::FlightCourse& _course)
{
  constexpr int MOST_STEPS = 240 * 120; // Four minutes.
  for (int i = 0; i < MOST_STEPS && !_course.IsFinished(); ++i)
  {
    _course.Step(Pilot(_course), STEP_SECONDS);
  }
}

} // namespace

TEST_CLASS(FlightCourseTests)
{
public:
  TEST_METHOD(BothWaysOfSteeringCanFinishTheCourse)
  {
    Game::FlightCourse course;
    FinishCourse(course);
    Assert::IsTrue(course.IsFinished(), L"Steering 1 did not finish.");
    course.SwitchSteering();
    Assert::AreEqual(std::size_t{0}, course.ScannedCount());
    FinishCourse(course);
    Assert::IsTrue(course.IsFinished(), L"Steering 2 did not finish.");
    Assert::IsTrue(course.BestSeconds(Game::SteeringMode::Ship) > 0.0F);
    Assert::IsTrue(course.BestSeconds(Game::SteeringMode::Screen) > 0.0F);
  }

  TEST_METHOD(TheClockWaitsForTheFirstKey)
  {
    Game::FlightCourse course;
    course.Step({}, 1.0F);
    Assert::AreEqual(0.0F, course.ElapsedSeconds());
    course.Step({.up = true}, STEP_SECONDS);
    course.Step({}, STEP_SECONDS);
    Assert::AreEqual(2.0F * STEP_SECONDS, course.ElapsedSeconds(), 0.0001F);
  }

  TEST_METHOD(TheShipNeverEndsUpInsideARock)
  {
    Game::FlightCourse course;
    std::uint32_t dice = 5;
    Game::FlightInput input;
    for (int i = 0; i < 60 * 120; ++i)
    {
      if (i % 60 == 0)
      {
        dice = dice * 1664525U + 1013904223U;
        input = {.up = true, .left = (dice >> 20U) % 3 == 0, .right = (dice >> 24U) % 3 == 0};
      }
      course.Step(input, STEP_SECONDS);
      for (const Game::Rock& rock : course.Rocks())
      {
        const float gap = Game::Length(course.Ship().position - rock.position) - rock.radiusUnits - Game::FlightCourse::SHIP_RADIUS_UNITS;
        Assert::IsTrue(gap > -0.1F);
      }
    }
    Assert::IsTrue(course.HitCount() > 0, L"The flight met no rock, so it proved nothing.");
  }

  TEST_METHOD(EveryRunMeetsTheSameRocks)
  {
    const Game::FlightCourse first;
    const Game::FlightCourse second;
    Assert::AreEqual(first.Rocks().size(), second.Rocks().size());
    Assert::IsTrue(first.Rocks().size() > 60);
    Assert::AreEqual(first.Rocks().back().position.x, second.Rocks().back().position.x);
  }
};

} // namespace GameTests
