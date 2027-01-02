#include "pch.h"

#include "Abilities.h"
#include "BattleWire.h"
#include "Progress.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  TEST_CLASS(ProgressTests)
  {
  public:
    TEST_METHOD(PracticeFillsABarAndStopsAtTheLimit)
    {
      Progress progress;
      AddPractice(progress, Skill::Lance, 49.0F);
      Assert::IsTrue(progress.Of(Skill::Lance).points == 0);
      AddPractice(progress, Skill::Lance, 2.0F);
      Assert::IsTrue(progress.Of(Skill::Lance).points == 1 && progress.Of(Skill::Cannon).points == 0);
      Assert::AreEqual(1.0F, progress.Of(Skill::Lance).practice, 0.001F);
      AddPractice(progress, Skill::Lance, 5000.0F);
      Assert::IsTrue(progress.Of(Skill::Lance).points == SkillLimitAt(1));
      Assert::AreEqual(0.0F, progress.Of(Skill::Lance).practice); // Nothing is saved up.
      Assert::IsTrue(IsPossible(progress));
    }

    TEST_METHOD(ExperienceRaisesTheLevelUntilTheHighest)
    {
      Progress progress;
      AddExperience(progress, ExperienceNeeded(1) + 7.0F);
      Assert::IsTrue(progress.level == 2);
      Assert::AreEqual(7.0F, progress.experience, 0.001F);
      AddExperience(progress, 1000000.0F);
      Assert::IsTrue(progress.level == HIGHEST_LEVEL && IsPossible(progress));
    }

    TEST_METHOD(AStrongerCommanderHasAStrongerShip)
    {
      CombatShip ship;
      ship.progress.level = 5;
      ship.progress.skills.fill({.points = 20});
      Assert::AreEqual(120.0F, ship.FullHull(), 0.01F);
      Assert::AreEqual(48.0F, ship.FullShield(), 0.01F);
      ship.heat = 50.0F;
      Assert::AreEqual(50.0F * 0.4F * 1.2F * 1.2F, VentedShield(ship), 0.01F);
      std::vector<FiredShot> fired;
      static_cast<void>(
        StepShipAbilities(ship, {.input = {}, .fire = true, .targetIndex = 0}, AimTarget{.position = {100.0F, 0.0F}}, fired));
      Assert::AreEqual(12.0F * 1.2F, fired.at(0).damage, 0.01F);
    }

    TEST_METHOD(WhatNobodyCanHaveIsRefused)
    {
      const auto isRefused = [](auto _change)
      {
        Progress progress;
        progress.level = 2;
        _change(progress);
        return !IsPossible(progress);
      };
      Assert::IsFalse(isRefused([](Progress& _p) { _p.skills[1] = {.points = 15, .practice = 3.0F}; }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.skills[1].points = 16; }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.skills[1].practice = 50.0F; }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.skills[1].practice = -1.0F; }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.level = 0; }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.level = HIGHEST_LEVEL + 1; }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.experience = ExperienceNeeded(2); }));
      Assert::IsTrue(isRefused([](Progress& _p) { _p.experience = std::numeric_limits<float>::quiet_NaN(); }));
    }

    TEST_METHOD(AHelloSurvivesTheWay)
    {
      Progress progress;
      progress.level = 4;
      progress.experience = 321.5F;
      progress.skills[5] = {.points = 17, .practice = 12.25F};
      Belongings belongings;
      belongings.stored.Add(FindKind::Plate);
      belongings.fitted.Add(FindKind::DeepShield);
      Story story;
      story.power = Power::Full;
      story.Learn(Word::DutyList);
      story.Ask(Person::Marrow, Word::DutyList);
      const std::vector<std::byte> bytes = WriteHello({.isSameVersion = true,
                                                       .key = Neuron::HashOf({}),
                                                       .startsOver = true,
                                                       .progress = progress,
                                                       .belongings = belongings,
                                                       .story = story});
      Hello read;
      Assert::IsTrue(ReadHello(bytes, read) && read.progress == progress && read.story == story && read.belongings == belongings);
      Assert::IsTrue(read.key == Neuron::HashOf({}) && read.startsOver);
      Assert::IsFalse(ReadHello(std::span(bytes).first(bytes.size() - 1), read));
      CommandPacket commands;
      Assert::IsFalse(ReadCommands(bytes, commands));
    }
  };

} // namespace GameCommonTests
