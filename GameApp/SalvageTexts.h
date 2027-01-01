#pragma once

#include "BattleMessages.h"

#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace Game
{

  /// What a find is called, what it gives and what it costs. The first three are read while floating in front of it, all of it in the hangar.
  struct FindText
  {
    std::string_view name;
    std::string_view gain;
    std::string_view cost;
    std::string_view goodFor;
    std::string_view badFor;
    std::string_view advice; // Of Ines, who has to screw it on.
  };
  [[nodiscard]] const FindText& TextOf(FindKind _kind) noexcept;

  struct FitPlaceText
  {
    std::string_view name;
    std::string_view goesOn; // A find that goes there.
  };
  [[nodiscard]] const FitPlaceText& TextOf(FitPlace _place) noexcept;

  /// What floats in the wreck at the start. What lies in the stores of the outpost is not among it.
  [[nodiscard]] std::span<const Find> FindsOfWreck(const BattleSnapshot& _state) noexcept;

  /// The one line that says what to do next.
  [[nodiscard]] std::string QuestText(const BattleSnapshot& _state);

  /// What the key F would do here. Empty when it does nothing.
  [[nodiscard]] std::string_view WorkPrompt(const BattleSnapshot& _state) noexcept;

  /// The find to explain: the nearest one that floats close by. Nothing when there is none.
  [[nodiscard]] std::optional<FindKind> FindToExplain(const BattleSnapshot& _state) noexcept;

  /// What the crew says about the wreck and the way home. Empty when there is nothing to say.
  [[nodiscard]] std::string_view SalvageCallout(const BattleSnapshot& _state) noexcept;

} // namespace Game
