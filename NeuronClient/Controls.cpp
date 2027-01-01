#include "pch.h"

#include "Controls.h"

namespace Neuron
{

  namespace
  {

    void Fill(Canvas& _canvas, const ScreenArea& _area, Tint _tint)
    {
      if (_tint.alpha != 0)
      {
        _canvas.AddBar(_area.topLeft, _area.size.x, _area.size.y, _tint);
      }
    }

    /// Where a line of capitals begins that stands in the middle.
    std::int32_t MiddleTop(const ScreenArea& _area, std::int32_t _heightPixels) noexcept
    {
      return _area.topLeft.y + (_area.size.y - _heightPixels) / 2;
    }

  } // namespace

  void AddPanel(Canvas& _canvas, const ScreenArea& _area, const PanelStyle& _style)
  {
    ScreenArea inside = _area;
    if (_style.frame.alpha != 0)
    {
      Fill(_canvas, _area, _style.frame);
      inside = {{_area.topLeft.x + 1, _area.topLeft.y + 1}, {_area.size.x - 2, _area.size.y - 2}};
    }
    Fill(_canvas, inside, _style.fill);
  }

  void AddRow(Canvas& _canvas, const Alphabet& _alphabet, const Row& _row, const RowStyle& _style)
  {
    constexpr std::int32_t MARK_WIDTH = 2;
    const ScreenArea& area = _row.area;
    Fill(_canvas, area, _row.isChosen || _row.isBelowMouse ? _style.litFill : _style.fill);
    if (_row.isChosen)
    {
      Fill(_canvas, {area.topLeft, {MARK_WIDTH, area.size.y}}, _style.mark);
    }
    _canvas.AddText(_alphabet, _row.text, {area.topLeft.x + _row.textInset, MiddleTop(area, _alphabet.capitalPixels)}, _row.tint);
    _canvas.AddTextRight(_canvas.Small(), _row.note, {area.Right() - _row.noteInset, MiddleTop(area, _canvas.Small().capitalPixels)},
                         _row.noteTint);
  }

  void AddButton(Canvas& _canvas, const Button& _button, const RowStyle& _style)
  {
    constexpr std::int32_t INSET = 6;
    constexpr std::int32_t LINE_GAP = 5;
    const ScreenArea& area = _button.area;
    const Alphabet& textLetters = _canvas.Large();
    const Alphabet& noteLetters = _canvas.Small();
    Fill(_canvas, area, _button.isBelowMouse ? _style.litFill : _style.fill);
    if (_button.note.empty())
    {
      const std::int32_t left = area.topLeft.x + (area.size.x - TextWidth(textLetters, _button.text)) / 2;
      _canvas.AddText(textLetters, _button.text, {left, MiddleTop(area, textLetters.capitalPixels)}, _button.tint);
      return;
    }
    const std::int32_t left = area.topLeft.x + INSET;
    const std::int32_t top = MiddleTop(area, textLetters.capitalPixels + LINE_GAP + noteLetters.capitalPixels);
    _canvas.AddText(textLetters, _button.text, {left, top}, _button.tint);
    _canvas.AddText(noteLetters, _button.note, {left, top + textLetters.capitalPixels + LINE_GAP}, _button.noteTint);
  }

  std::int32_t AddWrappedText(Canvas& _canvas, const Alphabet& _alphabet, std::string_view _text, const Paragraph& _place, Tint _tint)
  {
    std::int32_t top = _place.topLeft.y;
    for (const std::string_view line : WrapText(_alphabet, _text, _place.widthPixels))
    {
      _canvas.AddText(_alphabet, line, {_place.topLeft.x, top}, _tint);
      top += _place.lineHeightPixels;
    }
    return top;
  }

} // namespace Neuron
