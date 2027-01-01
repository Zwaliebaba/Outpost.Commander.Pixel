#pragma once

#include "BattleMessages.h"
#include "Parts.h"

#include <string>
#include <string_view>

namespace Game
{

  /// How many of one kind. A language may say more than one of them in another way.
  struct PartText
  {
    std::string_view one;
    std::string_view many;
  };

  /// *3 coils, 1 servo.* Empty for nothing.
  [[nodiscard]] std::string TextOf(const Parts& _parts);

  /// What the key F would do here. Empty when nothing floats in reach.
  [[nodiscard]] std::string_view PartsPrompt(const BattleSnapshot& _state) noexcept;

} // namespace Game
