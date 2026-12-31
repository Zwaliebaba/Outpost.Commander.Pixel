#pragma once

#include "Abilities.h"
#include "BattleMessages.h"

#include <cstdint>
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

/// Why the guns cannot reach the target now, and what to do about it. Empty when they can, or when there is nothing to select.
[[nodiscard]] std::string_view TargetProblemText(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

/// Whether an ability would do something at the target now, when it is ready.
[[nodiscard]] bool CanUse(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

/// Whether this is the moment for an ability. The bar lights up only for what a commander could miss; the rest is theirs to weigh.
[[nodiscard]] bool IsMomentFor(Ability _ability, const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

/// What somebody on the bridge shouts when a volley is being prepared, or nothing. It is about a key to press now.
[[nodiscard]] std::string_view VolleyCallout(const BattleSnapshot& _state, std::uint8_t _targetIndex) noexcept;

} // namespace Game
