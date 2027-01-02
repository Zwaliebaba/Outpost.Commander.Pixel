#pragma once

#include "BattleMessages.h"
#include "GameCanvas.h"
#include "GameTexts.h"
#include "GameTextures.h"
#include "ScreenArea.h"
#include "SecondShip.h"

#include <DirectXMath.h>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Game
{

  /// How a ship of our own looks in space and in the hangar.
  [[nodiscard]] TextureId TextureOf(OwnShip _ship) noexcept;

  /// What the Ram still needs, without what is at home and on board already.
  [[nodiscard]] Parts PartsToFind(const BattleSnapshot& _state) noexcept;
  /// Whether anything of this is among what is wanted.
  [[nodiscard]] bool IsAnyOf(const Parts& _parts, const Parts& _wanted) noexcept;
  /// Something that it still needs is on board, or its ice.
  [[nodiscard]] bool IsRepairAboard(const BattleSnapshot& _state) noexcept;

  /// What to do next when only one thing is left, and otherwise what is given.
  [[nodiscard]] TextId NextFor(const SecondShip& _ram, TextId _otherwise) noexcept;

  /// One thing that the Ram needs, in the order of RamSection.
  struct RepairRow
  {
    std::string_view section;
    std::string_view thing;
    std::string count; // At home and on board, of all that it takes.
    std::string_view note;
    bool isDone = false;   // It is in the ship.
    bool isEnough = false; // It only has to come home.
  };
  [[nodiscard]] std::array<RepairRow, RAM_SECTION_COUNT> RepairRows(const BattleSnapshot& _state);

  /// The hangar with the second ship, as large as the screen (Design/27-A-Ship-From-Scrap.md): what it needs, and later which ship flies.
  /// It only shows and asks: the server decides what is done.
  class WorkshopView
  {
  public:
    /// Whether it takes the place of the plain hangar.
    [[nodiscard]] static bool IsShown(const Story& _story) noexcept;
    /// The ships to click on: two boxes for the Ram the first time, and later the Wren beside them. Nothing for one that is not there.
    [[nodiscard]] static Neuron::ScreenArea AreaOf(OwnShip _ship, const SecondShip& _known) noexcept;

    /// Call once per frame, also while the ship is outside.
    [[nodiscard]] StoryCommand Step(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel, bool _isClicked) noexcept;
    void Draw(GameCanvas& _canvas, const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel) const;

  private:
    void DrawList(GameCanvas& _canvas, const BattleSnapshot& _state) const;
    void DrawShips(GameCanvas& _canvas, const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel) const;

    std::array<bool, RAM_SECTION_COUNT> m_doneBefore{}; // When the ship was outside. What is new is what Ines talks about.
    bool m_hasJustChosen = false;
  };

} // namespace Game
