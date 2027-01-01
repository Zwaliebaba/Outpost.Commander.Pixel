#pragma once

#include "Alphabet.h"
#include "Canvas.h"
#include "ScreenArea.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <cstdint>
#include <string_view>

/// What several screens draw in the same way (ADR-024). Nothing here remembers anything: a screen says every frame what there is, and asks the
/// same ScreenArea whether a click was in it. An alpha of zero leaves a part of a style out.
namespace Neuron
{

  struct PanelStyle
  {
    Tint fill;
    Tint frame{.alpha = 0}; // One pixel, inside the area.
  };

  /// Of what can be clicked.
  struct RowStyle
  {
    Tint fill{.alpha = 0};
    Tint litFill;          // While it is below the mouse, or chosen.
    Tint mark{.alpha = 0}; // At the left end of the chosen one.
  };

  /// One line of a list. Its texts stand in the middle of its height.
  struct Row
  {
    ScreenArea area;
    std::string_view text;
    Tint tint;
    std::string_view note{}; // Small, at the right end.
    Tint noteTint{};
    bool isBelowMouse = false;
    bool isChosen = false;
    std::int32_t textInset = 6;
    std::int32_t noteInset = 5;
  };

  /// A large text, in the middle. With a note it stands at the left, and the note in small letters below it.
  struct Button
  {
    ScreenArea area;
    std::string_view text;
    Tint tint;
    std::string_view note{};
    Tint noteTint{};
    bool isBelowMouse = false; // False as well when it cannot be used.
  };

  void AddPanel(Canvas& _canvas, const ScreenArea& _area, const PanelStyle& _style);
  void AddRow(Canvas& _canvas, const Alphabet& _alphabet, const Row& _row, const RowStyle& _style);
  void AddButton(Canvas& _canvas, const Button& _button, const RowStyle& _style);

  struct Paragraph
  {
    DirectX::XMINT2 topLeft{};
    std::int32_t widthPixels = 0;
    std::int32_t lineHeightPixels = 0;
  };

  /// Returns the height at which the next line would begin.
  std::int32_t AddWrappedText(Canvas& _canvas, const Alphabet& _alphabet, std::string_view _text, const Paragraph& _place, Tint _tint);

} // namespace Neuron
