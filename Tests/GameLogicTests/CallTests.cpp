#include "pch.h"

#include "Battle.h"
#include "Obstacles.h"
#include "Raider.h"
#include "Round.h"

using namespace Game;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

  namespace
  {

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;
    constexpr Belongings ONE_FIND{.stored = {}, .fitted = FindSet::FromBits(0b1)};

    /// Where somebody is who played the first evening to its end.
    Story AfterTheEvening()
    {
      Story story;
      story.power = Power::Full;
      story.raiderCount = 1;
      story.Learn(Word::MadeBeds);
      story.hasReadLog = true;
      return story;
    }

    /// Lets time pass for one Raider, which sees somebody or not.
    void Wait(Raider& _raider, const RaiderSenses& _senses, std::uint32_t _ticks)
    {
      for (std::uint32_t i = 0; i < _ticks; ++i)
      {
        static_cast<void>(_raider.Step(_senses, {}, false));
      }
    }

    std::size_t StandingCount(const Progress& _progress, const Belongings& _belongings, const Story& _story)
    {
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), _progress, _belongings, _story);
      // The scanner shows whoever is there, and looks around for a while.
      std::array<bool, RAIDER_COUNT> isThere{};
      for (std::uint32_t i = 0; i < 20 * SECOND; ++i)
      {
        // The nose goes around once.
        const float radians = static_cast<float>(i) / static_cast<float>(SECOND) * 0.4F;
        const BattleCommand command{.input = {}, .aimPosition = {1000.0F * std::cos(radians), 1000.0F * std::sin(radians)}, .fire = true};
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{command});
        const BattleSnapshot state = battle.Snapshot(0);
        for (std::size_t k = 0; k < RAIDER_COUNT; ++k)
        {
          isThere[k] = isThere[k] || state.contacts[k].state != ContactState::Unknown;
        }
      }
      return static_cast<std::size_t>(std::ranges::count(isThere, true));
    }

  } // namespace

  TEST_CLASS(CallTests)
  {
  public:
    TEST_METHOD(ARaiderCallsOnceEachTimeItIsSure)
    {
      const RaiderSenses seen{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}};
      Raider raider(RaiderKind::Lurker, {0.0F, 0.0F});
      Wait(raider, seen, SECOND);
      Assert::IsFalse(raider.WantsToCall());
      Assert::IsTrue(raider.IsIdle());
      raider.Hurt(1.0F, {-100.0F, 0.0F});
      Assert::IsTrue(raider.WantsToCall());
      Assert::IsFalse(raider.IsIdle());

      raider.Call(true);
      Assert::IsTrue(raider.IsCalling());
      Assert::IsFalse(raider.WantsToCall());
      Wait(raider, {}, 12 * SECOND); // Nobody is there any more, and it forgets.
      Assert::IsFalse(raider.IsCalling());
      Assert::IsTrue(raider.IsIdle());
      raider.Hurt(1.0F, {-100.0F, 0.0F});
      Assert::IsTrue(raider.WantsToCall());
    }

    TEST_METHOD(ACallThatNobodyHearsDoesNotShow)
    {
      Raider raider(RaiderKind::Ram, {0.0F, 0.0F});
      raider.Hurt(1.0F, {-100.0F, 0.0F});
      raider.Call(false);
      Assert::IsFalse(raider.IsCalling());
      Assert::IsFalse(raider.WantsToCall());
    }

    TEST_METHOD(WhoeverFleesGoesToAnotherOne)
    {
      const auto fleeTowards = [](std::optional<DirectX::XMFLOAT2> _helper)
      {
        Raider raider(RaiderKind::Ram, {0.0F, 0.0F});
        raider.Hurt(raider.Hull() * 0.9F, {-100.0F, 0.0F});
        const RaiderSenses senses{.isTargetSeen = true, .targetPosition = {-100.0F, 0.0F}, .helperPosition = _helper};
        Wait(raider, senses, 4 * SECOND);
        Assert::IsTrue(raider.IsFleeing());
        return raider.Ship().position;
      };
      Assert::IsTrue(fleeTowards(std::nullopt).x > 100.0F);
      const DirectX::XMFLOAT2 place = fleeTowards(DirectX::XMFLOAT2{0.0F, 400.0F});
      Assert::IsTrue(place.y > 100.0F && place.x < 60.0F);
    }

    TEST_METHOD(ACallWakesTheOneBesideItAndTheWindowSaysSoBefore)
    {
      // Whoever attacks at once is heard in most fights, and never without a warning in the window.
      const std::vector<Rock> rocks = BuildRockField();
      int calledCount = 0;
      for (std::uint32_t seed = 0; seed < 24; ++seed)
      {
        Battle battle(Scenario::FightOnly, std::nullopt, {0, 0, 0});
        battle.Introduce(battle.Join().value_or(0), ProgressAt(1, 0.5F));
        Newcomer newcomer(seed, 0.6F, true);
        BattleSnapshot state = battle.Snapshot(0);
        bool hasCalled = false;
        for (std::uint32_t i = 0; i < 90 * SECOND && !hasCalled && state.outcome <= Outcome::Fighting; ++i)
        {
          const BattleSnapshot before = state;
          battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{newcomer.Decide(state, rocks)});
          state = battle.Snapshot(0);
          for (std::size_t k = 0; k < RAIDER_COUNT; ++k)
          {
            if (!state.contacts[k].isCalling)
            {
              continue;
            }
            hasCalled = true;
            if (before.contacts[k].isFleeing)
            {
              continue; // It calls in the moment that somebody comes within reach.
            }
            Assert::IsTrue(before.contacts[k].state != ContactState::Seen || before.contacts[k].wouldBringOthers);
          }
        }
        calledCount += hasCalled ? 1 : 0;
      }
      Assert::IsTrue(calledCount >= 4);
    }

    TEST_METHOD(PullingOneAwayBeatsChargingIn)
    {
      // The check of Design/18-Plan.md: the same hands, and only one of them waits until nobody would hear the call.
      constexpr std::uint32_t ROUNDS = 40;
      constexpr Battle::LevelsAbove HARD{4, 2, 0};
      const Progress progress = ProgressAt(1, 0.7F);
      const auto play = [&](KeyHabit _habit)
      { return PlayAll(ROUNDS, [&](std::uint32_t _seed) { return PlayRound(progress, HARD, _seed, _habit); }); };
      const std::vector<RoundResult> pulls = play(KeyHabit::Chooses);
      const std::vector<RoundResult> charges = play(KeyHabit::Charges);
      const auto percent = [](const std::vector<RoundResult>& _rounds, bool RoundResult::*_what)
      { return static_cast<int>(std::ranges::count_if(_rounds, _what)) * 100 / static_cast<int>(ROUNDS); };
      Assert::IsTrue(percent(pulls, &RoundResult::isWon) >= percent(charges, &RoundResult::isWon) + 15);
      Assert::IsTrue(percent(pulls, &RoundResult::hadTwoAwake) * 2 < percent(charges, &RoundResult::hadTwoAwake));
    }

    TEST_METHOD(TheCampStandsOnlyAfterTheEveningAndTheFirstFind)
    {
      Assert::AreEqual(std::size_t{0}, StandingCount({}, {}, {}));
      Assert::AreEqual(std::size_t{0}, StandingCount({}, ONE_FIND, {}));
      Assert::AreEqual(std::size_t{0}, StandingCount({}, {}, AfterTheEvening()));
      Assert::AreEqual(std::size_t{2}, StandingCount({}, ONE_FIND, AfterTheEvening()));
    }

    TEST_METHOD(AFriendOnTheirFirstEveningKeepsTheCampAway)
    {
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), {}, ONE_FIND, AfterTheEvening());
      battle.Introduce(battle.Join().value_or(1), {}, {}, {});
      for (std::uint32_t i = 0; i < 20 * SECOND; ++i)
      {
        const BattleCommand command{.input = {}, .aimPosition = {1000.0F, -500.0F}, .fire = true}; // Towards the camp.
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{command, command});
        const BattleSnapshot state = battle.Snapshot(0);
        Assert::IsTrue(std::ranges::all_of(state.contacts, [](const Contact& _c) { return _c.state == ContactState::Unknown; }));
      }
    }
  };

} // namespace GameLogicTests
