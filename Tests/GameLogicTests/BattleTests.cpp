#include "pch.h"

#include "Battle.h"
#include "Pilot.h"
#include "RandomSequence.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

using DirectX::XMVECTOR;

constexpr std::uint32_t SECOND = Game::TICKS_PER_SECOND;

/// A fight with one commander.
class SoloBattle
{
public:
  SoloBattle()
  {
    Assert::IsTrue(m_battle.Join() == std::optional<std::size_t>{0});
  }

  void Step(const Game::BattleCommand& _command)
  {
    m_battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{_command});
  }
  [[nodiscard]] Game::BattleSnapshot Snapshot() const
  {
    return m_battle.Snapshot(0);
  }

private:
  Game::Battle m_battle{Game::Scenario::FightOnly};
};

/// Plays with the same command until something is true, or until time is up.
template <typename Fn> bool PlayUntil(SoloBattle& _battle, const Game::BattleCommand& _command, std::uint32_t _seconds, Fn _isDone)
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

} // namespace

TEST_CLASS(BattleTests)
{
public:
  TEST_METHOD(APlainPilotFinishesTheFight)
  {
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    SoloBattle battle;
    Pilot pilot;
    for (std::uint32_t i = 0; i < 300 * SECOND && battle.Snapshot().outcome <= Game::Outcome::Fighting; ++i)
    {
      battle.Step(pilot.Decide(battle.Snapshot(), rocks));
    }
    Assert::IsTrue(battle.Snapshot().outcome == Game::Outcome::Won);
    const Game::BattleSnapshot end = battle.Snapshot();
    Assert::IsTrue(std::ranges::all_of(end.contacts, [](const Game::Contact& _c) { return _c.state == Game::ContactState::Destroyed; }));
  }

  TEST_METHOD(NothingMovesBeforeTheFirstKey)
  {
    SoloBattle battle;
    Assert::IsFalse(PlayUntil(battle, {}, 30, [](const Game::BattleSnapshot& _s) { return _s.outcome != Game::Outcome::Waiting; }));
    Assert::AreEqual(0.0F, battle.Snapshot().elapsedSeconds);
  }

  TEST_METHOD(AHiddenRaiderIsNotInTheSnapshot)
  {
    // A client that is changed to show everything must have nothing to show.
    SoloBattle battle;
    battle.Step({.input = {.thrust = true}});
    for (const Game::Contact& contact : battle.Snapshot().contacts)
    {
      Assert::IsTrue(contact.state == Game::ContactState::Unknown || contact.state == Game::ContactState::Trace);
      Assert::IsTrue(contact.kind == Game::RaiderKind::Unknown);
      Assert::AreEqual(0.0F, contact.velocity.x);
      Assert::AreEqual(0.0F, contact.hullFraction);
      Assert::IsTrue(contact.motion == Game::MotionTrait::Unknown); // Of a trace nobody knows more than that it is warm, and about where.
    }
  }

  TEST_METHOD(TheNoseTurnsToThePlaceAndStaysThere)
  {
    SoloBattle battle;
    Game::BattleCommand command;
    command.aimPosition = {-200.0F, 200.0F};
    command.input.brake = true;
    for (std::uint32_t i = 0; i < SECOND; ++i)
    {
      battle.Step(command);
    }
    const Game::ShipState ship = battle.Snapshot().ship.flight;
    Assert::AreEqual(0.75F * DirectX::XM_PI, ship.headingRadians, 0.03F);
    Assert::AreEqual(0.0F, ship.turnRateRadiansPerSecond, 0.1F);
  }

  TEST_METHOD(TheShipStopsWithinASecondWithoutAKey)
  {
    SoloBattle battle;
    for (std::uint32_t i = 0; i < 2 * SECOND; ++i)
    {
      battle.Step({.input = {.thrust = true}, .aimPosition = {1000.0F, -1000.0F}});
    }
    const auto speed = [&battle]
    {
      const DirectX::XMFLOAT2 velocity = battle.Snapshot().ship.flight.velocity;
      return DirectX::XMVectorGetX(DirectX::XMVector2Length(DirectX::XMLoadFloat2(&velocity)));
    };
    Assert::IsTrue(speed() > 100.0F);
    for (std::uint32_t i = 0; i < SECOND; ++i)
    {
      battle.Step({.input = {}, .aimPosition = {1000.0F, -1000.0F}});
    }
    Assert::IsTrue(speed() < 3.0F);
  }

  TEST_METHOD(ABurstGoesAsideAndCostsHeat)
  {
    SoloBattle battle;
    Game::BattleCommand command;
    command.aimPosition = {200.0F, -200.0F}; // Where the nose points already.
    command.input.slideRight = true;
    command.burst = true;
    battle.Step(command);
    Assert::IsTrue(battle.Snapshot().ship.HeatFraction() > 0.1F);
    command.burst = false;
    for (std::uint32_t i = 0; i < SECOND / 4; ++i)
    {
      battle.Step(command);
    }
    const Game::ShipState ship = battle.Snapshot().ship.flight;
    Assert::IsTrue(DistanceBetween(ship.position, {0.0F, 0.0F}) > 70.0F);
    Assert::AreEqual(ship.position.x, ship.position.y, 1.0F); // To the right of a nose along +X and -Y.
  }

  TEST_METHOD(WhoeverIsHitWasWarned)
  {
    // The promise of this fight. A commander who looks for trouble and answers to nothing gets hit often, and never by surprise:
    // a charge is marked in space, and a volley fills a bar for as long as it is prepared.
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    SoloBattle battle;
    Pilot pilot(KeyStyle::OnlyAttack);
    float sinceVolleySeconds = 1000.0F;
    std::uint32_t hitCount = 0;
    std::array<std::vector<Game::DangerMark>, 2> recent; // The marks of this and the last second and a half.
    for (std::uint32_t tick = 0; tick < 60 * SECOND; ++tick)
    {
      if (tick % (3 * SECOND / 2) == 0)
      {
        recent[1] = std::exchange(recent[0], {});
      }
      Game::BattleSnapshot seen = battle.Snapshot();
      seen.marks.clear();
      Game::BattleCommand command = pilot.Decide(seen, rocks);
      command.restart = seen.outcome > Game::Outcome::Fighting;
      battle.Step(command);
      const Game::BattleSnapshot state = battle.Snapshot();
      const auto isPreparing = [](const Game::Contact& _c) { return _c.kind == Game::RaiderKind::Lurker && _c.castFraction > 0.0F; };
      sinceVolleySeconds = std::ranges::any_of(state.contacts, isPreparing) ? 0.0F : sinceVolleySeconds + Game::TICK_SECONDS;
      recent[0].insert(recent[0].end(), state.marks.begin(), state.marks.end());
      if (state.outcome == Game::Outcome::Fighting && state.elapsedSeconds > 1.0F && state.ship.sinceHurtSeconds < 0.5F / SECOND)
      {
        ++hitCount;
        const auto isTouched = [&](const Game::DangerMark& _mark)
        {
          constexpr float TOUCH_UNITS = Game::CombatShip::RADIUS_UNITS + 4.0F; // It moves a little in the tick of the hit.
          const std::optional<float> aside = AsideOf(_mark, state.ship.flight.position, TOUCH_UNITS);
          return aside.has_value() && std::abs(*aside) < _mark.halfWidthUnits + TOUCH_UNITS;
        };
        Assert::IsTrue(sinceVolleySeconds < 2.0F || std::ranges::any_of(recent[0], isTouched) || std::ranges::any_of(recent[1], isTouched));
      }
    }
    Assert::IsTrue(hitCount > 5, L"Nobody was hit, so this proved nothing.");
  }
};

