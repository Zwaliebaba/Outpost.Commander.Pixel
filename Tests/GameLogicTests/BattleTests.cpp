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

/// How far a place is from the middle line of a mark, to the right of it. Nothing when it is before or past the mark.
std::optional<float> AsideOf(const Game::DangerMark& _mark, const XMFLOAT2& _place, float _marginUnits)
{
  const XMVECTOR offset = DirectX::XMVectorSubtract(XMLoadFloat2(&_place), XMLoadFloat2(&_mark.from));
  const XMVECTOR nose = Game::DirectionOf(_mark.headingRadians);
  const float along = DirectX::XMVectorGetX(DirectX::XMVector2Dot(offset, nose));
  if (along < -_marginUnits || along > _mark.lengthUnits + _marginUnits)
  {
    return std::nullopt;
  }
  return DirectX::XMVectorGetX(DirectX::XMVector2Dot(offset, DirectX::XMVector2Orthogonal(nose)));
}

/// A plain commander who sees only the snapshot. If it can win, the fight can be won, and by what a client is told.
class Pilot
{
public:
  Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
  {
    Game::BattleCommand command;
    const Game::Contact* target = nullptr;
    float bestScore = std::numeric_limits<float>::max();
    for (const Game::Contact& contact : _state.contacts)
    {
      const bool isKnown = contact.state != Game::ContactState::Unknown && contact.state != Game::ContactState::Destroyed;
      const float score = DistanceBetween(contact.position, _state.ship.flight.position) +
                          (contact.state == Game::ContactState::Seen ? 0.0F : 1000.0F) - (contact.isOpen ? 200.0F : 0.0F);
      if (isKnown && score < bestScore)
      {
        target = &contact;
        bestScore = score;
      }
    }
    if (target == nullptr)
    {
      constexpr std::array<XMFLOAT2, 4> ROUTE{{{300.0F, -200.0F}, {300.0F, 300.0F}, {-200.0F, 300.0F}, {-250.0F, -150.0F}}};
      m_routeIndex =
        DistanceBetween(ROUTE[m_routeIndex], _state.ship.flight.position) < 60.0F ? (m_routeIndex + 1) % ROUTE.size() : m_routeIndex;
      Go(command, _state, XMLoadFloat2(&ROUTE[m_routeIndex]), _rocks);
    }
    else if (target->state != Game::ContactState::Seen)
    {
      Go(command, _state, XMLoadFloat2(&target->position), _rocks);
    }
    else
    {
      Fight(command, _state, *target, _rocks);
    }
    Dodge(command, _state);
    return command;
  }

private:
  static void Go(Game::BattleCommand& _command, const Game::BattleSnapshot& _state, DirectX::FXMVECTOR _goal,
                 std::span<const Game::Rock> _rocks)
  {
    const XMVECTOR here = XMLoadFloat2(&_state.ship.flight.position);
    const XMVECTOR way = Game::DirectionAround(here, _goal, 13.0F, _rocks);
    DirectX::XMStoreFloat2(&_command.aimPosition, DirectX::XMVectorMultiplyAdd(way, DirectX::XMVectorReplicate(100.0F), here));
    _command.input.thrust = true;
  }

  void Fight(Game::BattleCommand& _command, const Game::BattleSnapshot& _state, const Game::Contact& _target,
             std::span<const Game::Rock> _rocks)
  {
    const XMVECTOR here = XMLoadFloat2(&_state.ship.flight.position);
    const XMVECTOR there = XMLoadFloat2(&_target.position);
    const float distance = DistanceBetween(_target.position, _state.ship.flight.position);
    if (Game::FindRockBetween(here, there, _rocks) != nullptr || distance > 260.0F)
    {
      Go(_command, _state, there, _rocks);
      return;
    }
    // Fire until it gets hot, then let it cool.
    m_isResting = _state.ship.HeatFraction() > (m_isResting ? 0.35F : 0.85F);
    _command.aimPosition = _target.position;
    _command.input.thrust = distance > 150.0F;
    _command.input.brake = distance < 90.0F;
    _command.useSlot = !_state.marks.empty();
    _command.chargeLance = _target.isOpen && _state.ship.LanceFraction() < 1.0F;
    _command.fire = !m_isResting;
  }

