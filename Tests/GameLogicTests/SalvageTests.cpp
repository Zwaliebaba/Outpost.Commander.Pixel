#include "pch.h"

#include "Battle.h"
#include "Pilot.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr std::uint32_t SECOND = Game::TICKS_PER_SECOND;

/// One commander from the dock to the last Raider.
class SoloSalvage
{
public:
  SoloSalvage()
  {
    Assert::IsTrue(m_battle.Join().has_value());
  }

  void Step(const Game::BattleCommand& _command)
  {
    m_battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{_command});
  }
  [[nodiscard]] Game::BattleSnapshot Snapshot() const
  {
    return m_battle.Snapshot(0);
  }
  /// Lets a pilot play until something is true, or until time is up.
  template <typename Fn> bool PlayUntil(SalvagePilot& _pilot, std::uint32_t _seconds, Fn _isDone)
  {
    for (std::uint32_t i = 0; i < _seconds * SECOND; ++i)
    {
      const Game::BattleSnapshot state = Snapshot();
      if (_isDone(state))
      {
        return true;
      }
      Game::BattleCommand command = _pilot.Decide(state, m_rocks);
      command.restart = state.outcome == Game::Outcome::Lost;
      Step(command);
    }
    return false;
  }

private:
  Game::Battle m_battle;
  std::vector<Game::Rock> m_rocks = Game::BuildRockField();
};

bool IsLoaded(const Game::BattleSnapshot& _state)
{
  return _state.ship.isLoaded;
}

std::size_t KnownCount(const Game::BattleSnapshot& _state)
{
  return Game::RAIDER_COUNT -
         static_cast<std::size_t>(std::ranges::count(_state.contacts, Game::ContactState::Unknown, &Game::Contact::state));
}

} // namespace

