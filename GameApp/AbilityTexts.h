#pragma once

#include "Abilities.h"
#include "BattleMessages.h"
#include "RockField.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace Game
{

  /// How an ability stands on the action bar.
  struct AbilityText
  {
    std::string_view key;
    std::string_view name;
  };

  [[nodiscard]] const AbilityText& TextOf(Ability _ability) noexcept;

  /// Why the cannon does not fire at this moment.
  enum class Silence : std::uint8_t
  {
    None, // Nothing stands in its way, so it has to fire in the next tick.
    Reloading,
    Overheated, // It reloads half as fast.
    NothingSelected,
    SwitchedOff,
    BehindRock,
    OutOfSight,
    TooFar,
    BesideNose
  };
  inline constexpr std::size_t SILENCE_COUNT = 9;

  [[nodiscard]] Silence WhySilent(const BattleSnapshot& _state, std::uint8_t _targetIndex, bool _isAttacking,
                                  std::span<const Rock> _rocks) noexcept;

  /// What the commander can do about it. Empty when there is nothing to do but wait.
  [[nodiscard]] std::string_view AdviceFor(Silence _silence, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

  /// Which timer is keeping an ability waiting. Jam and Vent have their own timers as well as the shared one where applicable.
  enum class AbilityDelay : std::uint8_t
  {
    None,
    Reloading,
    Shared,
    Personal
  };

  /// Reach and readiness are separate: an ability can be waiting for its crew while its target is also out of reach.
  struct AbilityReadiness
  {
    Silence targetBlock = Silence::None; // Only the reasons that concern the target.
    AbilityDelay delay = AbilityDelay::None;
    float waitSeconds = 0.0F;
    float waitFraction = 0.0F;
    bool isHeatSlowed = false;
    bool isQueued = false;
    bool isMoment = false; // A tactical opportunity worth singling out, even when it is a moment early.
  };

  [[nodiscard]] AbilityReadiness ReadinessOf(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex,
                                             std::span<const Rock> _rocks) noexcept;
  [[nodiscard]] std::string_view AbilityName(Ability _ability, bool _isAttacking) noexcept;
  /// Remaining time, rounded up so that a waiting ability never displays zero.
  [[nodiscard]] std::string AbilitySecondsText(float _seconds);
  /// A concise explanation of what the hovered button does or what it is waiting for.
  [[nodiscard]] std::string DescribeAbility(Ability _ability, const BattleSnapshot& _state, const AbilityReadiness& _readiness,
                                            bool _isAttacking);

  /// The turn from the nose to a Raider, negative to the left.
  [[nodiscard]] float TurnToContact(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

  /// Whether an ability would do something at the target now, when it is ready.
  [[nodiscard]] bool CanUse(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

  /// Whether this is the moment for an ability. The bar lights up only for what a commander could miss; the rest is theirs to weigh.
  [[nodiscard]] bool IsMomentFor(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

  /// Whether the commander has met this ability. One more comes with each Raider that is destroyed, so that there is one new key at a time.
  /// A key that is not shown yet works all the same.
  [[nodiscard]] bool IsKnown(Ability _ability, const BattleSnapshot& _state) noexcept;

  /// What somebody on the bridge shouts when a volley is being prepared, or nothing. It is about a key to press now.
  [[nodiscard]] std::string_view VolleyCallout(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

} // namespace Game
