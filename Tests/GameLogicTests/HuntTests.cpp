#include "pch.h"

#include "Battle.h"
#include "Pilot.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr std::uint32_t SECOND = Game::TICKS_PER_SECOND;

/// Lets a Raider look at a ship, or at nothing, and counts the ticks until it is sure.
std::uint32_t LookAt(Game::Raider& _raider, const Game::RaiderSenses& _senses, std::uint32_t _ticks)
{
  for (std::uint32_t i = 0; i < _ticks; ++i)
  {
    static_cast<void>(_raider.Step(_senses, {}, true));
    if (_raider.NoticeFraction() >= 1.0F)
    {
      return i + 1;
    }
  }
  return _ticks;
}

std::size_t ShotCount(const Game::BattleCommand& _command, const std::optional<Game::AimTarget>& _target)
{
  Game::CombatShip ship; // Looks along +X.
  std::vector<Game::FiredShot> fired;
  for (std::uint32_t i = 0; i < 3 * SECOND; ++i)
  {
    Game::StepShipGunners(ship, _command, _target, fired);
  }
  return fired.size();
}

} // namespace

TEST_CLASS(HuntTests)
{
public:
  TEST_METHOD(APatientRaiderWatchesFirstAndForgetsWhoeverLeaves)
  {
    const Game::RaiderSenses seen{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}};
    Game::Raider ram(Game::RaiderKind::Ram, {0.0F, 0.0F}, Game::Scenario::Hunt);
    Assert::AreEqual(3 * SECOND, LookAt(ram, seen, 3 * SECOND));
    Assert::IsFalse(ram.IsAttacking());
    static_cast<void>(LookAt(ram, {}, 8 * SECOND));
    Assert::AreEqual(0.0F, ram.NoticeFraction());

    Game::RaiderSenses hot = seen;
    hot.isTargetHot = true;
    const std::uint32_t coldTicks = LookAt(ram, seen, 10 * SECOND);
    Game::Raider other(Game::RaiderKind::Ram, {0.0F, 0.0F}, Game::Scenario::Hunt);
    Assert::IsTrue(LookAt(other, hot, 10 * SECOND) < coldTicks * 6 / 10);
    Assert::IsTrue(coldTicks < 10 * SECOND);
  }

  TEST_METHOD(AHitWakesAPatientRaiderAtOnceAndItCalmsDownAlone)
  {
    Game::Raider lurker(Game::RaiderKind::Lurker, {0.0F, 0.0F}, Game::Scenario::Hunt);
    lurker.Hurt(1.0F, {-100.0F, 0.0F});
    Assert::AreEqual(1.0F, lurker.NoticeFraction());
    for (std::uint32_t i = 0; i < 12 * SECOND; ++i)
    {
      static_cast<void>(lurker.Step({}, {}, true));
    }
    Assert::AreEqual(0.0F, lurker.NoticeFraction());
  }

  TEST_METHOD(GunnersFireOnlyAtATargetInReachInFrontAndWithLiveGuns)
  {
    const Game::AimTarget ahead{.position = {150.0F, 0.0F}};
    Assert::IsTrue(ShotCount({.input = {}, .fire = true}, ahead) >= 3);
    Assert::AreEqual(std::size_t{0}, ShotCount({.input = {}, .fire = false}, ahead));
    Assert::AreEqual(std::size_t{0}, ShotCount({.input = {}, .fire = true}, std::nullopt));
    Assert::AreEqual(std::size_t{0}, ShotCount({.input = {}, .fire = true}, Game::AimTarget{.position = {0.0F, 150.0F}}));
    Assert::AreEqual(std::size_t{0}, ShotCount({.input = {}, .fire = true}, Game::AimTarget{.position = {600.0F, 0.0F}}));
    Assert::AreEqual(std::size_t{0}, ShotCount({.input = {}, .fire = false, .chargeLance = true}, ahead)); // Safe is safe.
  }

  TEST_METHOD(ACarefulCommanderFightsOneRaiderAtATime)
  {
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Game::Battle battle(Game::Scenario::Hunt);
    Assert::IsTrue(battle.Join().has_value());
    GunnerPilot pilot(true);
    std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{};
    for (std::uint32_t i = 0; i < 180 * SECOND && battle.Snapshot(0).outcome <= Game::Outcome::Fighting; ++i)
    {
      const Game::BattleSnapshot state = battle.Snapshot(0);
      const auto isAfterYou = [](const Game::Contact& _contact) { return _contact.isSeeingYou && _contact.noticeFraction >= 1.0F; };
      Assert::IsTrue(std::ranges::count_if(state.contacts, isAfterYou) <= 1);
      commands[0] = pilot.Decide(state, rocks);
      battle.Step(commands);
    }
    Assert::IsTrue(battle.Snapshot(0).outcome == Game::Outcome::Won);
  }
};

} // namespace GameLogicTests
