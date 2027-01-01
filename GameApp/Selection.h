#pragma once

#include "BattleMessages.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace Game
{

  enum class SelectedKind : std::uint8_t
  {
    Nothing,
    Raider,
    Find,
    Wreck,
    Outpost
  };

  struct SelectionInput
  {
    bool wantsNext = false;                                     // The next Raider that anything is known about.
    bool wantsNearest = false;                                  // The nearest Raider, one in sight before any other.
    std::optional<DirectX::XMFLOAT2> clickPlace = std::nullopt; // In the sector of the ship. Beside everything it selects nothing.
    bool wantsCloserLook = false;
  };

  /// The one thing that the commander has selected. Selecting only says what the window on the screen is about and gives nothing away.
  class Selection
  {
  public:
    /// Call once per frame, with the picture that is on the screen.
    void Step(const BattleSnapshot& _state, const SelectionInput& _input) noexcept;
    void Clear() noexcept
    {
      *this = {};
    }

    [[nodiscard]] SelectedKind Kind() const noexcept
    {
      return m_kind;
    }
    /// Of the Raider or of the find.
    [[nodiscard]] std::size_t Index() const noexcept
    {
      return m_index;
    }
    /// The number of the contact for the server, or NO_TARGET.
    [[nodiscard]] std::uint8_t ContactIndex() const noexcept;
    /// The scanner goes on looking until something else is selected.
    [[nodiscard]] bool IsConsidering() const noexcept
    {
      return m_isConsidering;
    }
    [[nodiscard]] std::optional<DirectX::XMFLOAT2> Place(const BattleSnapshot& _state) const noexcept;

  private:
    void Select(SelectedKind _kind, std::size_t _index) noexcept;
    void SelectNearest(const BattleSnapshot& _state, const DirectX::XMFLOAT2& _place) noexcept;
    void SelectNearestRaider(const BattleSnapshot& _state) noexcept;
    void SelectNextRaider(const BattleSnapshot& _state) noexcept;

    SelectedKind m_kind = SelectedKind::Nothing;
    std::size_t m_index = 0;
    bool m_isConsidering = false;
  };

} // namespace Game
