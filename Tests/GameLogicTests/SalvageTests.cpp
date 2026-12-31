#include "pch.h"

#include "Battle.h"
#include "Pilot.h"
#include "Round.h"
#include "SalvageRun.h"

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

using Game::FindKind;
using Game::FindState;

bool IsLoaded(const Game::BattleSnapshot& _state)
{
  return _state.ship.holdCount > 0;
}

FindState StateIn(const Game::FindList& _finds, FindKind _kind)
{
  return _finds[static_cast<std::size_t>(_kind)].state;
}

std::size_t KnownCount(const Game::BattleSnapshot& _state)
{
  return Game::RAIDER_COUNT -
         static_cast<std::size_t>(std::ranges::count(_state.contacts, Game::ContactState::Unknown, &Game::Contact::state));
}

/// A ship that is put where the test wants it, and nobody else.
class Workshop
{
public:
  explicit Workshop(const Game::Belongings& _belongings = {})
    : m_run(_belongings)
  {
    m_run.Load(ship);
  }

  void HoldWork(float _seconds)
  {
    for (int i = 0; i < static_cast<int>(_seconds * static_cast<float>(SECOND)); ++i)
    {
      static_cast<void>(m_run.Step(ship, {.input = {}, .work = true}, {}));
    }
  }
  void Press(const Game::BattleCommand& _command)
  {
    static_cast<void>(m_run.Step(ship, _command, {}));
  }
  void Take(FindKind _kind)
  {
    ship.flight.position = Game::FIND_PLACES[static_cast<std::size_t>(_kind)];
    HoldWork(TAKE_SECONDS);
    Press({});
  }
  void GoInside(const Game::BattleCommand& _command)
  {
    m_run.StepInHangar(ship, _command);
  }
  void Change(FindKind _kind)
  {
    GoInside({.input = {}, .changedFind = static_cast<std::uint8_t>(_kind)});
  }
  [[nodiscard]] FindState StateOf(FindKind _kind) const
  {
    return StateIn(m_run.Finds(), _kind);
  }
  [[nodiscard]] Game::SalvageRun& Run()
  {
    return m_run;
  }

  Game::CombatShip ship;

private:
  static constexpr float TAKE_SECONDS = 2.6F;
  Game::SalvageRun m_run;
};

} // namespace

