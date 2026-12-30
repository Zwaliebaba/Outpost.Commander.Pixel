#include "pch.h"

#include "Battle.h"
#include "Obstacles.h"
#include "RandomSequence.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVECTOR;

constexpr std::uint32_t SECOND = Game::TICKS_PER_SECOND;

float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b)
{
  return DirectX::XMVectorGetX(DirectX::XMVector2Length(DirectX::XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
}

constexpr std::size_t IndexOf(Game::Station _station)
{
  return static_cast<std::size_t>(_station);
}

/// A plain commander who sees only the snapshot. If it can win, the fight can be won, and by what a client is told.
class Pilot
{
public:
  Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
  {
    Game::BattleCommand command;
    const auto isIdle = [&](Game::Station _station) { return _state.orderFractions[IndexOf(_station)] <= 0.0F; };
    const XMVECTOR here = XMLoadFloat2(&_state.ship.position);
    const bool seesAny = std::ranges::any_of(_state.contacts, [](const Game::Contact& _c) { return _c.state == Game::ContactState::Seen; });
    command.orders[IndexOf(Game::Station::Scanner)] = !seesAny && _state.focusSeconds <= 0.0F && isIdle(Game::Station::Scanner);
    command.orders[IndexOf(Game::Station::Repair)] = _state.hullFraction < 0.8F && isIdle(Game::Station::Repair);

    for (const Game::Contact& contact : _state.contacts)
    {
      if (contact.isCharging && DistanceBetween(contact.position, _state.ship.position) < 260.0F)
      {
        // Step aside, to the side the nose already points to.
        const XMVECTOR lane = Game::DirectionOf(contact.headingRadians);
        XMVECTOR aside = DirectX::XMVector2Orthogonal(lane);
        const float along = DirectX::XMVectorGetX(DirectX::XMVector2Dot(aside, Game::DirectionOf(_state.ship.headingRadians)));
        aside = along < 0.0F ? DirectX::XMVectorNegate(aside) : aside;
        command.input =
          Game::SteerTowards(_state.ship, DirectX::XMVectorMultiplyAdd(aside, DirectX::XMVectorReplicate(100.0F), here), _rocks);
        return command;
      }
    }

    if (_state.markedIndex >= Game::RAIDER_COUNT)
    {
      constexpr std::array<XMFLOAT2, 4> ROUTE{{{300.0F, -200.0F}, {300.0F, 300.0F}, {-200.0F, 300.0F}, {-250.0F, -150.0F}}};
      m_routeIndex = DistanceBetween(ROUTE[m_routeIndex], _state.ship.position) < 60.0F ? (m_routeIndex + 1) % ROUTE.size() : m_routeIndex;
      command.input = Game::SteerTowards(_state.ship, XMLoadFloat2(&ROUTE[m_routeIndex]), _rocks);
      return command;
    }
    const Game::Contact& target = _state.contacts[_state.markedIndex];
    XMVECTOR goal = XMLoadFloat2(&target.position);
    const float distance = DistanceBetween(target.position, _state.ship.position);
    if (_state.aim == Game::AimState::Armored)
    {
      goal = DirectX::XMVectorSubtract(goal, DirectX::XMVectorScale(Game::DirectionOf(target.headingRadians), 90.0F));
    }
    command.input = Game::SteerTowards(_state.ship, goal, _rocks);
    if (_state.aim == Game::AimState::OnTarget && distance < 110.0F)
    {
      command.input.thrust = false;
      command.input.brake = true;
    }
    return command;
  }

private:
  std::size_t m_routeIndex = 0;
};

/// Plays with the same command until something is true, or until time is up.
template <typename Fn> bool PlayUntil(Game::Battle& _battle, const Game::BattleCommand& _command, std::uint32_t _seconds, Fn _isDone)
{
  for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
  {
    _battle.Step(_command);
    if (_isDone(_battle.Snapshot()))
    {
      return true;
    }
  }
  return false;
}

Game::BattleCommand Order(Game::Station _station)
{
  Game::BattleCommand command;
  command.orders[IndexOf(_station)] = true;
  return command;
}

} // namespace

TEST_CLASS(BattleTests)
{
public:
  TEST_METHOD(APlainPilotFinishesTheFight)
  {
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Game::Battle battle;
    Pilot pilot;
    for (std::uint32_t i = 0; i < 300 * SECOND && battle.Snapshot().outcome <= Game::Outcome::Fighting; ++i)
    {
      battle.Step(pilot.Decide(battle.Snapshot(), rocks));
    }
    Assert::IsTrue(battle.Snapshot().outcome == Game::Outcome::Won);
  }

  TEST_METHOD(NothingMovesBeforeTheFirstKey)
  {
    Game::Battle battle;
    Assert::IsFalse(PlayUntil(battle, {}, 30, [](const Game::BattleSnapshot& _s) { return _s.outcome != Game::Outcome::Waiting; }));
    Assert::AreEqual(0.0F, battle.Snapshot().elapsedSeconds);
  }

  TEST_METHOD(AnUnknownRaiderIsNotInTheSnapshot)
  {
    // A client that is changed to show everything must have nothing to show.
    Game::Battle battle;
    battle.Step({.input = {.thrust = true}});
    for (const Game::Contact& contact : battle.Snapshot().contacts)
    {
      Assert::IsTrue(contact.state == Game::ContactState::Unknown);
      Assert::IsTrue(contact.kind == Game::RaiderKind::Unknown);
      Assert::AreEqual(0.0F, contact.position.x);
      Assert::AreEqual(0.0F, contact.position.y);
      Assert::AreEqual(0.0F, contact.hullFraction);
    }
  }

  TEST_METHOD(AnOrderTakesTimeAndASecondPressCancelsIt)
  {
    const auto isIdle = [](const Game::BattleSnapshot& _s) { return _s.orderFractions[IndexOf(Game::Station::Weapons)] <= 0.0F; };
    Game::Battle battle;
    battle.Step(Order(Game::Station::Weapons));
    Assert::IsFalse(isIdle(battle.Snapshot()));
    battle.Step(Order(Game::Station::Weapons));
    Assert::IsTrue(isIdle(battle.Snapshot()));
    Assert::IsFalse(battle.Snapshot().isHeavyShotReady);

    battle.Step(Order(Game::Station::Weapons));
    Assert::IsTrue(PlayUntil(battle, {}, 4, [](const Game::BattleSnapshot& _s) { return _s.isHeavyShotReady; }));
    Assert::AreEqual(3.0F, battle.Snapshot().elapsedSeconds, 0.1F);
  }

  TEST_METHOD(DecoysRunOut)
  {
    Game::Battle battle;
    for (std::uint32_t left = battle.Snapshot().decoyCount; left > 0; --left)
    {
      battle.Step(Order(Game::Station::Cargo));
      Assert::IsTrue(PlayUntil(battle, {}, 2, [&](const Game::BattleSnapshot& _s) { return _s.decoyCount == left - 1; }));
    }
    battle.Step(Order(Game::Station::Cargo));
    Assert::AreEqual(0.0F, battle.Snapshot().orderFractions[IndexOf(Game::Station::Cargo)]);
  }

  TEST_METHOD(ThrustWarmsAndRestCools)
  {
    Game::Battle battle;
    const auto isWarm = [](const Game::BattleSnapshot& _s) { return _s.heatState == Game::HeatState::Warm; };
    const auto isCold = [](const Game::BattleSnapshot& _s) { return _s.heatState == Game::HeatState::Cold; };
    Assert::IsTrue(PlayUntil(battle, {.input = {.thrust = true, .turnRight = true}}, 8, isWarm));
    Assert::IsTrue(PlayUntil(battle, {.input = {.brake = true}}, 8, isCold));
  }
};

TEST_CLASS(RaiderTests)
{
public:
  TEST_METHOD(ArmorCoversOnlyTheFrontOfARam)
  {
    const Game::Raider ram(Game::RaiderKind::Ram, {0.0F, 0.0F}); // Looks along -X.
    Assert::IsTrue(ram.IsArmoredAgainst(DirectX::XMVectorSet(-100.0F, 0.0F, 0.0F, 0.0F)));
    Assert::IsTrue(ram.IsArmoredAgainst(DirectX::XMVectorSet(-100.0F, 90.0F, 0.0F, 0.0F)));
    Assert::IsFalse(ram.IsArmoredAgainst(DirectX::XMVectorSet(0.0F, 100.0F, 0.0F, 0.0F)));
    Assert::IsFalse(ram.IsArmoredAgainst(DirectX::XMVectorSet(100.0F, 0.0F, 0.0F, 0.0F)));
    const Game::Raider lurker(Game::RaiderKind::Lurker, {0.0F, 0.0F});
    Assert::IsFalse(lurker.IsArmoredAgainst(DirectX::XMVectorSet(-100.0F, 0.0F, 0.0F, 0.0F)));
  }

  TEST_METHOD(ARamWarnsBeforeItChargesAndHurtsItselfOnARock)
  {
    const std::vector<Game::Rock> rocks{{{-160.0F, 0.0F}, 26.0F, 0}};
    Game::Raider ram(Game::RaiderKind::Ram, {0.0F, 0.0F});
    const Game::RaiderSenses senses{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}, .targetVelocity = {}};
    std::uint32_t warningTicks = 0;
    for (std::uint32_t i = 0; i < 4 * SECOND && !ram.IsCharging(); ++i)
    {
      Assert::IsFalse(ram.Step(senses, rocks));
      warningTicks += ram.IsWindingUp() ? 1 : 0;
    }
    Assert::IsTrue(ram.IsCharging());
    Assert::IsTrue(warningTicks > SECOND * 8 / 10);
    for (std::uint32_t i = 0; i < SECOND && ram.IsCharging(); ++i)
    {
      Assert::IsFalse(ram.Step(senses, rocks));
    }
    Assert::IsFalse(ram.IsCharging());
    Assert::IsTrue(ram.HullFraction() < 1.0F);
  }

  TEST_METHOD(ALurkerLeftAloneStaysColdBehindItsRock)
  {
    const std::vector<Game::Rock> rocks{{{60.0F, 0.0F}, 26.0F, 0}};
    Game::Raider lurker(Game::RaiderKind::Lurker, {110.0F, 0.0F});
    std::uint32_t coldTicks = 0;
    for (std::uint32_t i = 0; i < 10 * SECOND; ++i)
    {
      Assert::IsFalse(lurker.Step({}, rocks));
      coldTicks += lurker.IsCold() ? 1 : 0;
    }
    Assert::IsTrue(coldTicks > 5 * SECOND);
  }
};

TEST_CLASS(ObstacleTests)
{
public:
  TEST_METHOD(ARockBlocksTheLineAndTheNearestOneCounts)
  {
    const std::vector<Game::Rock> rocks{{{200.0F, 5.0F}, 20.0F, 0}, {{100.0F, 0.0F}, 20.0F, 0}, {{50.0F, 80.0F}, 20.0F, 0}};
    const XMVECTOR from = DirectX::XMVectorZero();
    Assert::IsTrue(Game::FindRockBetween(from, DirectX::XMVectorSet(300.0F, 0.0F, 0.0F, 0.0F), rocks) == &rocks[1]);
    Assert::IsNull(Game::FindRockBetween(from, DirectX::XMVectorSet(60.0F, 0.0F, 0.0F, 0.0F), rocks));
    Assert::IsNull(Game::FindRockBetween(from, DirectX::XMVectorSet(-300.0F, 0.0F, 0.0F, 0.0F), rocks));
  }
};

} // namespace GameLogicTests
