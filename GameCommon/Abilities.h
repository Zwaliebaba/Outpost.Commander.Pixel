#pragma once

#include "CombatShip.h"
#include "RockField.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Game
{

  // The cannon fires by itself at the target for as long as the attack is on, and builds up aim. The other abilities are for the commander to
  // use. All but Jam share one cooldown, and the cannon waits for it too, so each press is instead of something else. What they do depends on
  // what came before and on what the Raider does, because four guns that only had to be ready gave nothing to choose.

  inline constexpr std::uint8_t MAX_AIM_POINTS = 3;
  inline constexpr float SHARED_COOLDOWN_SECONDS = 1.0F;
  inline constexpr float VENT_COOLDOWN_SECONDS = 9.0F;
  inline constexpr float JAM_COOLDOWN_SECONDS = 10.0F; // Also when there was nothing to stop.
  inline constexpr float GUN_REACH_UNITS = 250.0F;     // A little further than any Raider attacks from.
  inline constexpr float GUN_HALF_ARC_RADIANS = 0.9F;  // To either side of the nose. Jam works in every direction.
  inline constexpr float BURN_SECONDS = 8.0F;          // How long the burner burns. A second one starts over and adds nothing.
  inline constexpr float BURN_DAMAGE_PER_SECOND = 6.0F;

  /// Why the guns cannot reach the target now.
  enum class TargetProblem : std::uint8_t
  {
    None,
    NoTarget, // None is selected, or it is out of sight.
    TooFar,
    BesideNose // The commander has to turn the ship.
  };

  /// How far an ability reaches. A short cannon only shortens the cannon.
  [[nodiscard]] float ReachUnits(const CombatShip& _ship, Ability _ability) noexcept;

  /// The target is empty when nothing is selected, or when the commander does not see it.
  [[nodiscard]] TargetProblem FindTargetProblem(const CombatShip& _ship, Ability _ability,
                                                const std::optional<AimTarget>& _target) noexcept;

  /// How many seconds until an ability is ready, whatever the target does.
  [[nodiscard]] float WaitSeconds(const CombatShip& _ship, Ability _ability) noexcept;

  /// Of one shot, before the Raider and its level come into it.
  [[nodiscard]] float CannonDamage(const CombatShip& _ship) noexcept;
  /// From one shot to the next.
  [[nodiscard]] float CannonSeconds(const CombatShip& _ship) noexcept;
  /// Between abilities that share the crew, including when the ship is overheated.
  [[nodiscard]] float SharedCooldownSeconds(const CombatShip& _ship) noexcept;

  /// What Vent would give to the shield now.
  [[nodiscard]] float VentedShield(const CombatShip& _ship) noexcept;

  /// An attack was stopped. The Raider lies open and the gunner has it in sight, so the lance is at its best now.
  void RewardJam(CombatShip& _ship) noexcept;

  /// Plays one tick of the cannon, the action bar and the heat. What was fired is added to the list. Returns true when the ship jams its target.
  [[nodiscard]] bool StepShipAbilities(CombatShip& _ship, const BattleCommand& _command, const std::optional<AimTarget>& _target,
                                       std::vector<FiredShot>& _fired);

} // namespace Game
