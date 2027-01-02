#pragma once

#include "BattleMessages.h"

#include <span>

namespace Game
{

  /// Plays a snapshot on by one tick for each command that the server had not heard yet. What comes out is the moment in which the server
  /// will hear the last of them, so the ship answers at once and everything else stands where it will be then.
  ///
  /// The own ship and its guns follow the same rules as on the server. The others go on as they went, because nobody here knows what they
  /// will decide. The rocks are those of the region.
  void PlayOn(BattleSnapshot& _state, std::span<const BattleCommand> _commands, std::span<const Rock> _rocks,
              std::span<const Rock> _solids);

} // namespace Game
