#include "pch.h"

#include "Abilities.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameCommonTests
{

namespace
{

using Game::Ability;

/// A ship at the action bar, with a target in front of its nose.
class Bar
{
public:
  /// Holds and presses for one tick.
  void Step(std::uint32_t _held, Ability _pressed = Ability::None)
  {
    Game::BattleCommand command;
    command.heldAbilities = _held;
    command.pressedAbility = _pressed;
    m_isJamming = Game::StepShipAbilities(ship, command, target, fired);
  }
  void Wait(float _seconds)
  {
    const auto tickCount = static_cast<std::uint32_t>(std::ceil(_seconds * static_cast<float>(Game::TICKS_PER_SECOND)));
    for (std::uint32_t i = 0; i < tickCount; ++i)
    {
      Step(0);
    }
  }
  /// Presses once, and waits until the next ability is ready.
  void Use(Ability _ability)
  {
    Step(0, _ability);
    Wait(Game::SHARED_COOLDOWN_SECONDS);
  }
  [[nodiscard]] bool IsJamming() const noexcept
  {
    return m_isJamming;
  }

  Game::CombatShip ship;
  std::optional<Game::AimTarget> target = Game::AimTarget{.position = {150.0F, 0.0F}};
  std::vector<Game::FiredShot> fired;

private:
  bool m_isJamming = false;
};

} // namespace

TEST_CLASS(AbilitiesTests)
{
public:
  TEST_METHOD(TheLanceIsWorthWaitingFor)
  {
    Bar early;
    for (int i = 0; i < 3; ++i)
    {
      early.Use(Ability::Cannon);
      early.Use(Ability::Lance);
    }
    Bar patient;
    for (int i = 0; i < 3; ++i)
    {
      patient.Use(Ability::Cannon);
    }
    patient.Use(Ability::Lance);
    Assert::IsTrue(patient.ship.abilities.aimPoints == 0);
    Assert::IsTrue(early.fired.size() == 6 && patient.fired.size() == 4);
    const auto damageOf = [](const Bar& _bar)
    {
      float damage = 0.0F;
      for (const Game::FiredShot& shot : _bar.fired)
      {
        damage += shot.damage;
      }
      return damage;
    };
    Assert::IsTrue(damageOf(patient) > damageOf(early)); // With two presses less.
  }

  TEST_METHOD(OneCooldownForAllButTheJam)
  {
    Bar bar;
    bar.Step(0, Ability::Cannon);
    bar.Step(Game::BitOf(Ability::Lance) | Game::BitOf(Ability::Burner));
    Assert::IsTrue(bar.fired.size() == 1);
    bar.Step(0, Ability::Jam);
    Assert::IsTrue(bar.IsJamming());
    Assert::IsTrue(bar.ship.abilities.jamSeconds > 9.0F);
    bar.Step(0, Ability::Jam);
    Assert::IsFalse(bar.IsJamming());
  }

  TEST_METHOD(APressThatComesALittleEarlyIsRemembered)
  {
    Bar bar;
    bar.Step(0, Ability::Cannon);
    bar.Wait(Game::SHARED_COOLDOWN_SECONDS - 0.2F);
    bar.Step(0, Ability::Lance);
    Assert::IsTrue(bar.fired.size() == 1);
    bar.Wait(0.3F);
    Assert::IsTrue(bar.fired.size() == 2 && bar.fired[1].shot.kind == Game::ShotKind::Lance);

    bar.Wait(Game::SHARED_COOLDOWN_SECONDS);
    bar.Step(0, Ability::Cannon);
    bar.Step(0, Ability::Lance); // Much too early.
    bar.Wait(2.0F);
    Assert::IsTrue(bar.fired.size() == 3);
  }

  TEST_METHOD(AHeldKeyNeverFallsSilent)
  {
    Bar bar;
    std::size_t before = 0;
    for (int second = 0; second < 60; second += 3)
    {
      for (std::uint32_t tick = 0; tick < 3 * Game::TICKS_PER_SECOND; ++tick)
      {
        bar.Step(Game::BitOf(Ability::Cannon));
      }
      Assert::IsTrue(bar.fired.size() > before);
      before = bar.fired.size();
    }
    Assert::IsTrue(bar.ship.heat > 50.0F);
  }

  TEST_METHOD(VentingTurnsHeatIntoShield)
  {
    Bar bar;
    bar.target.reset(); // It needs none.
    bar.ship.shield = 0.0F;
    bar.ship.heat = 90.0F;
    bar.ship.isOverheated = true;
    bar.Step(0, Ability::Vent);
    Assert::AreEqual(36.0F, bar.ship.shield, 0.5F);
    Assert::AreEqual(0.0F, bar.ship.heat);
    Assert::IsFalse(bar.ship.isOverheated);
  }

  TEST_METHOD(TheBarSaysWhyItCannotReach)
  {
    Bar bar;
    Assert::IsTrue(Game::FindTargetProblem(bar.ship, bar.target) == Game::TargetProblem::None);
    Assert::IsTrue(Game::FindTargetProblem(bar.ship, std::nullopt) == Game::TargetProblem::NoTarget);
    Assert::IsTrue(Game::FindTargetProblem(bar.ship, Game::AimTarget{.position = {300.0F, 0.0F}}) == Game::TargetProblem::TooFar);
    Assert::IsTrue(Game::FindTargetProblem(bar.ship, Game::AimTarget{.position = {-100.0F, 0.0F}}) == Game::TargetProblem::BesideNose);
    bar.target = {.position = {300.0F, 0.0F}};
    bar.Step(Game::BitOf(Ability::Cannon) | Game::BitOf(Ability::Jam));
    Assert::IsTrue(bar.fired.empty() && !bar.IsJamming());
    Assert::AreEqual(0.0F, bar.ship.heat); // And it costs nothing.
  }
};

} // namespace GameCommonTests
