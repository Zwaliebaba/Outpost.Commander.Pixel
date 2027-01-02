#include "pch.h"

#include "Battle.h"
#include "Parallel.h"
#include "Round.h"
#include "Solids.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace DirectX;

namespace GameLogicTests
{

  namespace
  {

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;

    Story StoryAt(Trail _trail)
    {
      Story story = StoryAfterTheEvening();
      story.trail = _trail;
      story.secondShip.isLookedAt = true;
      return story;
    }

    /// Somebody who fights like the Newcomer, flies home when the ship is badly damaged, and comes back when it is whole.
    class HomeComer
    {
    public:
      HomeComer(std::uint32_t _seed, bool _goesHome)
        : m_newcomer(_seed + 11, 0.4F + 0.5F * static_cast<float>(_seed * 37 % 101) / 100.0F, true, _seed % 2 == 1),
          m_goesHome(_goesHome)
      {
      }

      BattleCommand Decide(const BattleSnapshot& _state, std::span<const Rock> _rocks)
      {
        constexpr float BADLY_DAMAGED = 0.35F;
        constexpr float WHOLE = 0.97F;
        constexpr std::array<XMFLOAT2, 3> PLACES{{FAR_PATROL_PLACE, {-528.0F, -360.0F}, {100.0F, 300.0F}}};
        const float hull = _state.ship.HullFraction();
        m_isRepairing = m_goesHome && (hull < BADLY_DAMAGED || (m_isRepairing && hull < WHOLE));
        BattleCommand command;
        const auto isThere = [](const Contact& _contact)
        { return _contact.state == ContactState::Seen || _contact.state == ContactState::Trace; };
        if (m_isRepairing)
        {
          command = GoTo(_state, DOCK_PLACE, 30.0F, _rocks);
        }
        else if (std::ranges::any_of(_state.contacts, isThere))
        {
          command = m_newcomer.Decide(_state, _rocks);
        }
        else
        {
          const XMFLOAT2& place = PLACES[m_placeIndex];
          m_placeIndex = DistanceBetween(place, _state.ship.flight.position) < 70.0F ? (m_placeIndex + 1) % PLACES.size() : m_placeIndex;
          command = GoTo(_state, place, 1.0F, _rocks);
        }
        m_unsticker.Step(command, _state.ship.flight);
        return command;
      }

    private:
      BattleCommand GoTo(const BattleSnapshot& _state, const XMFLOAT2& _place, float _nearUnits, std::span<const Rock> _rocks)
      {
        BattleCommand command;
        const bool isNear = DistanceBetween(_place, _state.ship.flight.position) < _nearUnits;
        m_newcomer.Fly(command, _state.ship.flight, _place, isNear, _rocks);
        return command;
      }

      Newcomer m_newcomer;
      Unsticker m_unsticker;
      bool m_goesHome;
      bool m_isRepairing = false;
      std::size_t m_placeIndex = 0;
    };

    struct Evening
    {
      bool isWon = false;
      bool isLost = false;
      bool wasRepaired = false;      // By the station.
      bool wasRepairedEarly = false; // While the fight was not over.
    };

