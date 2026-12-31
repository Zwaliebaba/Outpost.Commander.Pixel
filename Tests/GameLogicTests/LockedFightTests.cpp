#include "pch.h"

#include "Abilities.h"
#include "Battle.h"
#include "LockedPilot.h"
#include "RandomSequence.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

using Commands = std::array<Game::BattleCommand, Game::MAX_COMMANDERS>;

struct Result
{
  int wonCount = 0;
  int hitCount = 0;
  float seconds = 0.0F; // Of all fights together.
};

/// Plays the same fights with one style. The seeds only change how the pilot begins, circles and reacts.
Result PlayFights(KeyStyle _style, std::uint32_t _count)
{
  constexpr std::uint32_t LIMIT_TICKS = 240 * Game::TICKS_PER_SECOND;
  const std::vector<Game::Rock> rocks = Game::BuildRockField();
  Result result;
  for (std::uint32_t i = 0; i < _count; ++i)
  {
    Game::Battle battle(Game::Scenario::LockedFight);
    Assert::IsTrue(battle.Join().has_value());
    Neuron::RandomSequence random(i * 7 + 3);
    LockedPilot pilot(_style, i + 11, random.Between(0.2F, 0.33F));
    const auto aside = static_cast<std::uint32_t>(random.Between(0.0F, 1.5F) * static_cast<float>(Game::TICKS_PER_SECOND));
    Game::BattleSnapshot state = battle.Snapshot(0);
    for (std::uint32_t tick = 0; tick < LIMIT_TICKS && state.outcome <= Game::Outcome::Fighting; ++tick)
    {
      Game::BattleCommand command = pilot.Decide(state, rocks);
      command.input.slideLeft = command.input.slideLeft || tick < aside;
      const float before = state.ship.sinceHurtSeconds;
      battle.Step(Commands{command});
      state = battle.Snapshot(0);
      result.hitCount += state.ship.sinceHurtSeconds < before ? 1 : 0;
    }
    result.wonCount += state.outcome == Game::Outcome::Won ? 1 : 0;
    result.seconds += state.elapsedSeconds;
  }
  return result;
}

/// Flies until a Lurker in reach prepares its volley. Returns its number, or NO_TARGET when none ever does.
std::uint8_t WaitForVolley(Game::Battle& _battle, LockedPilot& _pilot)
{
  const std::vector<Game::Rock> rocks = Game::BuildRockField();
  for (std::uint32_t tick = 0; tick < 120 * Game::TICKS_PER_SECOND; ++tick)
  {
    const Game::BattleSnapshot state = _battle.Snapshot(0);
    for (std::uint8_t i = 0; i < Game::RAIDER_COUNT; ++i)
    {
      const Game::Contact& contact = state.contacts[i];
      const std::optional<Game::AimTarget> target{{contact.position, contact.velocity}};
      if (contact.kind == Game::RaiderKind::Lurker && contact.castFraction > 0.1F && contact.castFraction < 0.6F &&
          Game::FindTargetProblem(state.ship, target) == Game::TargetProblem::None)
      {
        return i;
      }
    }
    _battle.Step(Commands{_pilot.Decide(state, rocks)});
  }
  return Game::NO_TARGET;
}

} // namespace