TEST_CLASS(SalvageTests)
{
public:
  TEST_METHOD(SomeFindsCanBeBroughtHomeInOneFlightAndTheRestCanBeWon)
  {
    SoloSalvage game;
    SalvagePilot pilot{FindKind::Scanner, FindKind::Radiator, FindKind::Afterburner}; // Each brings one Raider, and all three have to go.
    Assert::IsTrue(game.PlayUntil(pilot, 60, [](const Game::BattleSnapshot& _s) { return _s.ship.holdCount == 3; }));
    Assert::IsTrue(game.PlayUntil(pilot, 420, [](const Game::BattleSnapshot& _s) { return _s.outcome == Game::Outcome::Won; }));
    const Game::BattleSnapshot end = game.Snapshot();
    Assert::IsTrue(end.ship.fitted == Wearing({FindKind::Scanner, FindKind::Radiator, FindKind::Afterburner}).fitted);
    Assert::IsTrue(end.ship.holdCount == 0);
  }

  TEST_METHOD(NothingThreatensUntilSomethingIsTaken)
  {
    SoloSalvage game;
    SalvagePilot pilot{FindKind::Radiator};
    Assert::IsTrue(game.PlayUntil(pilot, 60,
                                  [](const Game::BattleSnapshot& _s)
                                  {
                                    Assert::IsTrue(_s.marks.empty() && !_s.isSeen);
                                    Assert::AreEqual(std::size_t{0}, KnownCount(_s));
                                    return IsLoaded(_s);
                                  }));
    Assert::IsTrue(game.PlayUntil(pilot, 30, [](const Game::BattleSnapshot& _s) { return KnownCount(_s) > 0; }));
  }

  TEST_METHOD(EachFindTakenBringsAStrongerRaiderBeforeTheNextIsOnBoard)
  {
    SoloSalvage game;
    SalvagePilot pilot{FindKind::Scanner, FindKind::Plate, FindKind::ShortCannon};
    std::array<std::size_t, Game::HOLD_SIZE> known{};
    Assert::IsTrue(game.PlayUntil(pilot, 60,
                                  [&](const Game::BattleSnapshot& _s)
                                  {
                                    if (_s.ship.holdCount < 3)
                                    {
                                      known[_s.ship.holdCount] = std::max(known[_s.ship.holdCount], KnownCount(_s));
                                      return false;
                                    }
                                    return true;
                                  }));
    Assert::AreEqual(std::size_t{0}, known[0]);
    Assert::AreEqual(std::size_t{1}, known[1]);
    Assert::AreEqual(std::size_t{2}, known[2]);
    const Game::BattleSnapshot state = game.Snapshot();
    Assert::IsTrue(state.contacts[0].level < state.contacts[1].level);
  }

  TEST_METHOD(WhoeverOwnsEverythingFindsTheRaidersAtTheirPosts)
  {
    Game::Battle battle;
    Game::Belongings all{.stored = Game::FindSet::FromBits(0xFF), .fitted = {}};
    battle.Introduce(battle.Join().value_or(0), {}, all);
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Pilot pilot;
    for (std::uint32_t i = 0; i < 300 * SECOND && battle.Snapshot(0).outcome <= Game::Outcome::Fighting; ++i)
    {
      battle.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{pilot.Decide(battle.Snapshot(0), rocks)});
    }
    Assert::IsTrue(battle.Snapshot(0).outcome == Game::Outcome::Won);
    Assert::IsTrue(Game::BelongingsIn(battle.Snapshot(0).finds) == all);
  }

  TEST_METHOD(TheHoldTakesFourAndNotOneMore)
  {
    Workshop shop;
    for (const FindKind kind : {FindKind::Scanner, FindKind::Plate, FindKind::ShortCannon, FindKind::Radiator, FindKind::DeepShield})
    {
      shop.Take(kind);
    }
    Assert::IsTrue(shop.ship.holdCount == Game::HOLD_SIZE && shop.StateOf(FindKind::DeepShield) == FindState::Floating);
    shop.Press({.input = {}, .drop = true});
    Assert::IsTrue(shop.StateOf(FindKind::Radiator) == FindState::Floating); // The last one goes first.
    shop.Press({.input = {}, .drop = true});
    Assert::IsTrue(shop.StateOf(FindKind::ShortCannon) == FindState::Floating && shop.ship.holdCount == 2);
    shop.Press({.input = {}, .drop = true});
    shop.Press({.input = {}, .drop = true});
    shop.Press({.input = {}, .drop = true}); // Nothing left. Nothing happens.
    Assert::IsTrue(shop.ship.holdCount == 0 && shop.StateOf(FindKind::Scanner) == FindState::Floating);
  }

  TEST_METHOD(TheHoldMakesAShipSlowerAndTakesItsShield)
  {
    const auto speedOf = [](std::uint8_t _holdCount)
    {
      Game::CombatShip ship;
      ship.holdCount = _holdCount;
      const Game::BattleCommand command{.input = {.thrust = true}, .aimPosition = {100000.0F, 0.0F}};
      for (std::uint32_t i = 0; i < 4 * SECOND; ++i)
      {
        Game::StepShipFlight(ship, command, {});
      }
      Assert::AreEqual(Game::CombatShip::FIRST_SHIELD * Game::ShieldLeft(_holdCount), ship.shield, 0.01F);
      return ship.flight.velocity.x;
    };
    for (std::uint8_t count = 1; count <= Game::HOLD_SIZE; ++count)
    {
      Assert::IsTrue(speedOf(count) < speedOf(static_cast<std::uint8_t>(count - 1)) - 5.0F);
    }
  }

  TEST_METHOD(TheStationTakesEverythingInAndTheDockAloneDoesNot)
  {
    Workshop shop;
    shop.Take(FindKind::Scanner);
    shop.Take(FindKind::Afterburner);
    shop.ship.flight.position = Game::DOCK_PLACE;
    shop.HoldWork(5.0F);
    Assert::IsTrue(shop.StateOf(FindKind::Scanner) == FindState::Carried && shop.ship.holdCount == 2);
    shop.GoInside({});
    shop.GoInside({});
    Assert::IsTrue(shop.StateOf(FindKind::Scanner) == FindState::Stored && shop.StateOf(FindKind::Afterburner) == FindState::Stored);
    Assert::IsTrue(shop.ship.holdCount == 0 && shop.ship.fitted.IsEmpty() && shop.Run().HangarVisits() == 1);
  }

  TEST_METHOD(FindsAreChangedOnlyInTheStationAndEachPlaceHoldsOne)
  {
    Workshop shop({.stored = Game::FindSet::FromBits(0xFF), .fitted = {}});
    shop.ship.flight.position = Game::DOCK_PLACE;
    shop.Press({.input = {}, .changedFind = static_cast<std::uint8_t>(FindKind::Scanner)});
    Assert::IsTrue(shop.ship.fitted.IsEmpty());
    for (std::size_t i = 0; i < Game::FIND_COUNT; ++i)
    {
      shop.Change(static_cast<FindKind>(i));
      Assert::IsTrue(shop.ship.fitted.Has(static_cast<FindKind>(i)));
      Assert::IsTrue(Game::IsPossible(Game::BelongingsIn(shop.Run().Finds())));
    }
    Assert::IsTrue(shop.StateOf(FindKind::Scanner) == FindState::Stored &&
                   shop.ship.fitted.At(Game::FitPlace::Nose) == FindKind::ShortCannon);
    shop.Change(FindKind::ShortCannon); // Again: off.
    Assert::IsFalse(shop.ship.fitted.At(Game::FitPlace::Nose).has_value());
    shop.GoInside({.input = {}, .changedFind = 200}); // No such find.
    Assert::IsTrue(shop.ship.fitted.Has(FindKind::DeepShield));
  }

  TEST_METHOD(ANewRoundKeepsWhatWasTakenAndOffersTheRestAgain)
  {
    Workshop shop;
    shop.Take(FindKind::Scanner);
    shop.Take(FindKind::Plate);
    shop.ship.flight.position = {};
    shop.Press({.input = {}, .drop = true});
    shop.Run().BeginRound();
    Assert::IsTrue(shop.StateOf(FindKind::Scanner) == FindState::Stored && shop.StateOf(FindKind::Plate) == FindState::Unknown);
    Assert::IsTrue(shop.Run().HasMoreInWreck());
  }

  TEST_METHOD(ALostShipLosesNothingForGood)
  {
    SoloSalvage game;
    SalvagePilot pilot{FindKind::Radiator};
    Assert::IsTrue(game.PlayUntil(pilot, 60, IsLoaded));
    // Flies to the Raider and waits there for what it does.
    for (std::uint32_t i = 0; i < 300 * SECOND && game.Snapshot().outcome == Game::Outcome::Fighting; ++i)
    {
      const Game::Contact raider = game.Snapshot().contacts[0];
      const bool isNear = DistanceBetween(raider.position, game.Snapshot().ship.flight.position) < 90.0F;
      const bool isKnown = raider.state != Game::ContactState::Unknown;
      game.Step({.input = {.thrust = isKnown && !isNear, .brake = isNear}, .aimPosition = raider.position});
    }
    const Game::BattleSnapshot lost = game.Snapshot();
    Assert::IsTrue(lost.outcome == Game::Outcome::Lost);
    const Game::Find& radiator = lost.finds[static_cast<std::size_t>(FindKind::Radiator)];
    Assert::IsTrue(radiator.state == FindState::Floating);
    Assert::IsTrue(DistanceBetween(radiator.position, lost.ship.flight.position) < Game::WORK_REACH_UNITS);
    game.Step({.input = {}, .restart = true});
    const Game::BattleSnapshot again = game.Snapshot();
    Assert::IsTrue(again.outcome == Game::Outcome::Fighting && again.ship.holdCount == 0 && Game::IsAtDock(again.ship.flight));
    Assert::IsTrue(StateIn(again.finds, FindKind::Radiator) == FindState::Floating);
    Assert::IsTrue(game.PlayUntil(pilot, 420, [](const Game::BattleSnapshot& _s) { return _s.ship.fitted.Has(FindKind::Radiator); }));
  }

  TEST_METHOD(EachCommanderHasTheirOwnFinds)
  {
    Game::Battle battle;
    Assert::IsTrue(battle.Join().has_value() && battle.Join().has_value());
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    std::array<SalvagePilot, 2> pilots{SalvagePilot{FindKind::Scanner}, SalvagePilot{FindKind::Scanner}};
    std::array<bool, 2> hasTaken{};
    for (std::uint32_t i = 0; i < 60 * SECOND && !(hasTaken[0] && hasTaken[1]); ++i)
    {
      std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{};
      for (std::size_t j = 0; j < pilots.size(); ++j)
      {
        const Game::BattleSnapshot state = battle.Snapshot(j);
        hasTaken[j] = hasTaken[j] || state.finds[0].state == FindState::Carried;
        commands[j] = pilots[j].Decide(state, rocks);
      }
      battle.Step(commands);
    }
    Assert::IsTrue(hasTaken[0] && hasTaken[1]);
  }

  TEST_METHOD(NobodyCanHaveAFindTwiceOrTwoAtOnePlace)
  {
    Game::Belongings belongings{.stored = Game::FindSet::FromBits(0xFF), .fitted = {}};
    Assert::IsTrue(Game::IsPossible(belongings));
    belongings.fitted.Add(FindKind::Plate);
    Assert::IsFalse(Game::IsPossible(belongings));
    belongings.stored = {};
    Assert::IsTrue(Game::IsPossible(belongings));
    belongings.fitted.Add(FindKind::Scanner);
    Assert::IsFalse(Game::IsPossible(belongings));
  }

  TEST_METHOD(EachFindGivesAndCostsWhatItSays)
  {
    struct Trial
    {
      std::size_t shotCount = 0;
      float damage = 0.0F;
      float heat = 0.0F;
    };
    const auto fireWith = [](std::initializer_list<FindKind> _kinds)
    {
      const Game::AimTarget target{.position = {120.0F, 0.0F}};
      Game::CombatShip ship;
      ship.fitted = Wearing(_kinds).fitted;
      std::vector<Game::FiredShot> fired;
      for (std::uint32_t i = 0; i < 10 * SECOND; ++i)
      {
        static_cast<void>(Game::StepShipAbilities(ship, {.input = {}, .fire = true}, target, fired));
      }
      return Trial{.shotCount = fired.size(), .damage = fired.front().damage, .heat = ship.heat};
    };
    const Trial bare = fireWith({});
    Assert::IsTrue(fireWith({FindKind::Scanner}).shotCount < bare.shotCount);
    Assert::IsTrue(fireWith({FindKind::Radiator}).shotCount > bare.shotCount);
    Assert::AreEqual(1.4F * bare.damage, fireWith({FindKind::ShortCannon}).damage, 0.01F);

    Game::CombatShip ship;
    ship.fitted = Wearing({FindKind::ShortCannon}).fitted;
    Assert::IsTrue(Game::ReachUnits(ship, Game::Ability::Cannon) < Game::ReachUnits(ship, Game::Ability::Lance));

    ship.fitted = Wearing({FindKind::DeepShield, FindKind::Afterburner}).fitted;
    ship.shield = 10.0F;
    ship.heat = 0.0F;
    for (std::uint32_t i = 0; i < 10 * SECOND; ++i)
    {
      Game::StepShipFlight(ship, {.input = {.thrust = true}, .aimPosition = {100000.0F, 0.0F}}, {});
    }
    Assert::AreEqual(10.0F, ship.shield, 0.0F); // It never fills by itself.
    Assert::AreEqual(Game::CombatShip::FIRST_SHIELD + 40.0F, ship.FullShield(), 0.01F);
    Assert::IsTrue(ship.flight.velocity.x > 1.2F * Game::TuningOf(Game::CombatShip{}).maxSpeedUnitsPerSecond);
  }

  TEST_METHOD(APlateHelpsWhoeverFacesTheRaiderAndADeepShieldOnlyWhoeverVents)
  {
    constexpr std::uint32_t ROUND_COUNT = 24;
    const Game::Progress progress = ProgressAt(1, 0.0F);
    const auto percent = [&](std::initializer_list<FindKind> _kinds, KeyHabit _habit)
    { return PercentWon(progress, {0, 0, 0}, ROUND_COUNT, _habit, Wearing(_kinds)); };
    const int bare = percent({}, KeyHabit::OnlyAttacks);
    Assert::IsTrue(percent({FindKind::Plate}, KeyHabit::OnlyAttacks) > bare + 40);
    Assert::IsTrue(percent({FindKind::DeepShield}, KeyHabit::OnlyAttacks) <= bare);
    Assert::IsTrue(percent({FindKind::DeepShield}, KeyHabit::Chooses) > 80);
  }
};

} // namespace GameLogicTests
