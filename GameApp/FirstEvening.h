#pragma once

#include "BattleMessages.h"
#include "GameCanvas.h"
#include "ScreenArea.h"

#include <DirectXMath.h>

#include <optional>
#include <string_view>

namespace Game
{

  /// What the box says: one person, one line, and the one thing to do now.
  struct EveningText
  {
    std::string_view speaker;
    std::optional<Person> face{}; // Nobody, for an order from far away.
    std::string_view line;
    std::string_view action;
  };
  /// Where the action is, for the arrow.
  struct EveningGoal
  {
    DirectX::XMFLOAT2 place{};
    std::string_view name;
    bool isHome = false; // It needs no name when it is in the picture.
  };

  /// From the order until the first thing from the wreck is on board, the game leads by the hand (Design/22-Simple-Start.md). Then a box at
  /// the top takes the place of everything else that talks or explains. The same box speaks in the escape pod, on every evening.
  [[nodiscard]] bool IsLedByTheHand(const BattleSnapshot& _state) noexcept;

  /// Outside. The advice says why the cannon is silent, and is empty when it is not.
  [[nodiscard]] EveningText EveningOutside(const BattleSnapshot& _state, bool _isAttacking, std::string_view _advice) noexcept;
  /// In the station. The log has two pages.
  inline constexpr std::size_t LOG_PAGE_COUNT = 2;
  [[nodiscard]] EveningText EveningInside(const Story& _story, std::size_t _page) noexcept;
  /// Nothing while the Raider is what matters, or in the pod.
  [[nodiscard]] std::optional<EveningGoal> EveningGoalOf(const BattleSnapshot& _state) noexcept;

  /// Always at the same place, outside and inside.
  inline constexpr Neuron::ScreenArea EVENING_BOX{{(SCREEN_WIDTH - 400) / 2, 6}, {400, 58}};
  inline constexpr std::int32_t EVENING_TEXT_WIDTH = EVENING_BOX.size.x - 68; // Beside the face.
  void AddEveningBox(GameCanvas& _canvas, const EveningText& _text);

} // namespace Game