TEST_CLASS(LockedFightTests)
{
public:
  TEST_METHOD(ChoosingBeatsHoldingEveryKey)
  {
    // The reason that this way of fighting is here at all. The first one with a locked target failed exactly this.
    constexpr std::uint32_t FIGHTS = 24;
    const Result chooses = PlayFights(KeyStyle::Chooses, FIGHTS);
    const Result holdsAll = PlayFights(KeyStyle::HoldsAll, FIGHTS);
    Assert::IsTrue(chooses.wonCount >= 21);
    Assert::IsTrue(chooses.wonCount >= holdsAll.wonCount);
    Assert::IsTrue(chooses.seconds * 1.2F < holdsAll.seconds);
    Assert::IsTrue(chooses.hitCount * 2 < holdsAll.hitCount);
  }

  TEST_METHOD(AJamStopsAVolleyAndOpensTheRaider)
  {
    Game::Battle battle(Game::Scenario::LockedFight);
    Assert::IsTrue(battle.Join().has_value());
    LockedPilot pilot(KeyStyle::HoldsOne, 1, 0.0F);
    const std::uint8_t index = WaitForVolley(battle, pilot);
    Assert::IsTrue(index != Game::NO_TARGET);
    Game::BattleCommand command;
    command.aimPosition = battle.Snapshot(0).contacts[index].position;
    command.targetIndex = index;
    command.pressedAbility = Game::Ability::Jam;
    battle.Step(Commands{command});
    const Game::BattleSnapshot state = battle.Snapshot(0);
    Assert::IsTrue(state.contacts[index].isOpen);
    Assert::AreEqual(0.0F, state.contacts[index].castFraction);
    Assert::IsTrue(state.ship.abilities.aimPoints == Game::MAX_AIM_POINTS);
  }

  TEST_METHOD(AVolleyNeedsSomethingToSee)
  {
    // A vented ship is cold, and from this far a cold ship is not seen. So the attack breaks off.
    const std::vector<Game::Rock> noRocks;
    Game::Raider lurker(Game::RaiderKind::Lurker, {}, Game::Scenario::LockedFight);
    const Game::RaiderSenses seen{.isTargetSeen = true, .targetPosition = {-150.0F, 0.0F}, .targetVelocity = {}};
    for (std::uint32_t tick = 0; tick < 3 * Game::TICKS_PER_SECOND && lurker.CastFraction() < 0.5F; ++tick)
    {
      Assert::IsFalse(lurker.Step(seen, noRocks, true));
    }
    Assert::IsTrue(lurker.CastFraction() >= 0.5F);
    for (std::uint32_t tick = 0; tick < 2 * Game::TICKS_PER_SECOND; ++tick)
    {
      Assert::IsFalse(lurker.Step({}, noRocks, true));
      Assert::AreEqual(0.0F, lurker.CastFraction());
    }
  }

  TEST_METHOD(WhatIsPreparedCanBeSeen)
  {
    // A volley follows the ship, so it has no mark in space. Then the preparation must never be a secret.
    Game::Battle battle(Game::Scenario::LockedFight);
    Assert::IsTrue(battle.Join().has_value());
    LockedPilot pilot(KeyStyle::NeverJams, 5, 0.25F);
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    std::uint32_t boltCount = 0;
    float sinceCastSeconds = 1000.0F;
    for (std::uint32_t tick = 0; tick < 90 * Game::TICKS_PER_SECOND; ++tick)
    {
      const Game::BattleSnapshot state = battle.Snapshot(0);
      const bool isCasting = std::ranges::any_of(state.contacts, [](const Game::Contact& _c) { return _c.castFraction > 0.0F; });
      sinceCastSeconds = isCasting ? 0.0F : sinceCastSeconds + Game::TICK_SECONDS;
      if (std::ranges::any_of(state.shots, [](const Game::Shot& _s) { return _s.kind == Game::ShotKind::Raider && _s.ageSeconds < 0.01F; }))
      {
        ++boltCount;
        Assert::IsTrue(sinceCastSeconds < 1.0F);
      }
      battle.Step(Commands{pilot.Decide(state, rocks)});
    }
    Assert::IsTrue(boltCount > 0);
  }

  TEST_METHOD(ATargetOutOfSightCannotBeHit)
  {
    // The number of a contact is all that a client has to say, so a changed client could name one that it does not see.
    Game::Battle battle(Game::Scenario::LockedFight);
    Assert::IsTrue(battle.Join().has_value());
    for (std::uint8_t index : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{2}, std::uint8_t{77}, Game::NO_TARGET})
    {
      Game::BattleCommand command;
      command.targetIndex = index;
      command.heldAbilities = Game::BitOf(Game::Ability::Cannon) | Game::BitOf(Game::Ability::Jam);
      battle.Step(Commands{command});
      Assert::IsTrue(battle.Snapshot(0).shots.empty());
      Assert::AreEqual(0.0F, battle.Snapshot(0).ship.abilities.jamSeconds);
    }
  }
};

} // namespace GameLogicTests
