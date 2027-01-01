#include "pch.h"

#include "Abilities.h"
#include "Battle.h"
#include "Newcomer.h"
#include "Parallel.h"
#include "Pilot.h"
#include "RandomSequence.h"

#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;

    /// What a fight is like is a question about even ones. What the levels do to it is in LevelTests.
    constexpr Battle::LevelsAbove SAME_LEVEL{};

    using Commands = std::array<BattleCommand, MAX_COMMANDERS>;

    struct Result
    {
      int wonCount = 0;
      int hitCount = 0;
      float seconds = 0.0F; // Of all fights together.
    };

    /// For a fight on a thread of its own, where Assert must not be called.
    void JoinOrThrow(Battle& _battle)
    {
      if (!_battle.Join().has_value())
      {
        throw std::logic_error("Nobody could join the battle.");
      }
    }

    /// Plays the same fights with one style. The seeds only change how the pilot begins and reacts.
    Result PlayFights(KeyStyle _style, std::uint32_t _count)
    {
      constexpr std::uint32_t LIMIT_TICKS = 240 * TICKS_PER_SECOND;
      const std::vector<Rock> rocks = BuildRockField();
      const auto playFight = [&](std::uint32_t _seed)
      {
        Result fight;
        Battle battle(Scenario::FightOnly, std::nullopt, SAME_LEVEL);
        JoinOrThrow(battle);
        Neuron::RandomSequence random(_seed * 7 + 3);
        Pilot pilot(_style, _seed + 11, random.Between(0.2F, 0.33F));
        const auto aside = static_cast<std::uint32_t>(random.Between(0.0F, 1.5F) * static_cast<float>(TICKS_PER_SECOND));
        BattleSnapshot state = battle.Snapshot(0);
        for (std::uint32_t tick = 0; tick < LIMIT_TICKS && state.outcome <= Outcome::Fighting; ++tick)
        {
          BattleCommand command = pilot.Decide(state, rocks);
          command.input.thrust = command.input.thrust || tick < aside;
          const float before = state.ship.sinceHurtSeconds;
          battle.Step(Commands{command});
          state = battle.Snapshot(0);
          fight.hitCount += state.ship.sinceHurtSeconds < before ? 1 : 0;
        }
        fight.wonCount = state.outcome == Outcome::Won ? 1 : 0;
        fight.seconds = state.elapsedSeconds;
        return fight;
      };
      Result result;
      for (const Result& fight : PlayAll(_count, playFight))
      {
        result.wonCount += fight.wonCount;
        result.hitCount += fight.hitCount;
        result.seconds += fight.seconds;
      }
      return result;
    }

    /// How fights go for somebody who plays for the first time.
    struct NewcomerResult
    {
      int wonCount = 0;
      float canFireFraction = 0.0F;      // From the first hit on a Raider until it is gone, except while it flees.
      float medianSilenceSeconds = 0.0F; // The longest one of each fight.
    };

    NewcomerResult PlayAsNewcomer(std::optional<std::size_t> _onlyRaider, float _reactionSeconds, bool _usesAbilities, std::uint32_t _count)
    {
      constexpr std::uint32_t LIMIT_TICKS = 240 * TICKS_PER_SECOND;
      const std::vector<Rock> rocks = BuildRockField();
      struct Fight
      {
        bool isWon = false;
        std::uint32_t fightingTicks = 0;
        std::uint32_t canFireTicks = 0;
        float longestSeconds = 0.0F;
      };
      const auto playFight = [&](std::uint32_t _seed)
      {
        Fight fight;
        Battle battle(Scenario::FightOnly, _onlyRaider, SAME_LEVEL);
        JoinOrThrow(battle);
        Newcomer newcomer(_seed + 11, _reactionSeconds, _usesAbilities);
        std::array<bool, RAIDER_COUNT> isFighting{};
        float silentSeconds = 0.0F;
        BattleSnapshot state = battle.Snapshot(0);
        for (std::uint32_t tick = 0; tick < LIMIT_TICKS && state.outcome <= Outcome::Fighting; ++tick)
        {
          const BattleCommand command = newcomer.Decide(state, rocks);
          battle.Step(Commands{command});
          state = battle.Snapshot(0);
          if (command.targetIndex >= RAIDER_COUNT)
          {
            continue;
          }
          const Contact& target = state.contacts[command.targetIndex];
          bool& isEngaged = isFighting[command.targetIndex];
          isEngaged = isEngaged || target.sinceHitSeconds < 1.0F;
          if (!isEngaged || target.isFleeing || target.state == ContactState::Destroyed)
          {
            silentSeconds = 0.0F;
            continue;
          }
          std::optional<AimTarget> aim;
          if (target.state == ContactState::Seen)
          {
            aim = {.position = target.position, .velocity = target.velocity};
          }
          const bool canFire = FindTargetProblem(state.ship, Ability::Cannon, aim) == TargetProblem::None;
          ++fight.fightingTicks;
          fight.canFireTicks += canFire ? 1 : 0;
          silentSeconds = canFire ? 0.0F : silentSeconds + TICK_SECONDS;
          fight.longestSeconds = std::max(fight.longestSeconds, silentSeconds);
        }
        fight.isWon = state.outcome == Outcome::Won;
        return fight;
      };
      NewcomerResult result;
      std::uint32_t fightingTicks = 0;
      std::uint32_t canFireTicks = 0;
      std::vector<float> silences;
      for (const Fight& fight : PlayAll(_count, playFight))
      {
        result.wonCount += fight.isWon ? 1 : 0;
        fightingTicks += fight.fightingTicks;
        canFireTicks += fight.canFireTicks;
        silences.push_back(fight.longestSeconds);
      }
      std::ranges::sort(silences);
      result.medianSilenceSeconds = silences[silences.size() / 2];
      result.canFireFraction = static_cast<float>(canFireTicks) / static_cast<float>(std::max(fightingTicks, 1U));
      return result;
    }

    /// Flies until a Lurker in reach prepares its volley. Returns its number, or NO_TARGET when none ever does.
    std::uint8_t WaitForVolley(Battle& _battle, Pilot& _pilot)
    {
      const std::vector<Rock> rocks = BuildRockField();
      for (std::uint32_t tick = 0; tick < 120 * TICKS_PER_SECOND; ++tick)
      {
        const BattleSnapshot state = _battle.Snapshot(0);
        for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
        {
          const Contact& contact = state.contacts[i];
          const std::optional<AimTarget> target{{contact.position, contact.velocity}};
          if (contact.kind == RaiderKind::Lurker && contact.castFraction > 0.1F && contact.castFraction < 0.6F &&
              FindTargetProblem(state.ship, Ability::Cannon, target) == TargetProblem::None)
          {
            return i;
          }
        }
        _battle.Step(Commands{_pilot.Decide(state, rocks)});
      }
      return NO_TARGET;
    }

    /// Lets a Raider look at a ship, or at nothing, and counts the ticks until it is sure.
    std::uint32_t LookAt(Raider& _raider, const RaiderSenses& _senses, std::uint32_t _ticks)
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

  } // namespace

  TEST_CLASS(FightTests)
  {
  public:
    TEST_METHOD(ChoosingBeatsPressingEveryKeyAndAttackingAlone)
    {
      // The reason that there is an action bar at all. The first one failed exactly this.
      constexpr std::uint32_t FIGHTS = 24;
      const Result chooses = PlayFights(KeyStyle::Chooses, FIGHTS);
      const Result pressesAll = PlayFights(KeyStyle::PressesAll, FIGHTS);
      const Result onlyAttack = PlayFights(KeyStyle::OnlyAttack, FIGHTS);
      Assert::IsTrue(chooses.wonCount >= 21);
      // A pilot that never makes a mistake also wins with the attack alone, but slowly. For whether a person does, see the Newcomer.
      Assert::IsTrue(chooses.seconds * 2.5F < onlyAttack.seconds);
      Assert::IsTrue(chooses.hitCount < onlyAttack.hitCount);
      Assert::IsTrue(chooses.seconds * 1.2F < pressesAll.seconds);
      Assert::IsTrue(chooses.hitCount * 2 < pressesAll.hitCount);
    }

    TEST_METHOD(SomebodyWhoPlaysForTheFirstTimeCanAttack)
    {
      // The Pilot could, and the first person who played it could not. Each kind of Raider alone, and all three.
      constexpr std::uint32_t FIGHTS = 8;
      constexpr std::array<std::optional<std::size_t>, 3> RAIDERS{0, 1, std::nullopt};
      for (const std::optional<std::size_t> raider : RAIDERS)
      {
        for (const float reactionSeconds : {0.5F, 0.8F})
        {
          for (const bool usesAbilities : {false, true})
          {
            const NewcomerResult result = PlayAsNewcomer(raider, reactionSeconds, usesAbilities, FIGHTS);
            Assert::IsTrue(result.canFireFraction > 0.75F);
            Assert::IsTrue(result.medianSilenceSeconds < 3.0F);
            Assert::IsTrue(!usesAbilities || result.wonCount == static_cast<int>(FIGHTS));
          }
        }
      }
    }

    TEST_METHOD(TheAutomaticAttackAloneIsNotEnoughAgainstAllThree)
    {
      constexpr std::uint32_t FIGHTS = 24;
      const int wonCount =
        PlayAsNewcomer(std::nullopt, 0.5F, false, FIGHTS).wonCount + PlayAsNewcomer(std::nullopt, 0.8F, false, FIGHTS).wonCount;
      Assert::IsTrue(wonCount > 4 && wonCount < 36);
    }

    TEST_METHOD(AJamStopsAVolleyAndOpensTheRaider)
    {
      Battle battle(Scenario::FightOnly, std::nullopt, SAME_LEVEL);
      Assert::IsTrue(battle.Join().has_value());
      Pilot pilot(KeyStyle::OnlyAttack, 1, 0.0F);
      const std::uint8_t index = WaitForVolley(battle, pilot);
      Assert::IsTrue(index != NO_TARGET);
      BattleCommand command;
      command.aimPosition = battle.Snapshot(0).contacts[index].position;
      command.targetIndex = index;
      command.pressedAbility = Ability::Jam;
      battle.Step(Commands{command});
      const BattleSnapshot state = battle.Snapshot(0);
      Assert::IsTrue(state.contacts[index].isOpen);
      Assert::AreEqual(0.0F, state.contacts[index].castFraction);
      Assert::IsTrue(state.ship.abilities.aimPoints == MAX_AIM_POINTS);
    }

    TEST_METHOD(AVolleyNeedsSomethingToSee)
    {
      // A vented ship is cold, and from this far a cold ship is not seen. So the attack breaks off.
      const std::vector<Rock> noRocks;
      Raider lurker(RaiderKind::Lurker, {});
      const RaiderSenses seen{.isTargetSeen = true, .targetPosition = {-150.0F, 0.0F}, .targetVelocity = {}};
      lurker.Hurt(1.0F, seen.targetPosition); // Or it would only watch at first.
      for (std::uint32_t tick = 0; tick < 3 * TICKS_PER_SECOND && lurker.CastFraction() < 0.5F; ++tick)
      {
        Assert::IsFalse(lurker.Step(seen, noRocks, true));
      }
      Assert::IsTrue(lurker.CastFraction() >= 0.5F);
      for (std::uint32_t tick = 0; tick < 2 * TICKS_PER_SECOND; ++tick)
      {
        Assert::IsFalse(lurker.Step({}, noRocks, true));
        Assert::AreEqual(0.0F, lurker.CastFraction());
      }
    }

    TEST_METHOD(WhatIsPreparedCanBeSeen)
    {
      // A volley follows the ship, so it has no mark in space. Then the preparation must never be a secret.
      Battle battle(Scenario::FightOnly, std::nullopt, SAME_LEVEL);
      Assert::IsTrue(battle.Join().has_value());
      Pilot pilot(KeyStyle::NeverJams, 5, 0.25F);
      const std::vector<Rock> rocks = BuildRockField();
      std::uint32_t boltCount = 0;
      float sinceCastSeconds = 1000.0F;
      for (std::uint32_t tick = 0; tick < 90 * TICKS_PER_SECOND; ++tick)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        const bool isCasting = std::ranges::any_of(state.contacts, [](const Contact& _c) { return _c.castFraction > 0.0F; });
        sinceCastSeconds = isCasting ? 0.0F : sinceCastSeconds + TICK_SECONDS;
        if (std::ranges::any_of(state.shots, [](const Shot& _s) { return _s.kind == ShotKind::Raider && _s.ageSeconds < 0.01F; }))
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
      Battle battle(Scenario::FightOnly, std::nullopt, SAME_LEVEL);
      Assert::IsTrue(battle.Join().has_value());
      for (std::uint8_t index : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{2}, std::uint8_t{77}, NO_TARGET})
      {
        BattleCommand command;
        command.targetIndex = index;
        command.fire = true;
        command.pressedAbility = Ability::Jam;
        battle.Step(Commands{command});
        Assert::IsTrue(battle.Snapshot(0).shots.empty());
        Assert::AreEqual(0.0F, battle.Snapshot(0).ship.abilities.jamSeconds);
      }
    }

    TEST_METHOD(ARaiderWatchesFirstAndForgetsWhoeverLeaves)
    {
      const RaiderSenses seen{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}};
      Raider ram(RaiderKind::Ram, {0.0F, 0.0F});
      Assert::AreEqual(3 * SECOND, LookAt(ram, seen, 3 * SECOND));
      Assert::IsFalse(ram.IsAttacking());
      static_cast<void>(LookAt(ram, {}, 8 * SECOND));
      Assert::AreEqual(0.0F, ram.NoticeFraction());

      RaiderSenses hot = seen;
      hot.isTargetHot = true;
      const std::uint32_t coldTicks = LookAt(ram, seen, 10 * SECOND);
      Raider other(RaiderKind::Ram, {0.0F, 0.0F});
      Assert::IsTrue(LookAt(other, hot, 10 * SECOND) < coldTicks * 6 / 10);
      Assert::IsTrue(coldTicks < 10 * SECOND);
    }

    TEST_METHOD(AHitWakesARaiderAtOnceAndItCalmsDownAlone)
    {
      Raider lurker(RaiderKind::Lurker, {0.0F, 0.0F});
      lurker.Hurt(1.0F, {-100.0F, 0.0F});
      Assert::AreEqual(1.0F, lurker.NoticeFraction());
      for (std::uint32_t i = 0; i < 12 * SECOND; ++i)
      {
        static_cast<void>(lurker.Step({}, {}, true));
      }
      Assert::AreEqual(0.0F, lurker.NoticeFraction());
    }

    TEST_METHOD(ACarefulCommanderFightsOneRaiderAtATime)
    {
      const std::vector<Rock> rocks = BuildRockField();
      Battle battle(Scenario::FightOnly, std::nullopt, SAME_LEVEL);
      Assert::IsTrue(battle.Join().has_value());
      Pilot pilot;
      std::array<BattleCommand, MAX_COMMANDERS> commands{};
      for (std::uint32_t i = 0; i < 180 * SECOND && battle.Snapshot(0).outcome <= Outcome::Fighting; ++i)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        const auto isAfterYou = [](const Contact& _contact) { return _contact.isSeeingYou && _contact.noticeFraction >= 1.0F; };
        Assert::IsTrue(std::ranges::count_if(state.contacts, isAfterYou) <= 1);
        commands[0] = pilot.Decide(state, rocks);
        battle.Step(commands);
      }
      Assert::IsTrue(battle.Snapshot(0).outcome == Outcome::Won);
    }
  };

} // namespace GameLogicTests
