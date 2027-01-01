#pragma once

#include "BattleMessages.h"
#include "GameCanvas.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace Game
{

  /// What was pressed in one frame while the hangar is open.
  struct HangarInput
  {
    bool goesUp = false;
    bool goesDown = false;
    bool confirms = false;
    bool leaves = false;                         // Back into the station.
    std::optional<DirectX::XMINT2> clickPixel{}; // Of the scene.
    float frameSeconds = 0.0F;
  };

  /// The room at home where the finds are kept, and put on the ship (Design/06-Finds-and-Fitting.md). It only shows and asks: the server
  /// decides what is where.
  class HangarView
  {
  public:
    /// Opens by itself when finds were brought home after the first evening, and closes when the ship leaves the station. Returns the number of the find to change, or
    /// NO_FIND.
    [[nodiscard]] std::uint8_t Step(const BattleSnapshot& _state, const HangarInput& _input);
    /// From the station.
    void Open() noexcept;
    [[nodiscard]] bool IsOpen() const noexcept
    {
      return m_isOpen;
    }
    /// The find that is explained. Nothing while the commander owns none.
    [[nodiscard]] std::optional<FindKind> Selected() const noexcept
    {
      return m_selected;
    }
    /// The button that puts the chosen find on the ship, or takes it off.
    [[nodiscard]] static Neuron::ScreenArea AreaOfFitting() noexcept;
    void Draw(GameCanvas& _canvas, const BattleSnapshot& _state) const;

  private:
    void DrawList(GameCanvas& _canvas, const BattleSnapshot& _state) const;
    void DrawShip(GameCanvas& _canvas, const BattleSnapshot& _state) const;
    /// What the ship can do now, and what it could do after the change.
    void DrawNumbers(GameCanvas& _canvas, const BattleSnapshot& _state) const;
    void DrawDetails(GameCanvas& _canvas, const BattleSnapshot& _state) const;

    bool m_isOpen = false;
    std::uint8_t m_visits = 0; // Of the snapshot before.
    std::optional<FindKind> m_selected;
    float m_openSeconds = 0.0F;
  };

} // namespace Game
