#include "pch.h"

#include "Battle.h"
#include "Odds.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    constexpr std::uint32_t SECOND = TICKS_PER_SECOND;

    int KnownTraits(const Contact& _contact)
    {
      return (_contact.heat != HeatTrait::Unknown ? 1 : 0) + (_contact.motion != MotionTrait::Unknown ? 1 : 0) +
             (_contact.material != MaterialTrait::Unknown ? 1 : 0) + (_contact.rhythm != RhythmTrait::Unknown ? 1 : 0);
    }

    struct Found
    {
      int mostTraits = 0;
      bool isKindUnderstood = false;
    };

    /// Lies still in the fight, and looks closer or not at the Ram that flies its round.
    Found Watch(bool _isConsidering, std::uint32_t _seconds)
    {
      Battle battle{Scenario::FightOnly};
      Assert::IsTrue(battle.Join().has_value());
      Found found;
      for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
      {
        std::array<BattleCommand, MAX_COMMANDERS> commands{};
        commands[0].input.brake = true;
        commands[0].isConsidering = _isConsidering;
        commands[0].targetIndex = 0;
        battle.Step(commands);
        for (const Contact& contact : battle.Snapshot(0).contacts)
        {
          found.mostTraits = std::max(found.mostTraits, KnownTraits(contact));
          found.isKindUnderstood = found.isKindUnderstood || contact.isUnderstood;
          // What nobody sees has no name, no hull and no odds.
          Assert::IsTrue(contact.state == ContactState::Seen || (contact.odds == Odds::Unknown && !contact.isSeeingYou));
        }
      }
      return found;
    }

  } // namespace

  TEST_CLASS(ConsiderTests)
  {
  public:
    TEST_METHOD(ACloserLookAddsTraitsAndWithoutItThereIsOnlyHeat)
    {
      Assert::AreEqual(1, Watch(false, 20).mostTraits);
      Assert::IsTrue(Watch(true, 20).mostTraits >= 2);
    }

    TEST_METHOD(WatchingARaiderTeachesHowItsKindFights)
    {
      // Flies to the Ram and looks at it. Before it has been looked at long enough, there are no odds.
      Battle battle{Scenario::FightOnly};
      Assert::IsTrue(battle.Join().has_value());
      std::uint32_t lookedTicks = 0;
      bool isLearned = false;
      for (std::uint32_t i = 0; i < 60 * SECOND && !isLearned; ++i)
      {
        const BattleSnapshot state = battle.Snapshot(0);
        const Contact& ram = state.contacts[0];
        const bool isSeen = ram.state == ContactState::Seen;
        std::array<BattleCommand, MAX_COMMANDERS> commands{};
        constexpr DirectX::XMFLOAT2 WHERE_THE_RAM_STARTS{360.0F, -240.0F};
        const bool isKnown = ram.state != ContactState::Unknown;
        commands[0].aimPosition = isKnown ? ram.position : WHERE_THE_RAM_STARTS;
        commands[0].input.thrust = !isSeen;
        commands[0].input.brake = isSeen;
        commands[0].isConsidering = true;
        commands[0].targetIndex = 0;
        if (isSeen)
        {
          Assert::IsTrue(ram.isUnderstood == (ram.odds != Odds::Unknown));
          isLearned = ram.isUnderstood;
          lookedTicks += isLearned ? 0 : 1;
        }
        battle.Step(commands);
      }
      Assert::IsTrue(isLearned && lookedTicks > 0);
      // Behind a rock the scanner goes on with a trait, so the look can be spread over two times that it is in sight.
      Assert::IsTrue(lookedTicks <= 2 * static_cast<std::uint32_t>(CONSIDER_SECONDS) * SECOND);
    }

    TEST_METHOD(TheOddsFollowTheStateOfTheShip)
    {
      const Raider ram(RaiderKind::Ram, {});
      CombatShip ship;
      const Odds whole = OddsAgainst(ram, ship);
      ship.fitted.Add(FindKind::Afterburner); // Good for the way home, and hardly for a fight.
      Assert::IsTrue(OddsAgainst(ram, ship) == whole);
      ship.fitted = {};
      ship.holdCount = 2;
      ship.shield = ship.FullShield();
      const Raider higher(RaiderKind::Ram, {}, 3);
      Assert::IsTrue(OddsAgainst(higher, CombatShip{}) == Odds::Even);
      Assert::IsTrue(OddsAgainst(higher, ship) == Odds::Bad);
      ship.holdCount = 0;
      ship.hull = 20.0F;
      ship.shield = 0.0F;
      Assert::IsTrue(OddsAgainst(ram, ship) == Odds::LeaveNow);
      Raider broken(RaiderKind::Ram, {});
      broken.Hurt(450.0F, {});
      Assert::IsTrue(OddsAgainst(broken, CombatShip{}) == Odds::Easy);
      // A Lurker is the easier one of the two, by far.
      Assert::IsTrue(OddsAgainst(Raider(RaiderKind::Lurker, {}, 5), CombatShip{}) == Odds::Good);
      Assert::IsTrue(OddsAgainst(Raider(RaiderKind::Ram, {}, 5), CombatShip{}) == Odds::Bad);
    }
  };

} // namespace GameLogicTests
