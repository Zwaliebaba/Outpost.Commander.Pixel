#include "pch.h"

#include "FlightCourse.h"
#include "RandomSequence.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameTests
{

namespace
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVECTOR;

float LengthOf(DirectX::FXMVECTOR _vector)
{
  return DirectX::XMVectorGetX(DirectX::XMVector2Length(_vector));
}

/// The direction to fly in: towards the beacon, pushed aside by every rock that is close.
XMVECTOR SteerAround(DirectX::FXMVECTOR _here, DirectX::FXMVECTOR _toBeacon, std::span<const Game::Rock> _rocks)
{
  constexpr float CLOSE_UNITS = 45.0F;
  XMVECTOR wanted = DirectX::XMVector2Normalize(_toBeacon);
  for (const Game::Rock& rock : _rocks)
  {
    const XMVECTOR away = DirectX::XMVectorSubtract(_here, XMLoadFloat2(&rock.position));
    const float gap = LengthOf(away) - rock.radiusUnits - Game::FlightCourse::SHIP_RADIUS_UNITS;
    if (gap < CLOSE_UNITS)
    {
      const XMVECTOR push = DirectX::XMVector2Normalize(away);
      const XMVECTOR around = DirectX::XMVectorScale(DirectX::XMVector2Orthogonal(push), 0.6F); // Or it stops head-on.
      const float strength = 0.9F * (1.0F - std::max(gap, 0.0F) / CLOSE_UNITS);
      wanted = DirectX::XMVectorAdd(wanted, DirectX::XMVectorScale(DirectX::XMVectorAdd(push, around), strength));
    }
  }
  return wanted;
}

/// A plain pilot, only good enough to prove that the course can be flown with these keys.
Game::FlightInput Pilot(const Game::FlightSnapshot& _state, std::span<const Game::Rock> _rocks)
{
  const XMVECTOR here = XMLoadFloat2(&_state.ship.position);
  const XMVECTOR toBeacon = DirectX::XMVectorSubtract(XMLoadFloat2(&_state.beaconPositions[_state.scannedCount]), here);
  const bool isNear = LengthOf(toBeacon) < Game::FlightCourse::SCAN_RANGE_UNITS * 0.8F;
  XMFLOAT2 wanted;
  DirectX::XMStoreFloat2(&wanted, isNear ? toBeacon : SteerAround(here, toBeacon, _rocks));
  const float error = DirectX::XMScalarModAngle(std::atan2(wanted.y, wanted.x) - _state.ship.headingRadians);
  return {.thrust = !isNear && std::abs(error) < 0.7F, .brake = isNear, .turnLeft = error < -0.06F, .turnRight = error > 0.06F};
}

} // namespace

TEST_CLASS(FlightCourseTests)
{
public:
  TEST_METHOD(TheCourseCanBeFinished)
  {
    constexpr std::uint32_t MOST_TICKS = 120 * Game::TICKS_PER_SECOND;
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Game::FlightCourse course;
    for (std::uint32_t i = 0; i < MOST_TICKS && !course.Snapshot().IsFinished(); ++i)
    {
      course.Step({Pilot(course.Snapshot(), rocks)});
    }
    const Game::FlightSnapshot end = course.Snapshot();
    Assert::IsTrue(end.IsFinished());
    Assert::AreEqual(end.elapsedSeconds, end.bestSeconds);

    course.Step({.input = {}, .restart = true});
    Assert::AreEqual(0U, course.Snapshot().scannedCount);
    Assert::AreEqual(end.bestSeconds, course.Snapshot().bestSeconds);
  }

  TEST_METHOD(TheClockWaitsForTheFirstKey)
  {
    Game::FlightCourse course;
    course.Step({});
    Assert::AreEqual(0.0F, course.Snapshot().elapsedSeconds);
    course.Step({.input = {.thrust = true}});
    course.Step({});
    Assert::AreEqual(2.0F / static_cast<float>(Game::TICKS_PER_SECOND), course.Snapshot().elapsedSeconds, 0.0001F);
  }

  TEST_METHOD(TheShipNeverEndsUpInsideARock)
  {
    constexpr std::uint32_t FLIGHT_TICKS = 60 * Game::TICKS_PER_SECOND;
    constexpr std::uint32_t TICKS_PER_DECISION = Game::TICKS_PER_SECOND / 2;
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Game::FlightCourse course;
    Neuron::RandomSequence random(5);
    Game::FlightCommand command;
    for (std::uint32_t i = 0; i < FLIGHT_TICKS; ++i)
    {
      if (i % TICKS_PER_DECISION == 0)
      {
        command.input = {.thrust = true, .turnLeft = random.Below(3) == 0, .turnRight = random.Below(3) == 0};
      }
      course.Step(command);
      const Game::FlightSnapshot state = course.Snapshot();
      for (const Game::Rock& rock : rocks)
      {
        const XMVECTOR apart = DirectX::XMVectorSubtract(XMLoadFloat2(&state.ship.position), XMLoadFloat2(&rock.position));
        Assert::IsTrue(LengthOf(apart) - rock.radiusUnits - Game::FlightCourse::SHIP_RADIUS_UNITS > -0.1F);
      }
    }
    Assert::IsTrue(course.Snapshot().hitCount > 0, L"The flight met no rock, so it proved nothing.");
  }

  TEST_METHOD(ClientAndServerBuildTheSameRocks)
  {
    const std::vector<Game::Rock> first = Game::BuildRockField();
    const std::vector<Game::Rock> second = Game::BuildRockField();
    Assert::IsTrue(first.size() > 60);
    Assert::AreEqual(first.size(), second.size());
    Assert::AreEqual(first.back().position.x, second.back().position.x);
    Assert::AreEqual(first.back().position.y, second.back().position.y);
  }
};

} // namespace GameTests
