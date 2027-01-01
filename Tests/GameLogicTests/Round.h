#pragma once

#include "Newcomer.h"
#include "Parallel.h"

namespace GameLogicTests
{

  /// What somebody who plays for the first time does with the keys of the action bar.
  enum class KeyHabit : std::uint8_t
  {
    Chooses,
    OnlyAttacks,
    PressesAll, // One after the other, five times a second.
    Charges     // As whoever chooses, but at the first one it sees, also when others hear the call. Everybody else pulls one away first.
  };

  /// A commander of a level who has practiced so much of what there is to learn.
  inline Game::Progress ProgressAt(int _level, float _learnedFraction)
  {
    Game::Progress progress;
    progress.level = static_cast<std::uint8_t>(_level);
    for (Game::SkillProgress& skill : progress.skills)
    {
      skill.points = static_cast<std::uint8_t>(static_cast<float>(Game::SkillLimitAt(_level)) * _learnedFraction);
    }
    return progress;
  }

  /// What a ship wears.
  inline Game::Belongings Wearing(std::initializer_list<Game::FindKind> _kinds)
  {
    Game::Belongings belongings;
    for (const Game::FindKind kind : _kinds)
    {
      belongings.fitted.Add(kind);
    }
    return belongings;
  }

  struct RoundResult
  {
    bool isWon = false;
    float reachableFraction = 0.0F; // Of the time after the first hit in which some Raider is seen: the cannon could fire at the target.
    Game::Progress progress;        // Afterwards.
    bool hadTwoAwake = false;       // At one moment.
  };

  /// A Newcomer against three Raiders that are so many levels above. Each seed reacts at another speed, because at one speed the share of the
  /// fights that are won jumps with every small change.
  inline RoundResult PlayRound(const Game::Progress& _progress, const Game::Battle::LevelsAbove& _levelsAbove, std::uint32_t _seed,
                               KeyHabit _habit = KeyHabit::Chooses, const Game::Belongings& _belongings = {})
  {
    constexpr std::uint32_t LIMIT_TICKS = 240 * Game::TICKS_PER_SECOND;
    constexpr float FASTEST_SECONDS = 0.4F;
    constexpr float SLOWER_SECONDS = 0.5F;
    constexpr std::uint32_t STEP = 37; // Goes through all the parts before it repeats one.
    constexpr std::uint32_t PART_COUNT = 101;
    static const std::vector<Game::Rock> ROCKS = Game::BuildRockField();
    const float reactionSeconds =
      FASTEST_SECONDS + SLOWER_SECONDS * static_cast<float>(_seed * STEP % PART_COUNT) / static_cast<float>(PART_COUNT - 1);
    Game::Battle battle(Game::Scenario::FightOnly, std::nullopt, _levelsAbove);
    battle.Introduce(battle.Join().value_or(0), _progress, _belongings);
    Newcomer newcomer(_seed + 11, reactionSeconds, _habit == KeyHabit::Chooses || _habit == KeyHabit::Charges, _habit != KeyHabit::Charges);
    Game::BattleSnapshot state = battle.Snapshot(0);
    const auto isAfterYou = [](const Game::Contact& _contact)
    { return _contact.state != Game::ContactState::Destroyed && _contact.noticeFraction >= 1.0F; };
    bool hadTwoAwake = false;
    bool hasHit = false;
    std::uint32_t fightTicks = 0;
    std::uint32_t reachTicks = 0;
    for (std::uint32_t tick = 0; tick < LIMIT_TICKS && state.outcome <= Game::Outcome::Fighting; ++tick)
    {
      std::array<Game::BattleCommand, Game::MAX_COMMANDERS> commands{newcomer.Decide(state, ROCKS)};
      if (_habit == KeyHabit::PressesAll)
      {
        constexpr std::uint32_t PRESS_TICKS = 24;
        constexpr std::array<Game::Ability, 4> KEYS{Game::Ability::Lance, Game::Ability::Burner, Game::Ability::Vent, Game::Ability::Jam};
        commands[0].pressedAbility = tick % PRESS_TICKS == 0 ? KEYS[tick / PRESS_TICKS % KEYS.size()] : Game::Ability::None;
      }
      battle.Step(commands);
      state = battle.Snapshot(0);
      hadTwoAwake = hadTwoAwake || std::ranges::count_if(state.contacts, isAfterYou) > 1;
      if (commands[0].targetIndex < Game::RAIDER_COUNT && state.contacts[commands[0].targetIndex].state == Game::ContactState::Seen)
      {
        const Game::Contact& target = state.contacts[commands[0].targetIndex];
        const Game::AimTarget aim{target.position, target.velocity};
        hasHit = hasHit || target.hullFraction < 1.0F;
        fightTicks += hasHit ? 1 : 0;
        reachTicks += hasHit && Game::FindTargetProblem(state.ship, Game::Ability::Cannon, aim) == Game::TargetProblem::None ? 1 : 0;
      }
    }
    return {.isWon = state.outcome == Game::Outcome::Won,
            .reachableFraction = static_cast<float>(reachTicks) / static_cast<float>(std::max<std::uint32_t>(fightTicks, 1)),
            .progress = state.ship.progress,
            .hadTwoAwake = hadTwoAwake};
  }

  /// How many of a hundred rounds are won.
  inline int PercentWon(const Game::Progress& _progress, const Game::Battle::LevelsAbove& _levelsAbove, std::uint32_t _roundCount,
                        KeyHabit _habit = KeyHabit::Chooses, const Game::Belongings& _belongings = {})
  {
    const std::vector<RoundResult> rounds =
      PlayAll(_roundCount, [&](std::uint32_t _seed) { return PlayRound(_progress, _levelsAbove, _seed, _habit, _belongings); });
    const auto wonCount = static_cast<std::uint32_t>(std::ranges::count_if(rounds, &RoundResult::isWon));
    return static_cast<int>(wonCount * 100 / _roundCount);
  }

} // namespace GameLogicTests