    /// Against the three Raiders that are there after the courier, up to four levels above a beginner.
    Evening Play(std::uint32_t _seed, bool _goesHome)
    {
      constexpr std::uint32_t MOST_SECONDS = 300;
      constexpr float FASTEST_PATCH = 4.0F * TICK_SECONDS; // By the own crew, anywhere.
      static const std::vector<Rock> ROCKS = BuildSolids(BuildRockField());
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), ProgressAt(2, 0.5F), Wearing({FindKind::Scanner}), StoryAt(Trail::CourierSent));
      HomeComer player(_seed, _goesHome);
      Evening evening;
      BattleSnapshot state = battle.Snapshot(0);
      std::array<bool, RAIDER_COUNT> isDestroyed{};
      for (std::uint32_t i = 0; i < MOST_SECONDS * SECOND && !evening.isWon && !evening.isLost; ++i)
      {
        const float hullBefore = state.ship.hull;
        const std::uint8_t levelBefore = state.ship.progress.level;
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{player.Decide(state, ROCKS)});
        state = battle.Snapshot(0);
        const bool isRepaired =
          state.ship.hull > hullBefore + FASTEST_PATCH && state.ship.progress.level == levelBefore && !state.ship.isPod;
        evening.wasRepaired = evening.wasRepaired || isRepaired;
        evening.wasRepairedEarly = evening.wasRepairedEarly || (isRepaired && RepairWaitSeconds(state.ship) > 0.0F);
        for (std::size_t k = 0; k < RAIDER_COUNT; ++k)
        {
          isDestroyed[k] = isDestroyed[k] || state.contacts[k].state == ContactState::Destroyed;
        }
        evening.isWon = std::ranges::all_of(isDestroyed, std::identity{});
        evening.isLost = state.ship.isPod;
      }
      return evening;
    }

    /// How far from the dock the nearest Raider is when somebody who flies to a place first sees one.
    float FirstSeenFromHome(Trail _trail, const XMFLOAT2& _place)
    {
      constexpr std::uint32_t MOST_SECONDS = 30;
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      Battle battle;
      battle.Introduce(battle.Join().value_or(0), {}, Wearing({FindKind::Scanner}), StoryAt(_trail));
      Newcomer hand(1, 0.5F, false);
      for (std::uint32_t i = 0; i < MOST_SECONDS * SECOND; ++i)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        const auto raider = std::ranges::find(state.contacts, ContactState::Seen, &Contact::state);
        if (raider != state.contacts.end())
        {
          return DistanceBetween(raider->position, DOCK_PLACE);
        }
        BattleCommand command;
        hand.Fly(command, state.ship.flight, _place, false, rocks);
        battle.Step(std::array<BattleCommand, MAX_COMMANDERS>{command});
      }
      return 0.0F;
    }

    /// What a Ram gains of its hull in so many seconds, after it was shot down to half of it.
    float RecoveredAfter(std::uint32_t _seconds, const RaiderSenses& _senses, float _hullFraction = 0.5F)
    {
      Raider raider(RaiderKind::Ram, {});
      raider.Hurt(raider.Hull() * (1.0F - _hullFraction), {-300.0F, 0.0F});
      for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
      {
        (void)raider.Step(_senses, {}, false);
      }
      return raider.HullFraction() - _hullFraction;
    }

  } // namespace

  TEST_CLASS(HomeTests)
  {
  public:
    TEST_METHOD(TheStationWaitsForTheLastShotAndTheLastHit)
    {
      CombatShip ship;
      Assert::AreEqual(0.0F, RepairWaitSeconds(ship));
      ship.sinceShotSeconds = 3.0F;
      Assert::AreEqual(REPAIR_QUIET_SECONDS - 3.0F, RepairWaitSeconds(ship), 0.001F);
      ship.sinceHurtSeconds = 1.0F;
      Assert::AreEqual(REPAIR_QUIET_SECONDS - 1.0F, RepairWaitSeconds(ship), 0.001F);
      ship.sinceShotSeconds = REPAIR_QUIET_SECONDS;
      ship.sinceHurtSeconds = REPAIR_QUIET_SECONDS;
      Assert::AreEqual(0.0F, RepairWaitSeconds(ship));
    }

    TEST_METHOD(FlyingHomeHelpsAndRepairsNobodyBeforeTheFightIsOver)
    {
      constexpr std::uint32_t COUNT = 40;
      const std::vector<Evening> evenings = PlayAll(COUNT, [](std::uint32_t _i) { return Play(_i, true); });
      Assert::IsTrue(std::ranges::none_of(evenings, &Evening::wasRepairedEarly));
      Assert::IsTrue(std::ranges::any_of(evenings, &Evening::wasRepaired));
      // Measured over 400: 90% won, 4% lost. With the repair in the fight and the Raiders near the dock: 87% and 10%. Forty players are few,
      // so the bounds are three standard deviations away.
      const auto won = std::ranges::count_if(evenings, &Evening::isWon);
      const auto lost = std::ranges::count_if(evenings, &Evening::isLost);
      Assert::IsTrue(won >= 30, std::format(L"{} won", won).c_str());
      Assert::IsTrue(lost <= 5, std::format(L"{} lost", lost).c_str());
    }

    TEST_METHOD(ARaiderRecoversSlowlyOnceItHasForgottenYou)
    {
      constexpr float CLOSE = 0.01F;
      Assert::AreEqual(0.0F, RecoveredAfter(9, {}), CLOSE);
      Assert::AreEqual(0.3F, RecoveredAfter(20, {}), CLOSE); // Ten seconds to forget, and then three in a hundred each second.
      Assert::AreEqual(0.5F, RecoveredAfter(60, {}), CLOSE); // Never more than it had.
      Assert::AreEqual(0.0F, RecoveredAfter(20, {.isTargetSeen = true, .targetPosition = {-300.0F, 0.0F}}), CLOSE);
    }

    TEST_METHOD(ARaiderThatRunsHomeDoesNotRecoverOnTheWay)
    {
      // Somebody follows it to see where it hides. It must stay as weak as it was when they let it go.
      const RaiderSenses senses{.hidingPlace = XMFLOAT2{9000.0F, 0.0F}};
      Assert::AreEqual(0.0F, RecoveredAfter(30, senses, 0.3F), 0.01F);
    }

    TEST_METHOD(ABeginnerMostlyWinsWithoutGoingHome)
    {
      constexpr std::uint32_t COUNT = 40;
      const std::vector<Evening> evenings = PlayAll(COUNT, [](std::uint32_t _i) { return Play(_i, false); });
      // Measured over 400: 68% won, 27% lost. With the Raiders near the dock: 43% and 54%. Forty players win 27 times, give or take 3 for
      // each standard deviation.
      const auto won = std::ranges::count_if(evenings, &Evening::isWon);
      Logger::WriteMessage(std::format(L"{} won", won).c_str());
      Assert::IsTrue(won >= 18, std::format(L"{} won", won).c_str());
    }

    TEST_METHOD(StrongRaidersKeepAwayFromTheDockAfterTheStory)
    {
      constexpr float NOBODY_FIGHTS_FROM_THE_DOCK_UNITS = CombatShip::SEEN_HOT_UNITS + 60.0F;
      Assert::IsTrue(FirstSeenFromHome(Trail::CourierSent, FAR_PATROL_PLACE) > NOBODY_FIGHTS_FROM_THE_DOCK_UNITS);
      const float onTrail = FirstSeenFromHome({}, PATROL_PLACE); // There Ines sends somebody who learns, so they stay near.
      Assert::IsTrue(onTrail > 0.0F && onTrail < NOBODY_FIGHTS_FROM_THE_DOCK_UNITS);
    }
  };

} // namespace GameLogicTests
