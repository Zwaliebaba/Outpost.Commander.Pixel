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

/// A plain commander who sees only the snapshot. If it can win, the fight can be won, and by what a client is told.
class Pilot
{
public:
  Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
  {
    Game::BattleCommand command;
    const XMVECTOR here = XMLoadFloat2(&_state.ship.position);
    const Game::Contact* target = nullptr;
    for (const Game::Contact& contact : _state.contacts)
    {
      const bool isKnown = contact.state != Game::ContactState::Unknown && contact.state != Game::ContactState::Destroyed;
      const bool isBetter = target == nullptr || (contact.state == Game::ContactState::Seen && target->state != Game::ContactState::Seen);
      target = isKnown && isBetter ? &contact : target;
    }
    if (target == nullptr)
    {
      constexpr std::array<XMFLOAT2, 4> ROUTE{{{300.0F, -200.0F}, {300.0F, 300.0F}, {-200.0F, 300.0F}, {-250.0F, -150.0F}}};
      m_routeIndex = DistanceBetween(ROUTE[m_routeIndex], _state.ship.position) < 60.0F ? (m_routeIndex + 1) % ROUTE.size() : m_routeIndex;
      command.input = Game::SteerTowards(_state.ship, XMLoadFloat2(&ROUTE[m_routeIndex]), _rocks);
      return command;
    }

    const float distance = DistanceBetween(target->position, _state.ship.position);
    command.fire = {true, true, target->kind == Game::RaiderKind::Lurker || target->isCharging, distance < 60.0F};
    command.input = Game::SteerTowards(_state.ship, XMLoadFloat2(&target->position), _rocks);
    if (target->isCharging && distance < 260.0F)
    {
      // Step aside, to the side the nose already points to.
      XMVECTOR aside = DirectX::XMVector2Orthogonal(Game::DirectionOf(target->headingRadians));
      const float along = DirectX::XMVectorGetX(DirectX::XMVector2Dot(aside, Game::DirectionOf(_state.ship.headingRadians)));
      aside = along < 0.0F ? DirectX::XMVectorNegate(aside) : aside;
      command.input =
        Game::SteerTowards(_state.ship, DirectX::XMVectorMultiplyAdd(aside, DirectX::XMVectorReplicate(100.0F), here), _rocks);
    }
    else if (distance < 140.0F && target->state == Game::ContactState::Seen)
    {
      command.input.thrust = false;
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
    const Game::BattleSnapshot end = battle.Snapshot();
    Assert::IsTrue(std::ranges::all_of(end.contacts, [](const Game::Contact& _c) { return _c.state == Game::ContactState::Destroyed; }));
  }

  TEST_METHOD(NothingMovesBeforeTheFirstKey)
  {
    Game::Battle battle;
    Assert::IsFalse(PlayUntil(battle, {}, 30, [](const Game::BattleSnapshot& _s) { return _s.outcome != Game::Outcome::Waiting; }));
    Assert::AreEqual(0.0F, battle.Snapshot().elapsedSeconds);
  }

  TEST_METHOD(AHiddenRaiderIsNotInTheSnapshot)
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

  TEST_METHOD(AHeldKeyAlwaysFiresWhileARaiderIsInSight)
  {
    // The complaint about the first fight was a cannon that stayed silent. So: whatever the ship does and whatever is locked, no
    // second passes without a shot while any Raider can be seen.
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Game::Battle battle;
    Pilot pilot;
    Neuron::RandomSequence random(3);
    std::uint32_t silentTicks = 0;
    std::uint32_t seenTicks = 0;
    for (std::uint32_t tick = 0; tick < 60 * SECOND && battle.Snapshot().outcome <= Game::Outcome::Fighting; ++tick)
    {
      const Game::BattleSnapshot before = battle.Snapshot();
      Game::BattleCommand command = pilot.Decide(before, rocks);
      command.fire = {true, false, false, false};
      command.lockNext = random.Below(200) == 0;
      battle.Step(command);
      const Game::BattleSnapshot after = battle.Snapshot();
      const bool hasFired = after.cooldownFractions[0] > before.cooldownFractions[0];
      const bool isInSight = std::ranges::contains(after.contacts, Game::ContactState::Seen, &Game::Contact::state);
      silentTicks = hasFired || !isInSight ? 0 : silentTicks + 1;
      seenTicks += isInSight ? 1 : 0;
      Assert::IsTrue(silentTicks < SECOND);
    }
    Assert::IsTrue(seenTicks > 5 * SECOND, L"Nothing was in sight, so this proved nothing.");
  }

  TEST_METHOD(AMineNeedsNoTargetAndAGunDoes)
  {
    Game::Battle battle;
    Game::BattleCommand command;
    command.fire = {true, true, true, true};
    battle.Step(command);
    const Game::BattleSnapshot state = battle.Snapshot();
    Assert::IsTrue(state.shots.empty());
    Assert::AreEqual(std::size_t{1}, state.mines.size());
    Assert::IsTrue(state.cooldownFractions[3] > 0.9F);
    Assert::AreEqual(0.0F, state.cooldownFractions[0]);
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
