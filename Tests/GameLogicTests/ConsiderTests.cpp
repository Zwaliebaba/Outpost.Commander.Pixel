#include "pch.h"

#include "Battle.h"
#include "Odds.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr std::uint32_t SECOND = Game::TICKS_PER_SECOND;

int KnownTraits(const Game::Contact& _contact)
{
  return (_contact.heat != Game::HeatTrait::Unknown ? 1 : 0) + (_contact.motion != Game::MotionTrait::Unknown ? 1 : 0) +
         (_contact.material != Game::MaterialTrait::Unknown ? 1 : 0) + (_contact.rhythm != Game::RhythmTrait::Unknown ? 1 : 0);
}

struct Found
{
  int mostTraits = 0;
  bool isKindUnderstood = false;
};

/// Lies still in the fight, and looks closer or not at the Ram that flies its round.
Found Watch(bool _isConsidering, std::uint32_t _seconds)
{
  Game::Battle battle{Game::Scenario::FightOnly};
  Assert::IsTrue(battle.Join().has_value());
  Found found;
  for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
  {
    std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{};
    commands[0].input.brake = true;
    commands[0].isConsidering = _isConsidering;
    commands[0].targetIndex = 0;
    battle.Step(commands);
    for (const Game::Contact& contact : battle.Snapshot(0).contacts)
    {
      found.mostTraits = std::max(found.mostTraits, KnownTraits(contact));
      found.isKindUnderstood = found.isKindUnderstood || contact.isUnderstood;
      // What nobody sees has no name, no hull and no odds.
      Assert::IsTrue(contact.state == Game::ContactState::Seen || (contact.odds == Game::Odds::Unknown && !contact.isSeeingYou));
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
    Game::Battle battle{Game::Scenario::FightOnly};
    Assert::IsTrue(battle.Join().has_value());
    std::uint32_t lookedTicks = 0;
    bool isLearned = false;
    for (std::uint32_t i = 0; i < 60 * SECOND && !isLearned; ++i)
    {
      const Game::BattleSnapshot state = battle.Snapshot(0);
      const Game::Contact& ram = state.contacts[0];
      const bool isSeen = ram.state == Game::ContactState::Seen;
      std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{};
      constexpr DirectX::XMFLOAT2 WHERE_THE_RAM_STARTS{360.0F, -240.0F};
      const bool isKnown = ram.state != Game::ContactState::Unknown;
      commands[0].aimPosition = isKnown ? ram.position : WHERE_THE_RAM_STARTS;
      commands[0].input.thrust = !isSeen;
      commands[0].input.brake = isSeen;
      commands[0].isConsidering = true;
      commands[0].targetIndex = 0;
      if (isSeen)
      {
        Assert::IsTrue(ram.isUnderstood == (ram.odds != Game::Odds::Unknown));
        isLearned = ram.isUnderstood;
        lookedTicks += isLearned ? 0 : 1;
      }
      battle.Step(commands);
    }
    Assert::IsTrue(isLearned && lookedTicks > 0);
    // Behind a rock the scanner goes on with a trait, so the look can be spread over two times that it is in sight.
    Assert::IsTrue(lookedTicks <= 2 * static_cast<std::uint32_t>(Game::CONSIDER_SECONDS) * SECOND);
  }

  TEST_METHOD(TheOddsFollowTheStateOfTheShip)
  {
    const Game::Raider ram(Game::RaiderKind::Ram, {});
    Game::CombatShip ship;
    const Game::Odds whole = Game::OddsAgainst(ram, ship);
    ship.fitted.Add(Game::FindKind::Afterburner); // Good for the way home, and hardly for a fight.
    Assert::IsTrue(Game::OddsAgainst(ram, ship) == whole);
    ship.fitted = {};
    ship.holdCount = 2;
    ship.shield = ship.FullShield();
    const Game::Raider higher(Game::RaiderKind::Ram, {}, 3);
    Assert::IsTrue(Game::OddsAgainst(higher, Game::CombatShip{}) == Game::Odds::Even);
    Assert::IsTrue(Game::OddsAgainst(higher, ship) == Game::Odds::Bad);
    ship.holdCount = 0;
    ship.hull = 20.0F;
    ship.shield = 0.0F;
    Assert::IsTrue(Game::OddsAgainst(ram, ship) == Game::Odds::LeaveNow);
    Game::Raider broken(Game::RaiderKind::Ram, {});
    broken.Hurt(450.0F, {});
    Assert::IsTrue(Game::OddsAgainst(broken, Game::CombatShip{}) == Game::Odds::Easy);
    // A Lurker is the easier one of the two, by far.
    Assert::IsTrue(Game::OddsAgainst(Game::Raider(Game::RaiderKind::Lurker, {}, 5), Game::CombatShip{}) == Game::Odds::Good);
    Assert::IsTrue(Game::OddsAgainst(Game::Raider(Game::RaiderKind::Ram, {}, 5), Game::CombatShip{}) == Game::Odds::Bad);
  }
};

} // namespace GameLogicTests
