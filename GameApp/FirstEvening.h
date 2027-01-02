#pragma once

#include "BattleMessages.h"
#include "GameCanvas.h"
#include "ScreenArea.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Game
{

  /// What the box says: one person, one line, and the one thing to do now.
  struct EveningText
  {
    std::string_view speaker;
    std::optional<Person> face{}; // Nobody, for an order from far away.
    std::string line;
    std::string_view action;
  };
  /// What the commander is doing in a fight.
  struct EveningFight
  {
    bool isAttacking = false;
    std::uint8_t targetIndex = NO_TARGET;
    std::string_view advice; // Why the cannon is silent. Empty when it is not.
    bool hasSeenMap = false;
    std::uint8_t wrecksLookedAt = 0; // One bit for each DriftingWreck.
    bool hasReadLetter = false;
    bool fetchesHeatStore = false; // Ines has said that it would help, and the commander was not at home since.
  };
  /// Where the action is, for the arrow.
  struct EveningGoal
  {
    DirectX::XMFLOAT2 place{};
    std::string_view name;
    bool isHome = false; // It needs no name when it is in the picture.
  };

  /// From the order until the courier flies on, the game leads by the hand (Design/22-Simple-Start.md, Design/23-Where-To.md,
  /// Design/26-The-Courier.md), and after that until the second ship is repaired (Design/27-A-Ship-From-Scrap.md).
  /// Then one box takes the place of everything else that talks or explains. The same box speaks in the escape pod, on every evening.
  [[nodiscard]] bool IsLedByTheHand(const BattleSnapshot& _state) noexcept;

  /// The three wrecks are in the picture, and the commander has to find out which one is the courier.
  [[nodiscard]] bool IsAtWrecks(const BattleSnapshot& _state) noexcept;
  /// Beside the courier, with the letter of Commander Halden in hand.
  [[nodiscard]] bool IsLetterShown(const BattleSnapshot& _state) noexcept;
  /// So near to the courier that the key F works on it.
  [[nodiscard]] bool IsBesideCourier(const BattleSnapshot& _state) noexcept;
  /// Where the courier can be, or nothing when nobody looks for it. In the sector of the region.
  [[nodiscard]] std::optional<DirectX::XMFLOAT2> CourierOnMap(const BattleSnapshot& _state) noexcept;
  /// What Ines says to the map.
  [[nodiscard]] std::optional<EveningText> EveningOnMap(const BattleSnapshot& _state);
  /// Far away in the direction of Earth, in the sector of the ship, while Ines talks about it.
  [[nodiscard]] std::optional<DirectX::XMFLOAT2> EarthToShow(const BattleSnapshot& _state, bool _hasSeenMap) noexcept;

  /// Outside. What is about to happen to the ship comes first, then the fight, then what the key F does here, and then where to go.
  [[nodiscard]] EveningText EveningOutside(const BattleSnapshot& _state, const EveningFight& _fight);
  /// Right after the first Raider is destroyed. Nothing is asked for a moment.
  [[nodiscard]] EveningText EveningVictory();

  /// How a scene in the station goes. The commander sees it, finds something in it, reads that, and only then somebody talks about it.
  enum class EveningPage : std::uint8_t
  {
    Silence, // Only the forty beds, for a moment.
    Look,    // One thing to click on.
    Read,
    Talk
  };
  [[nodiscard]] EveningPage FirstPageOf(const Story& _story) noexcept;
  /// The list on the wall beside the beds, the log on the desk, the list in the stores, or the courier itself.
  [[nodiscard]] Neuron::ScreenArea AreaToRead(const Story& _story) noexcept;
  /// In the station. Nobody talks while there is something to see or to read.
  [[nodiscard]] std::optional<EveningText> EveningInside(const Story& _story, EveningPage _page);
  /// What there is to read, as large as the screen allows. What to press stands below it, unless somebody talks about it.
  void AddPaper(GameCanvas& _canvas, const Story& _story, bool _isTalkedAbout);

  /// While the Ram is repaired: everywhere that something is to be had for it, because the order is free. Otherwise nothing.
  [[nodiscard]] std::vector<EveningGoal> RepairGoalsOf(const BattleSnapshot& _state);
  /// Near the ice, as long as somebody needs it.
  [[nodiscard]] bool IsAtIce(const BattleSnapshot& _state) noexcept;

  /// Nothing while the Raider is what matters, or in the pod.
  [[nodiscard]] std::optional<EveningGoal> EveningGoalOf(const BattleSnapshot& _state, bool _fetchesHeatStore = false) noexcept;

  /// The ways into the Warren, while the commander looks at it from outside and can choose. Otherwise nothing.
  struct WayToChoose
  {
    DirectX::XMFLOAT2 place{};
    std::string_view name;
    std::string_view what; // One thing to know about it.
  };
  [[nodiscard]] std::vector<WayToChoose> WaysToChoose(const BattleSnapshot& _state);

  /// Always at the same place, outside and inside. At the bottom, because the outpost is high and stands above the ship.
  inline constexpr Neuron::ScreenArea EVENING_BOX{{(SCREEN_WIDTH - 400) / 2, SCREEN_HEIGHT - 64}, {400, 58}};
  inline constexpr std::int32_t EVENING_TEXT_WIDTH = EVENING_BOX.size.x - 68; // Beside the face.
  void AddEveningBox(GameCanvas& _canvas, const EveningText& _text);

} // namespace Game