  static void Dodge(Game::BattleCommand& _command, const Game::BattleSnapshot& _state)
  {
    constexpr float SAFE_UNITS = 13.0F + 5.0F;
    for (const Game::DangerMark& mark : _state.marks)
    {
      const std::optional<float> aside = AsideOf(mark, _state.ship.flight.position, SAFE_UNITS);
      if (!aside.has_value() || std::abs(*aside) > mark.halfWidthUnits + SAFE_UNITS)
      {
        continue;
      }
      // Out on the nearest side, with the slide that goes there, and with a burst when there is little time.
      XMVECTOR out = DirectX::XMVector2Orthogonal(Game::DirectionOf(mark.headingRadians));
      out = *aside < 0.0F ? DirectX::XMVectorNegate(out) : out;
      const XMVECTOR nose = Game::DirectionOf(_state.ship.flight.headingRadians);
      const float right = DirectX::XMVectorGetX(DirectX::XMVector2Dot(out, DirectX::XMVector2Orthogonal(nose)));
      const float forward = DirectX::XMVectorGetX(DirectX::XMVector2Dot(out, nose));
      _command.input.slideRight = right > 0.3F;
      _command.input.slideLeft = right < -0.3F;
      _command.input.thrust = forward > 0.3F;
      _command.input.brake = forward < -0.3F;
      _command.burst = mark.progress > 0.3F;
      return;
    }
  }

  std::size_t m_routeIndex = 0;
  bool m_isResting = false;
};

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
  Game::Battle m_battle;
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
      Assert::IsTrue(contact.state == Game::ContactState::Unknown);
      Assert::IsTrue(contact.kind == Game::RaiderKind::Unknown);
      Assert::AreEqual(0.0F, contact.position.x);
      Assert::AreEqual(0.0F, contact.position.y);
      Assert::AreEqual(0.0F, contact.hullFraction);
    }
  }

  TEST_METHOD(AHeldButtonAlwaysFires)
  {
    // The complaint about the first fight was a cannon that stayed silent. So: whatever the mouse, the heat and the Raiders do, no
    // second passes without a shot.
    SoloBattle battle;
    Neuron::RandomSequence random(3);
    std::uint32_t silentTicks = 0;
    std::size_t shotCount = 0;
    Game::BattleCommand command;
    command.fire = true;
    for (std::uint32_t tick = 0; tick < 20 * SECOND && battle.Snapshot().outcome <= Game::Outcome::Fighting; ++tick)
    {
      if (random.Below(60) == 0)
      {
        command.aimPosition = {random.Between(-300.0F, 300.0F), random.Between(-300.0F, 300.0F)};
      }
      battle.Step(command);
      const Game::BattleSnapshot state = battle.Snapshot();
      const auto isNew = [](const Game::Shot& _s) { return _s.kind == Game::ShotKind::Cannon && _s.ageSeconds < 1.5F / SECOND; };
      const bool hasFired = std::ranges::any_of(state.shots, isNew);
      shotCount += hasFired ? 1 : 0;
      silentTicks = hasFired ? 0 : silentTicks + 1;
      Assert::IsTrue(silentTicks < SECOND);
    }
    Assert::IsTrue(shotCount > 20);
  }

  TEST_METHOD(TheNoseFollowsTheMouseAndStaysThere)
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

  TEST_METHOD(ALanceThatChargedHitsHarderAndArmorDoesNotStopIt)
  {
    SoloBattle battle;
    Game::BattleCommand command;
    command.chargeLance = true;
    Assert::IsTrue(PlayUntil(battle, command, 2, [](const Game::BattleSnapshot& _s) { return _s.ship.LanceFraction() >= 1.0F; }));
    Assert::IsTrue(battle.Snapshot().shots.empty());
    battle.Step({});
    const Game::BattleSnapshot state = battle.Snapshot();
    Assert::AreEqual(std::size_t{1}, state.shots.size());
    Assert::IsTrue(state.shots[0].kind == Game::ShotKind::Lance);
    Assert::IsTrue(state.ship.HeatFraction() > 0.2F);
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

  TEST_METHOD(WhoeverIsHitTouchedAMark)
  {
    // The promise of this fight. A commander who looks for trouble and answers to no mark gets hit often, and never by surprise.
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    SoloBattle battle;
    Pilot pilot;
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
        Assert::IsTrue(std::ranges::any_of(recent[0], isTouched) || std::ranges::any_of(recent[1], isTouched));
      }
    }
    Assert::IsTrue(hitCount > 5, L"Nobody was hit, so this proved nothing.");
  }

  TEST_METHOD(ShootingWarmsAndRestCools)
  {
    SoloBattle battle;
    Game::BattleCommand fire;
    fire.fire = true;
    Assert::IsTrue(PlayUntil(battle, fire, 10, [](const Game::BattleSnapshot& _s) { return _s.ship.isOverheated; }));
    const auto isCold = [](const Game::BattleSnapshot& _s) { return _s.ship.Heat() == Game::HeatState::Cold && !_s.ship.isOverheated; };
    Assert::IsTrue(PlayUntil(battle, {}, 5, isCold));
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
