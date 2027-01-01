#include "pch.h"

#include "Abilities.h"
#include "BattleWire.h"
#include "Progress.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameCommonTests
{

using Game::Skill;

TEST_CLASS(ProgressTests)
{
public:
  TEST_METHOD(PracticeFillsABarAndStopsAtTheLimit)
  {
    Game::Progress progress;
    Game::AddPractice(progress, Skill::Lance, 49.0F);
    Assert::IsTrue(progress.Of(Skill::Lance).points == 0);
    Game::AddPractice(progress, Skill::Lance, 2.0F);
    Assert::IsTrue(progress.Of(Skill::Lance).points == 1 && progress.Of(Skill::Cannon).points == 0);
    Assert::AreEqual(1.0F, progress.Of(Skill::Lance).practice, 0.001F);
    Game::AddPractice(progress, Skill::Lance, 5000.0F);
    Assert::IsTrue(progress.Of(Skill::Lance).points == Game::SkillLimitAt(1));
    Assert::AreEqual(0.0F, progress.Of(Skill::Lance).practice); // Nothing is saved up.
    Assert::IsTrue(Game::IsPossible(progress));
  }

  TEST_METHOD(ExperienceRaisesTheLevelUntilTheHighest)
  {
    Game::Progress progress;
    Game::AddExperience(progress, Game::ExperienceNeeded(1) + 7.0F);
    Assert::IsTrue(progress.level == 2);
    Assert::AreEqual(7.0F, progress.experience, 0.001F);
    Game::AddExperience(progress, 1000000.0F);
    Assert::IsTrue(progress.level == Game::HIGHEST_LEVEL && Game::IsPossible(progress));
  }

  TEST_METHOD(AStrongerCommanderHasAStrongerShip)
  {
    Game::CombatShip ship;
    ship.progress.level = 5;
    ship.progress.skills.fill({.points = 20});
    Assert::AreEqual(120.0F, ship.FullHull(), 0.01F);
    Assert::AreEqual(48.0F, ship.FullShield(), 0.01F);
    ship.heat = 50.0F;
    Assert::AreEqual(50.0F * 0.4F * 1.2F * 1.2F, Game::VentedShield(ship), 0.01F);
    std::vector<Game::FiredShot> fired;
    static_cast<void>(
      Game::StepShipAbilities(ship, {.input = {}, .fire = true, .targetIndex = 0}, Game::AimTarget{.position = {100.0F, 0.0F}}, fired));
    Assert::AreEqual(12.0F * 1.2F, fired.at(0).damage, 0.01F);
  }

  TEST_METHOD(WhatNobodyCanHaveIsRefused)
  {
    const auto isRefused = [](auto _change)
    {
      Game::Progress progress;
      progress.level = 2;
      _change(progress);
      return !Game::IsPossible(progress);
    };
    Assert::IsFalse(isRefused([](Game::Progress& _p) { _p.skills[1] = {.points = 15, .practice = 3.0F}; }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.skills[1].points = 16; }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.skills[1].practice = 50.0F; }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.skills[1].practice = -1.0F; }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.level = 0; }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.level = Game::HIGHEST_LEVEL + 1; }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.experience = Game::ExperienceNeeded(2); }));
    Assert::IsTrue(isRefused([](Game::Progress& _p) { _p.experience = std::numeric_limits<float>::quiet_NaN(); }));
  }

  TEST_METHOD(AnIntroductionSurvivesTheWay)
  {
    Game::Progress progress;
    progress.level = 4;
    progress.experience = 321.5F;
    progress.skills[5] = {.points = 17, .practice = 12.25F};
    Game::Belongings belongings;
    belongings.stored.Add(Game::FindKind::Plate);
    belongings.fitted.Add(Game::FindKind::DeepShield);
    Game::Story story;
    story.power = Game::Power::Full;
    story.Learn(Game::Word::DutyList);
    story.Ask(Game::Person::Marrow, Game::Word::DutyList);
    const std::vector<std::byte> bytes = Game::WriteIntroduction(progress, belongings, story);
    Game::Progress read;
    Game::Belongings readBelongings;
    Game::Story readStory;
    Assert::IsTrue(Game::ReadIntroduction(bytes, read, readBelongings, readStory) && read == progress && readStory == story);
    Assert::IsTrue(readBelongings == belongings);
    Assert::IsFalse(Game::ReadIntroduction(std::span(bytes).first(bytes.size() - 1), read, readBelongings, readStory));
    Game::CommandPacket commands;
    Assert::IsFalse(Game::ReadCommands(bytes, commands));
  }
};

} // namespace GameCommonTests
