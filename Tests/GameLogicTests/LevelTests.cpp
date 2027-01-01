#include "pch.h"

#include "Battle.h"
#include "Odds.h"
#include "Round.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr float LEARNED = 0.85F; // Of the limit. Somebody who plays on and on is a little behind it.

constexpr Game::Battle::LevelsAbove AllAbove(int _levels) noexcept
{
  return {_levels, _levels, _levels};
}

int PercentWonAt(int _level, int _levelsAbove, std::uint32_t _roundCount)
{
  return PercentWon(ProgressAt(_level, LEARNED), AllAbove(_levelsAbove), _roundCount);
}

/// What somebody has learned after some rounds, when each begins with what the one before taught.
Game::Progress PlayOn(KeyHabit _habit, std::uint32_t _roundCount)
{
  Game::Progress progress;
  for (std::uint32_t i = 0; i < _roundCount; ++i)
  {
    progress = PlayRound(progress, AllAbove(0), i, _habit).progress;
  }
  return progress;
}

int PointsOf(const Game::Progress& _progress, Game::Skill _skill)
{
  return _progress.Of(_skill).points;
}

} // namespace

TEST_CLASS(LevelTests)
{
public:
  // The checks of Design/05-Levels-and-Skills.md with fewer rounds, and with so much more room for chance.
  TEST_METHOD(TheLevelOfARaiderSaysHowTheFightGoes)
  {
    Assert::IsTrue(PercentWonAt(1, 0, 8) == 100);
    Assert::IsTrue(PercentWonAt(5, 0, 8) == 100);
    Assert::IsTrue(PercentWonAt(1, 3, 12) >= 80);
    Assert::IsTrue(PercentWonAt(1, 7, 12) <= 25);
  }

  TEST_METHOD(FiveLevelsAboveIsAGambleAtEveryLevel)
  {
    for (const int level : {2, 10})
    {
      const int percent = PercentWonAt(level, 5, 20);
      Assert::IsTrue(percent >= 15 && percent <= 75);
    }
  }

  TEST_METHOD(WhatTheCrewLearnedDecidesAsWell)
  {
    constexpr int LEVEL = 20;
    constexpr std::uint32_t ROUNDS = 10;
    Assert::IsTrue(PercentWon(ProgressAt(LEVEL, 1.0F), AllAbove(3), ROUNDS) >=
                   PercentWon(ProgressAt(LEVEL, 0.0F), AllAbove(3), ROUNDS) + 50);
  }

  TEST_METHOD(WaitingForTheAimTeachesMoreThanPressingEverything)
  {
    constexpr std::uint32_t ROUNDS = 8;
    const Game::Progress waits = PlayOn(KeyHabit::Chooses, ROUNDS);
    const Game::Progress presses = PlayOn(KeyHabit::PressesAll, ROUNDS);
    Assert::IsTrue(PointsOf(waits, Game::Skill::Lance) >= 2 * std::max(1, PointsOf(presses, Game::Skill::Lance)));
    Assert::IsTrue(waits.level > 1);
    for (const Game::SkillProgress& skill : waits.skills)
    {
      Assert::IsTrue(skill.points > 0); // Everything on the bar was practiced by using it.
    }
    Assert::IsTrue(Game::IsPossible(waits) && Game::IsPossible(presses));
  }

  TEST_METHOD(TheWordInTheWindowFollowsTheLevels)
  {
    const auto oddsAt = [](int _raiderLevel, int _level)
    {
      Game::CombatShip ship;
      ship.progress.level = static_cast<std::uint8_t>(_level);
      ship.hull = ship.FullHull();
      return Game::OddsAgainst(Game::Raider(Game::RaiderKind::Ram, {}, static_cast<std::uint8_t>(_raiderLevel)), ship);
    };
    for (const int level : {4, 20})
    {
      Assert::IsTrue(oddsAt(level - 3, level) == Game::Odds::Easy);
      Assert::IsTrue(oddsAt(level - 1, level) == Game::Odds::Good);
      Assert::IsTrue(oddsAt(level, level) == Game::Odds::Even && oddsAt(level + 2, level) == Game::Odds::Even);
      Assert::IsTrue(oddsAt(level + 3, level) == Game::Odds::Bad && oddsAt(level + 4, level) == Game::Odds::Bad);
      Assert::IsTrue(oddsAt(level + 5, level) == Game::Odds::LeaveNow);
    }
  }

  TEST_METHOD(EveryRoundHasSomethingToChooseAndALostShipCostsNothing)
  {
    constexpr int LEVEL = 3;
    Game::Battle battle(Game::Scenario::FightOnly);
    Assert::IsTrue(battle.Join().has_value());
    const Game::Progress progress = ProgressAt(LEVEL, 0.5F);
    battle.Introduce(0, progress);
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    std::array<std::uint8_t, 2> ramLevels{};
    for (std::uint8_t& ramLevel : ramLevels)
    {
      // It does nothing but fly to them, until it is lost.
      Newcomer newcomer(1, 0.5F, false);
      std::array<std::uint8_t, Game::RAIDER_COUNT> levels{};
      for (std::uint32_t tick = 0; tick < 300 * Game::TICKS_PER_SECOND && battle.Snapshot(0).outcome <= Game::Outcome::Fighting; ++tick)
      {
        const Game::BattleSnapshot state = battle.Snapshot(0);
        for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
        {
          const Game::Contact& contact = state.contacts[i];
          Assert::IsTrue((contact.level == 0) == (contact.kind == Game::RaiderKind::Unknown)); // Nobody knows it before they see it.
          levels[i] = std::max(levels[i], contact.level);
        }
        Game::BattleCommand command = newcomer.Decide(state, rocks);
        command.fire = false;
        battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{command});
      }
      Assert::IsTrue(battle.Snapshot(0).outcome == Game::Outcome::Lost);
      Assert::IsTrue(battle.Snapshot(0).ship.progress.level == LEVEL && battle.Snapshot(0).ship.progress.experience == 0.0F);
      ramLevel = levels[0];
      Assert::IsTrue(ramLevel >= LEVEL && ramLevel <= LEVEL + 4);
      battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{Game::BattleCommand{.input = {}, .restart = true}});
      const Game::CombatShip& ship = battle.Snapshot(0).ship;
      Assert::AreEqual(ship.FullHull(), ship.hull);
      Assert::AreEqual(110.0F, ship.hull, 0.01F); // Two levels above the first.
      Assert::IsTrue(ship.progress.Of(Game::Skill::Shields).points >= progress.Of(Game::Skill::Shields).points);
    }
    Assert::AreNotEqual(static_cast<int>(ramLevels[0]), static_cast<int>(ramLevels[1]));
  }
};

} // namespace GameLogicTests
