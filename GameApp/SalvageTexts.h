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

  /// What must happen before F can do its work, or the action itself. Shared by the first evening and free flight.
  [[nodiscard]] std::string_view WorkAdvice(const BattleSnapshot& _state, std::string_view _action) noexcept;

  /// What the cable or the loaded ship would do here. Empty when neither is in reach.
  [[nodiscard]] std::string_view WorkPrompt(const BattleSnapshot& _state) noexcept;

  /// At the dock with something to repair: how long the station still waits, or that it repairs. Empty anywhere else.
  [[nodiscard]] std::string RepairText(const BattleSnapshot& _state);

  /// The single interaction that matters now, including approach and blocked states.
  [[nodiscard]] std::string_view InteractionPrompt(const BattleSnapshot& _state) noexcept;

  /// The find the cable reaches, or the next loose one nearby. Nothing when none can be approached.
  [[nodiscard]] std::optional<FindKind> FindToExplain(const BattleSnapshot& _state) noexcept;

  /// The name and its place on the ship, and what one more find would do to the current ship's maximum shield.
  [[nodiscard]] std::string FindPanelTitle(FindKind _kind);
  [[nodiscard]] std::string PickupShieldPrice(const CombatShip& _ship);

  /// What the crew says about the wreck and the way home. Empty when there is nothing to say.
  [[nodiscard]] std::string_view SalvageCallout(const BattleSnapshot& _state) noexcept;

} // namespace Game
