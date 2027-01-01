#pragma once

#include "BattleMessages.h"
#include "Parts.h"

#include <string>
#include <string_view>

namespace Game
{

  /// As it is written in the file of the commander.
  [[nodiscard]] std::string_view NameOf(PartKind _kind) noexcept;
  /// *3 coils, 1 servo.* Empty for nothing.
  [[nodiscard]] std::string TextOf(const Parts& _parts);

  /// What the key F would do here. Empty when nothing floats in reach.
  [[nodiscard]] std::string_view PartsPrompt(const BattleSnapshot& _state) noexcept;

} // namespace Game