TEST_CLASS(RaiderTests)
{
public:
  TEST_METHOD(ARamAttacksFromEveryDistanceAndDirection)
  {
    // It once circled a ship that was near, and never pointed at it.
    for (int step = 1; step <= 11; ++step)
    {
      const float distance = 30.0F * static_cast<float>(step);
      for (int direction = 0; direction < 12; ++direction)
      {
        Game::RaiderSenses senses{.isTargetSeen = true};
        DirectX::XMStoreFloat2(&senses.targetPosition,
                               DirectX::XMVectorScale(Game::DirectionOf(static_cast<float>(direction) * DirectX::XM_PI / 6.0F), distance));
        Game::Raider ram(Game::RaiderKind::Ram, {0.0F, 0.0F});
        ram.Hurt(1.0F, senses.targetPosition);
        std::uint32_t ticks = 0;
        for (; ticks < 5 * SECOND && !ram.IsAttacking(); ++ticks)
        {
          static_cast<void>(ram.Step(senses, {}, true));
        }
        Assert::IsTrue(ram.IsAttacking());
      }
    }
  }

  TEST_METHOD(ABadlyDamagedRaiderRunsOnceAndSlowly)
  {
    const Game::RaiderSenses senses{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}};
    Game::Raider ram(Game::RaiderKind::Ram, {0.0F, 0.0F});
    ram.Hurt(ram.Hull() * 0.8F, senses.targetPosition);
    std::uint32_t fleeingTicks = 0;
    for (std::uint32_t i = 0; i < 20 * SECOND; ++i)
    {
      static_cast<void>(ram.Step(senses, {}, true));
      fleeingTicks += ram.IsFleeing() ? 1 : 0;
      const float speed = DirectX::XMVectorGetX(DirectX::XMVector2Length(DirectX::XMLoadFloat2(&ram.Ship().velocity)));
      Assert::IsTrue(!ram.IsFleeing() || speed < 75.0F);
    }
    Assert::IsTrue(fleeingTicks > 5 * SECOND && fleeingTicks < 7 * SECOND);
  }

  TEST_METHOD(ARamWarnsBeforeItChargesAndHurtsItselfOnARock)
  {
    const std::vector<Game::Rock> rocks{{{-160.0F, 0.0F}, 26.0F, 0}};
    Game::Raider ram(Game::RaiderKind::Ram, {0.0F, 0.0F});
    const Game::RaiderSenses senses{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}, .targetVelocity = {}};
    ram.Hurt(1.0F, senses.targetPosition); // Or it would only watch at first.
    std::uint32_t warningTicks = 0;
    for (std::uint32_t i = 0; i < 4 * SECOND && !ram.IsCharging(); ++i)
    {
      Assert::IsFalse(ram.Step(senses, rocks, true));
      warningTicks += ram.Danger(rocks).has_value() ? 1 : 0;
    }
    Assert::IsTrue(ram.IsCharging());
    Assert::IsTrue(warningTicks > SECOND * 6 / 10);
    for (std::uint32_t i = 0; i < SECOND && ram.IsCharging(); ++i)
    {
      Assert::IsFalse(ram.Step(senses, rocks, true));
    }
    Assert::IsFalse(ram.IsCharging());
    Assert::IsTrue(ram.IsOpen());
    Assert::IsTrue(ram.HullFraction() < 1.0F);
  }

  TEST_METHOD(ALurkerLeftAloneStaysColdBehindItsRock)
  {
    const std::vector<Game::Rock> rocks{{{60.0F, 0.0F}, 26.0F, 0}};
    Game::Raider lurker(Game::RaiderKind::Lurker, {110.0F, 0.0F});
    std::uint32_t coldTicks = 0;
    for (std::uint32_t i = 0; i < 10 * SECOND; ++i)
    {
      Assert::IsFalse(lurker.Step({}, rocks, true));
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
