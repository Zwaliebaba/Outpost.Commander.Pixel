#include "pch.h"

#include "Abilities.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  namespace
  {

    /// A ship with its action bar, and with a target in front of its nose.
    class Bar
    {
    public:
      /// Plays one tick, in which a key may be pressed.
      void Step(Ability _pressed = Ability::None)
      {
        BattleCommand command;
        command.fire = isAttacking;
        command.pressedAbility = _pressed;
        m_isJamming = StepShipAbilities(ship, command, target, fired);
      }
      void Wait(float _seconds)
      {
        const auto tickCount = static_cast<std::uint32_t>(std::ceil(_seconds * static_cast<float>(TICKS_PER_SECOND)));
        for (std::uint32_t i = 0; i < tickCount; ++i)
        {
          Step();
        }
      }
      [[nodiscard]] bool IsJamming() const noexcept
      {
        return m_isJamming;
      }

      CombatShip ship;
      bool isAttacking = false;
      std::optional<AimTarget> target = AimTarget{.position = {150.0F, 0.0F}};
      std::vector<FiredShot> fired;

    private:
      bool m_isJamming = false;
    };

  } // namespace

  TEST_CLASS(AbilitiesTests)
  {
  public:
    TEST_METHOD(TheCannonFiresByItselfAndAims)
    {
      Bar bar;
      bar.Wait(3.0F);
      Assert::IsTrue(bar.fired.empty());
      bar.isAttacking = true;
      for (int second = 0; second < 60; second += 3) // However hot it gets, it never falls silent.
      {
        const std::size_t before = bar.fired.size();
        bar.Wait(3.0F);
        Assert::IsTrue(bar.fired.size() > before);
      }
      Assert::IsTrue(bar.ship.abilities.aimPoints == MAX_AIM_POINTS && bar.ship.heat > 50.0F);
      bar.target = {.position = {0.0F, 100.0F}}; // Beside the nose.
      const std::size_t before = bar.fired.size();
      bar.Wait(3.0F);
      Assert::AreEqual(before, bar.fired.size());
    }

    TEST_METHOD(TheLanceIsWorthWaitingFor)
    {
      const auto damageAfter = [](float _aimSeconds)
      {
        Bar bar;
        bar.isAttacking = true;
        bar.Wait(_aimSeconds);
        bar.Step(Ability::Lance);
        return bar.fired.back().damage;
      };
      Assert::IsTrue(damageAfter(2.5F) > 3.0F * damageAfter(0.5F)); // Three times the aim, and more than three times the damage.
    }

    TEST_METHOD(AnAbilityMakesTheOthersAndTheCannonWait)
    {
      Bar bar;
      bar.isAttacking = true;
      bar.Step(Ability::Burner);
      bar.Step(Ability::Lance);
      bar.Wait(0.5F);
      Assert::IsTrue(bar.fired.size() == 1 && bar.fired[0].shot.kind == ShotKind::Burner);
      bar.Step(Ability::Jam); // Does not wait.
      Assert::IsTrue(bar.IsJamming());
      Assert::IsTrue(bar.ship.abilities.jamSeconds > 9.0F);
      bar.Step(Ability::Jam);
      Assert::IsFalse(bar.IsJamming());
      bar.Wait(0.6F);
      Assert::IsTrue(bar.fired.size() == 2 && bar.fired[1].shot.kind == ShotKind::Cannon);
    }

    TEST_METHOD(APressThatComesALittleEarlyIsRemembered)
    {
      Bar bar;
      bar.Step(Ability::Burner);
      bar.Wait(SHARED_COOLDOWN_SECONDS - 0.2F);
      bar.Step(Ability::Lance);
      Assert::IsTrue(bar.fired.size() == 1);
      bar.Wait(0.3F);
      Assert::IsTrue(bar.fired.size() == 2 && bar.fired[1].shot.kind == ShotKind::Lance);
      bar.Step(Ability::Lance); // Much too early.
      bar.Wait(2.0F);
      Assert::IsTrue(bar.fired.size() == 2);
    }

    TEST_METHOD(VentingTurnsHeatIntoShield)
    {
      Bar bar;
      bar.target.reset(); // It needs none.
      bar.ship.shield = 0.0F;
      bar.ship.heat = 90.0F;
      bar.ship.isOverheated = true;
      bar.Step(Ability::Vent);
      Assert::AreEqual(36.0F, bar.ship.shield, 0.5F);
      Assert::AreEqual(0.0F, bar.ship.heat);
      Assert::IsFalse(bar.ship.isOverheated);
    }

    TEST_METHOD(TheBarSaysWhyItCannotReach)
    {
      Bar bar;
      Assert::IsTrue(FindTargetProblem(bar.ship, Ability::Lance, bar.target) == TargetProblem::None);
      Assert::IsTrue(FindTargetProblem(bar.ship, Ability::Lance, std::nullopt) == TargetProblem::NoTarget);
      Assert::IsTrue(FindTargetProblem(bar.ship, Ability::Lance, AimTarget{.position = {300.0F, 0.0F}}) == TargetProblem::TooFar);
      Assert::IsTrue(FindTargetProblem(bar.ship, Ability::Lance, AimTarget{.position = {-100.0F, 0.0F}}) == TargetProblem::BesideNose);
      bar.target = {.position = {300.0F, 0.0F}};
      bar.isAttacking = true;
      bar.Step(Ability::Lance);
      bar.Step(Ability::Jam);
      Assert::IsTrue(bar.fired.empty() && !bar.IsJamming());
      Assert::AreEqual(0.0F, bar.ship.heat); // And it costs nothing.
      bar.target = {.position = {-100.0F, 0.0F}};
      bar.Step(Ability::Jam);
      Assert::IsTrue(bar.IsJamming()); // In every direction.
    }
  };

} // namespace GameCommonTests