TEST_CLASS(SalvageTests)
{
public:
  TEST_METHOD(EitherFindCanBeBroughtHomeAndTheRestCanBeWon)
  {
    for (const Game::FindKind kind : {Game::FindKind::Scanner, Game::FindKind::Radiator})
    {
      SoloSalvage game;
      SalvagePilot pilot(kind);
      Assert::IsTrue(game.PlayUntil(pilot, 60, IsLoaded));
      Assert::IsTrue(game.Snapshot().finds[static_cast<std::size_t>(kind)].state == Game::FindState::Carried);
      Assert::IsTrue(game.PlayUntil(pilot, 420, [](const Game::BattleSnapshot& _s) { return _s.outcome == Game::Outcome::Won; }));
      const Game::BattleSnapshot end = game.Snapshot();
      Assert::AreEqual(kind == Game::FindKind::Scanner, end.ship.hasScanner);
      Assert::AreEqual(kind == Game::FindKind::Radiator, end.ship.hasRadiator);
      Assert::IsFalse(end.ship.isLoaded);
    }
  }

  TEST_METHOD(NothingThreatensUntilSomethingIsTaken)
  {
    SoloSalvage game;
    SalvagePilot pilot(Game::FindKind::Radiator);
    Assert::IsTrue(game.PlayUntil(pilot, 60,
                                  [](const Game::BattleSnapshot& _s)
                                  {
                                    Assert::IsTrue(_s.marks.empty() && !_s.isSeen);
                                    Assert::AreEqual(std::size_t{0}, KnownCount(_s));
                                    return _s.ship.isLoaded;
                                  }));
    const auto isRamKnown = [](const Game::BattleSnapshot& _s) { return KnownCount(_s) > 0; };
    Assert::IsTrue(game.PlayUntil(pilot, 30, isRamKnown));
  }

  TEST_METHOD(ThereIsRoomForOneAndTheOtherWaits)
  {
    SoloSalvage game;
    SalvagePilot first(Game::FindKind::Scanner);
    Assert::IsTrue(game.PlayUntil(first, 60, IsLoaded));
    SalvagePilot second(Game::FindKind::Radiator);
    const auto isSwapped = [](const Game::BattleSnapshot& _s) { return _s.finds[1].state == Game::FindState::Carried; };
    Assert::IsTrue(game.PlayUntil(second, 20, isSwapped));
    Assert::IsTrue(game.Snapshot().finds[0].state == Game::FindState::Floating);
    Assert::IsTrue(game.Snapshot().ship.isLoaded);
  }

  TEST_METHOD(ALoadedShipIsSlowerButFasterThanARam)
  {
    const auto speedOf = [](bool _isLoaded)
    {
      Game::CombatShip ship;
      ship.isLoaded = _isLoaded;
      const Game::BattleCommand command{.input = {.thrust = true}, .aimPosition = {100000.0F, 0.0F}};
      for (std::uint32_t i = 0; i < 4 * SECOND; ++i)
      {
        Game::StepShipFlight(ship, command, {});
      }
      return ship.flight.velocity.x;
    };
    constexpr float RAM_UNITS_PER_SECOND = 105.0F;
    Assert::IsTrue(speedOf(true) < 0.8F * speedOf(false));
    Assert::IsTrue(speedOf(true) > RAM_UNITS_PER_SECOND + 5.0F);
  }

  TEST_METHOD(DroppingIsAtOnceAndMakesTheShipLight)
  {
    SoloSalvage game;
    SalvagePilot pilot(Game::FindKind::Scanner);
    Assert::IsTrue(game.PlayUntil(pilot, 60, IsLoaded));
    game.Step({.input = {}, .drop = true});
    const Game::BattleSnapshot state = game.Snapshot();
    Assert::IsFalse(state.ship.isLoaded);
    Assert::IsTrue(state.finds[0].state == Game::FindState::Floating);
    Assert::AreEqual(0.0F, DistanceBetween(state.finds[0].position, state.ship.flight.position), 3.0F);
  }

  TEST_METHOD(ALostShipLeavesTheFindWhereItFellAndTheNewOneCanFetchIt)
  {
    SoloSalvage game;
    SalvagePilot pilot(Game::FindKind::Radiator);
    Assert::IsTrue(game.PlayUntil(pilot, 60, IsLoaded));
    // Flies to the Ram and waits there for what it does.
    for (std::uint32_t i = 0; i < 300 * SECOND && game.Snapshot().outcome == Game::Outcome::Fighting; ++i)
    {
      const Game::Contact ram = game.Snapshot().contacts[0];
      const bool isNear = DistanceBetween(ram.position, game.Snapshot().ship.flight.position) < 90.0F;
      const bool isKnown = ram.state != Game::ContactState::Unknown;
      game.Step({.input = {.thrust = isKnown && !isNear, .brake = isNear}, .aimPosition = ram.position});
    }
    const Game::BattleSnapshot lost = game.Snapshot();
    Assert::IsTrue(lost.outcome == Game::Outcome::Lost);
    Assert::IsTrue(lost.finds[1].state == Game::FindState::Floating);
    Assert::IsTrue(DistanceBetween(lost.finds[1].position, lost.ship.flight.position) < Game::WORK_REACH_UNITS);
    game.Step({.input = {}, .restart = true});
    const Game::BattleSnapshot again = game.Snapshot();
    Assert::IsTrue(again.outcome == Game::Outcome::Fighting && !again.ship.isLoaded);
    Assert::IsTrue(Game::IsAtDock(again.ship.flight));
    Assert::IsTrue(again.finds[1].state == Game::FindState::Floating);
    Assert::IsTrue(game.PlayUntil(pilot, 420, [](const Game::BattleSnapshot& _s) { return _s.outcome == Game::Outcome::Won; }));
  }

  TEST_METHOD(EachCommanderHasTheirOwnFinds)
  {
    Game::Battle battle;
    Assert::IsTrue(battle.Join().has_value() && battle.Join().has_value());
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    std::array<SalvagePilot, 2> pilots{SalvagePilot(Game::FindKind::Scanner), SalvagePilot(Game::FindKind::Scanner)};
    std::array<bool, 2> hasTaken{};
    for (std::uint32_t i = 0; i < 60 * SECOND && !(hasTaken[0] && hasTaken[1]); ++i)
    {
      std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{};
      for (std::size_t j = 0; j < pilots.size(); ++j)
      {
        const Game::BattleSnapshot state = battle.Snapshot(j);
        hasTaken[j] = hasTaken[j] || state.finds[0].state == Game::FindState::Carried;
        commands[j] = pilots[j].Decide(state, rocks);
      }
      battle.Step(commands);
    }
    Assert::IsTrue(hasTaken[0] && hasTaken[1]);
  }

  TEST_METHOD(ARadiatorCoolsAndAScannerSlowsTheCannon)
  {
    const auto play = [](bool _hasScanner, bool _hasRadiator)
    {
      const Game::AimTarget target{.position = {150.0F, 0.0F}};
      Game::CombatShip ship;
      ship.hasScanner = _hasScanner;
      ship.hasRadiator = _hasRadiator;
      std::vector<Game::FiredShot> fired;
      for (std::uint32_t i = 0; i < 10 * SECOND; ++i)
      {
        static_cast<void>(Game::StepShipAbilities(ship, {.input = {}, .fire = true}, target, fired));
      }
      return std::pair{fired.size(), ship.heat};
    };
    Assert::IsTrue(play(true, false).first < play(false, false).first);
    Assert::IsTrue(play(false, true).second < 0.8F * play(false, false).second);
  }
};

} // namespace GameLogicTests
