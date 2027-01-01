#include "pch.h"

#include "EveningPlayer.h"
#include "Round.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

constexpr Game::Sector FAR_SECTOR{4'611'686'018'427'387'904, -9'000'000'000'000'000'000};

/// Plays the same game at home and in a far sector, and tells after how many ticks the two are no longer the same to the last bit.
template <typename Player> std::uint32_t TicksAlike(Game::Scenario _scenario, std::uint32_t _tickCount, Player _player)
{
  const std::vector<Game::Rock> rocks = Game::BuildRockField();
  Game::Battle home(_scenario);
  Game::Battle away(_scenario, std::nullopt, Game::Battle::ROUND_LEVELS, FAR_SECTOR);
  static_cast<void>(home.Join());
  static_cast<void>(away.Join());
  Player awayPlayer = _player;
  const auto isSame = [](const DirectX::XMFLOAT2& _a, const DirectX::XMFLOAT2& _b) { return _a.x == _b.x && _a.y == _b.y; };
  for (std::uint32_t tick = 0; tick < _tickCount; ++tick)
  {
    home.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{_player.Decide(home.Snapshot(0), rocks)});
    away.Step(std::array<Game::BattleCommand, Game::MAX_COMMANDERS>{awayPlayer.Decide(away.Snapshot(0), rocks)});
    const Game::BattleSnapshot here = home.Snapshot(0);
    const Game::BattleSnapshot there = away.Snapshot(0);
    bool isAlike = isSame(here.ship.flight.position, there.ship.flight.position) && here.ship.hull == there.ship.hull &&
                   here.ship.heat == there.ship.heat && here.outcome == there.outcome && here.story == there.story &&
                   here.shots.size() == there.shots.size() && there.ship.sector == FAR_SECTOR;
    for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
    {
      isAlike = isAlike && isSame(here.contacts[i].position, there.contacts[i].position) &&
                here.contacts[i].hullFraction == there.contacts[i].hullFraction && here.contacts[i].state == there.contacts[i].state;
    }
    if (!isAlike)
    {
      return tick;
    }
  }
  return _tickCount;
}

} // namespace

TEST_CLASS(RegionTests)
{
public:
  TEST_METHOD(AFightIsTheSameInEverySector)
  {
    constexpr std::uint32_t FIGHT_TICKS = 60 * Game::TICKS_PER_SECOND;
    Assert::AreEqual(FIGHT_TICKS, TicksAlike(Game::Scenario::FightOnly, FIGHT_TICKS, Newcomer(3, 0.5F, true)));
  }

  TEST_METHOD(AnEveningIsTheSameInEverySector)
  {
    constexpr std::uint32_t EVENING_TICKS = 120 * Game::TICKS_PER_SECOND;
    Assert::AreEqual(EVENING_TICKS, TicksAlike(Game::Scenario::Salvage, EVENING_TICKS, EveningPlayer(3, Game::Person::Suri, true)));
  }

  TEST_METHOD(OutsideItsRegionAShipIsAloneAndFindsTheWayBack)
  {
    Game::Battle battle(Game::Scenario::Salvage, std::nullopt, Game::Battle::ROUND_LEVELS, FAR_SECTOR);
    static_cast<void>(battle.Join());
    static_cast<void>(battle.Join());
    Game::Story story;
    story.power = Game::Power::Full;
    battle.Introduce(0, {}, {}, story);
    battle.Introduce(1, {}, {}, story);
    std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{};
    // West, where no rock is in the way, to the middle of the next sector. There the station would be, if sectors did not count.
    const auto flyTo = [&](float _headingRadians, const Game::Sector& _sector, float _x)
    {
      constexpr std::uint32_t LIMIT_TICKS = 500 * Game::TICKS_PER_SECOND;
      for (std::uint32_t tick = 0; tick < LIMIT_TICKS; ++tick)
      {
        const Game::CombatShip ship = battle.Snapshot(0).ship;
        if (ship.sector == _sector && std::abs(ship.flight.position.x - _x) < 20.0F)
        {
          return true;
        }
        commands[0].aimPosition = {ship.flight.position.x + 100.0F * std::cos(_headingRadians), 0.0F};
        commands[0].input.thrust = true;
        battle.Step(commands);
      }
      return false;
    };
    const auto holdStill = [&]
    {
      commands[0] = {.input = {}, .aimPosition = battle.Snapshot(0).ship.flight.position, .work = true};
      for (std::uint32_t i = 0; i < 4 * Game::TICKS_PER_SECOND; ++i)
      {
        battle.Step(commands);
      }
      commands[0] = {};
      return battle.Snapshot(0);
    };
    const Game::Sector west{FAR_SECTOR.x - 1, FAR_SECTOR.y};
    Assert::IsTrue(flyTo(DirectX::XM_PI, west, 0.0F));
    const Game::BattleSnapshot out = holdStill();
    Assert::IsFalse(Game::IsInRegion(out));
    Assert::IsTrue(!out.isDocked && out.workFraction == 0.0F && !out.isSeen);
    Assert::IsTrue(out.marks.empty() && out.shots.empty() && out.bursts.empty());
    Assert::IsTrue(std::ranges::none_of(out.contacts, [](const Game::Contact& _c) { return _c.state == Game::ContactState::Seen; }));
    Assert::AreEqual(Game::SECTOR_UNITS, Game::PlaceFromShip(out, Game::DOCK_PLACE).x, 0.01F);
    // Friends still know where they are, and how far that is.
    const Game::BattleSnapshot friendly = battle.Snapshot(1);
    Assert::IsTrue(friendly.friends.size() == 1);
    Assert::AreEqual(out.ship.flight.position.x - Game::SECTOR_UNITS, friendly.friends[0].position.x, 0.01F);

    Assert::IsTrue(flyTo(0.0F, FAR_SECTOR, -20.0F));
    Assert::IsTrue(holdStill().isDocked);
  }
};

} // namespace GameLogicTests
