#include "pch.h"

#include "HangarView.h"

#include "Abilities.h"
#include "SalvageTexts.h"

#include <format>
#include <string>
#include <string_view>

namespace Game
{

  using DirectX::XMINT2;
  using Neuron::Tint;

  namespace
  {

    constexpr Tint BEHIND{12, 14, 30, 255};
    constexpr Tint GRID{17, 20, 42, 255};
    constexpr Tint HEAD_COLOR{20, 24, 50, 255};
    constexpr Tint FRAME_COLOR{50, 62, 100, 255};
    constexpr Tint DETAILS_FRAME_COLOR{120, 104, 50, 255};
    constexpr Tint BOX_COLOR{8, 10, 24, 255};
    constexpr Tint SELECTED_COLOR{40, 52, 96, 255};
    constexpr Tint MISSING_COLOR{84, 92, 124, 255};

    struct Box
    {
      std::int32_t left;
      std::int32_t top;
      std::int32_t right;
      std::int32_t bottom;
    };
    constexpr Box LIST{8, 28, 212, 330};
    constexpr Box SHIP{220, 28, 424, 330};
    constexpr Box DETAILS{432, 28, 632, 330};
    constexpr std::int32_t INSET = 8;
    constexpr std::int32_t LINE_HEIGHT = 11;

    /// One line of the list: the name of a place, or a find.
    struct Row
    {
      std::int32_t top = 0;
      FitPlace place = FitPlace::Nose;
      std::optional<FindKind> kind{}; // Nothing for the name of a place.
    };

    std::vector<Row> RowsOfList()
    {
      constexpr std::int32_t HEAD_HEIGHT = 15;
      constexpr std::int32_t ROW_HEIGHT = 14;
      std::vector<Row> rows;
      std::int32_t y = LIST.top + INSET;
      for (std::size_t place = 0; place < FIT_PLACE_COUNT; ++place)
      {
        rows.push_back({.top = y, .place = static_cast<FitPlace>(place)});
        y += HEAD_HEIGHT;
        for (std::size_t i = 0; i < FIND_COUNT; ++i)
        {
          const auto kind = static_cast<FindKind>(i);
          if (FitPlaceOf(kind) == static_cast<FitPlace>(place))
          {
            rows.push_back({.top = y, .place = FitPlaceOf(kind), .kind = kind});
            y += ROW_HEIGHT;
          }
        }
        y += ROW_HEIGHT;
      }
      return rows;
    }

    FindState StateOf(const BattleSnapshot& _state, FindKind _kind) noexcept
    {
      return _state.finds[static_cast<std::size_t>(_kind)].state;
    }

    bool IsOwned(const BattleSnapshot& _state, FindKind _kind) noexcept
    {
      const FindState state = StateOf(_state, _kind);
      return state == FindState::Stored || state == FindState::Fitted;
    }

    /// The next find that is at home, this way or that way. The same one when there is no other.
    FindKind Neighbor(const BattleSnapshot& _state, FindKind _from, std::size_t _step) noexcept
    {
      std::size_t index = static_cast<std::size_t>(_from);
      do
      {
        index = (index + _step) % FIND_COUNT;
      } while (!IsOwned(_state, static_cast<FindKind>(index)) && index != static_cast<std::size_t>(_from));
      return static_cast<FindKind>(index);
    }

    std::string Capitalized(std::string_view _text)
    {
      std::string text(_text);
      text.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(text.front())));
      return text;
    }

    void AddBox(Canvas& _canvas, const Box& _box, Tint _frame)
    {
      _canvas.AddBar({_box.left, _box.top}, _box.right - _box.left, _box.bottom - _box.top, _frame);
      _canvas.AddBar({_box.left + 1, _box.top + 1}, _box.right - _box.left - 2, _box.bottom - _box.top - 2, BOX_COLOR);
    }

    /// Returns the height below it.
    std::int32_t AddWrapped(Canvas& _canvas, const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topLeft, std::int32_t _width,
                            Tint _tint)
    {
      std::int32_t y = _topLeft.y;
      for (const std::string_view line : WrapText(_alphabet, _text, _width))
      {
        _canvas.AddText(_alphabet, line, {_topLeft.x, y}, _tint);
        y += LINE_HEIGHT;
      }
      return y;
    }

    /// The ship as it would be after the change.
    CombatShip Changed(const CombatShip& _ship, FindKind _kind) noexcept
    {
      CombatShip ship = _ship;
      if (ship.fitted.Has(_kind))
      {
        ship.fitted.Remove(_kind);
        return ship;
      }
      if (const std::optional<FindKind> before = ship.fitted.At(FitPlaceOf(_kind)))
      {
        ship.fitted.Remove(*before);
      }
      ship.fitted.Add(_kind);
      return ship;
    }

  } // namespace

  void HangarView::Open() noexcept
  {
    m_isOpen = true;
    m_openSeconds = 0.0F;
  }

  std::uint8_t HangarView::Step(const BattleSnapshot& _state, const HangarInput& _input)
  {
    const bool hasUnloaded = _state.hangarVisits != m_visits && _state.hangarVisits != 0; // Zero is another game that has just begun.
    m_visits = _state.hangarVisits;
    if (_input.leaves || !_state.isDocked)
    {
      m_isOpen = false;
    }
    else if (hasUnloaded && StepOf(_state.story) == StoryStep::Open) // On the first evening the story comes first.
    {
      Open();
    }
    if (!m_isOpen)
    {
      return NO_FIND;
    }
    m_openSeconds += _input.frameSeconds;
    if (!m_selected.has_value() || !IsOwned(_state, *m_selected))
    {
      // The first that is there. From the last one, one step on is the first.
      const FindKind first = Neighbor(_state, static_cast<FindKind>(FIND_COUNT - 1), 1);
      m_selected = IsOwned(_state, first) ? std::optional{first} : std::nullopt;
    }
    if (!m_selected.has_value())
    {
      return NO_FIND;
    }
    if (_input.goesUp || _input.goesDown)
    {
      m_selected = Neighbor(_state, *m_selected, _input.goesDown ? 1 : FIND_COUNT - 1);
    }
    bool confirms = _input.confirms;
    if (_input.clickPixel.has_value())
    {
      constexpr std::int32_t ABOVE = 3;
      constexpr std::int32_t BELOW = 11;
      const XMINT2& pixel = *_input.clickPixel;
      for (const Row& row : RowsOfList())
      {
        const bool isHere = pixel.x > LIST.left && pixel.x < LIST.right && pixel.y >= row.top - ABOVE && pixel.y < row.top + BELOW;
        if (isHere && row.kind.has_value() && IsOwned(_state, *row.kind))
        {
          confirms = confirms || m_selected == row.kind; // The second click on the same one.
          m_selected = row.kind;
        }
      }
    }
    return confirms ? static_cast<std::uint8_t>(*m_selected) : NO_FIND;
  }

  void HangarView::Draw(Canvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr std::int32_t CELL = 16;
    constexpr std::int32_t BAR_HEIGHT = 20;
    constexpr std::int32_t FOOT_TOP = SCREEN_HEIGHT - BAR_HEIGHT - 2;
    _canvas.AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, BEHIND);
    for (std::int32_t x = 0; x < SCREEN_WIDTH; x += CELL)
    {
      _canvas.AddBar({x, 0}, 1, SCREEN_HEIGHT, GRID);
    }
    for (std::int32_t y = 0; y < SCREEN_HEIGHT; y += CELL)
    {
      _canvas.AddBar({0, y}, SCREEN_WIDTH, 1, GRID);
    }
    _canvas.AddBar({0, 0}, SCREEN_WIDTH, BAR_HEIGHT, HEAD_COLOR);
    _canvas.AddText(_canvas.Large(), "Hangar", {INSET, 6}, QUEST_COLOR);
    _canvas.AddText(_canvas.Small(), std::format("Wren, level {}", _state.ship.progress.level), {74, 7}, QUIET_TEXT_COLOR);
    _canvas.AddTextRight(_canvas.Small(), "Esc: the station   W: back into the ship", {SCREEN_WIDTH - INSET, 7}, QUIET_TEXT_COLOR);
    DrawList(_canvas, _state);
    DrawShip(_canvas, _state);
    DrawDetails(_canvas, _state);
    _canvas.AddBar({0, FOOT_TOP}, SCREEN_WIDTH, SCREEN_HEIGHT - FOOT_TOP, HEAD_COLOR);
    if (m_selected.has_value())
    {
      const bool isFitted = StateOf(_state, *m_selected) == FindState::Fitted;
      _canvas.AddText(_canvas.Small(), "Up and down, or click: choose a find", {INSET, FOOT_TOP + 7}, QUIET_TEXT_COLOR);
      _canvas.AddTextRight(_canvas.Small(),
                           isFitted ? "Enter, or click again: take it off" : "Enter, or click again: put it on the ship. It costs nothing",
                           {SCREEN_WIDTH - INSET, FOOT_TOP + 7}, TEXT_COLOR);
    }
  }

  void HangarView::DrawList(Canvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr std::int32_t INDENT = 24;
    AddBox(_canvas, LIST, FRAME_COLOR);
    for (const Row& row : RowsOfList())
    {
      if (!row.kind.has_value())
      {
        _canvas.AddText(_canvas.Large(), Capitalized(NameOf(row.place)), {LIST.left + INSET, row.top}, QUEST_COLOR);
        continue;
      }
      if (m_selected == row.kind)
      {
        _canvas.AddBar({LIST.left + 2, row.top - 3}, LIST.right - LIST.left - 4, 13, SELECTED_COLOR);
      }
      const bool isOwned = IsOwned(_state, *row.kind);
      const bool isFitted = StateOf(_state, *row.kind) == FindState::Fitted;
      const Tint quiet = isOwned ? TEXT_COLOR : MISSING_COLOR;
      _canvas.AddText(_canvas.Small(), isOwned ? TextOf(*row.kind).name : "Not found yet", {INDENT, row.top},
                      isFitted ? HULL_COLOR : quiet);
      if (isOwned)
      {
        _canvas.AddTextRight(_canvas.Small(), isFitted ? "on the ship" : "in storage", {LIST.right - INSET, row.top},
                             isFitted ? HULL_COLOR : QUIET_TEXT_COLOR);
      }
    }
    _canvas.AddText(_canvas.Small(), "In storage nothing can be lost.", {LIST.left + INSET, LIST.bottom - 16}, QUIET_TEXT_COLOR);
  }

  void HangarView::DrawShip(Canvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr std::int32_t COLUMN = 66;
    constexpr std::int32_t MARGIN = 10;
    constexpr float TURNS_PER_SECOND = 1.6F; // From one picture to the next.
    constexpr std::int32_t SCALE = 2;
    constexpr std::int32_t MIDDLE_Y = 142;
    AddBox(_canvas, SHIP, FRAME_COLOR);
    // It turns, or nobody would see what is on the stern.
    const auto facing = static_cast<std::uint32_t>(m_openSeconds * TURNS_PER_SECOND + 2.0F) % static_cast<std::uint32_t>(FACING_COUNT);
    const XMINT2& size = _canvas.PictureSize(TextureId::Wren);
    const XMINT2 topLeft{(SHIP.left + SHIP.right) / 2 - size.x * SCALE / 2, MIDDLE_Y - size.y * SCALE / 2};
    const Neuron::SpriteRect whole{0, 0, size.x, size.y};
    _canvas.AddPart(TextureId::Wren, facing, whole, topLeft, SCALE);
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      if (_state.ship.fitted.Has(static_cast<FindKind>(i)))
      {
        _canvas.AddPart(TextureId::WrenFits, FitSlice(static_cast<FindKind>(i), facing), whole, topLeft, SCALE);
      }
    }
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(FIT_PLACE_COUNT); ++i)
    {
      const auto place = static_cast<FitPlace>(i);
      const std::optional<FindKind> kind = _state.ship.fitted.At(place);
      const std::int32_t x = SHIP.left + MARGIN + i * COLUMN;
      _canvas.AddText(_canvas.Small(), Capitalized(NameOf(place)), {x, SHIP.top + MARGIN}, QUEST_COLOR);
      _canvas.AddText(_canvas.Small(), kind.has_value() ? TextOf(*kind).name : "Empty", {x, SHIP.top + 2 * MARGIN},
                      kind.has_value() ? TEXT_COLOR : MISSING_COLOR);
    }
    DrawNumbers(_canvas, _state);
  }

  void HangarView::DrawNumbers(Canvas& _canvas, const BattleSnapshot& _state) const
  {
    struct Number
    {
      std::string_view name;
      float (*valueOf)(const CombatShip&);
      int digits;
    };
    constexpr std::array<Number, 6> NUMBERS{{
      {"Hull", [](const CombatShip& _ship) { return _ship.FullHull(); }, 0},
      {"Shield", [](const CombatShip& _ship) { return _ship.WholeShield(); }, 0},
      {"Top speed", [](const CombatShip& _ship) { return TuningOf(_ship).maxSpeedUnitsPerSecond; }, 0},
      {"Turning, degrees a second",
       [](const CombatShip& _ship) { return DirectX::XMConvertToDegrees(TuningOf(_ship).turnRadiansPerSecond); }, 0},
      {"Cannon, damage a second", [](const CombatShip& _ship) { return CannonDamage(_ship) / CannonSeconds(_ship); }, 1},
      {"Cannon reaches", [](const CombatShip& _ship) { return ReachUnits(_ship, Ability::Cannon); }, 0},
    }};
    constexpr std::int32_t ROW_HEIGHT = 12;
    constexpr std::int32_t NOW_RIGHT = SHIP.right - 54;
    constexpr std::int32_t THEN_RIGHT = SHIP.right - 10;
    constexpr float SAME = 0.05F;
    CombatShip now = _state.ship;
    now.isOverheated = false;
    const std::optional<CombatShip> then = m_selected.has_value() ? std::optional{Changed(now, *m_selected)} : std::nullopt;
    std::int32_t y = SHIP.bottom - 10 - (static_cast<std::int32_t>(NUMBERS.size()) + 1) * ROW_HEIGHT;
    _canvas.AddTextRight(_canvas.Small(), "now", {NOW_RIGHT, y}, QUIET_TEXT_COLOR);
    if (then.has_value())
    {
      _canvas.AddTextRight(_canvas.Small(), now.fitted.Has(*m_selected) ? "without" : "with it", {THEN_RIGHT, y}, QUIET_TEXT_COLOR);
    }
    for (const Number& number : NUMBERS)
    {
      y += ROW_HEIGHT;
      const float before = number.valueOf(now);
      _canvas.AddText(_canvas.Small(), number.name, {SHIP.left + 10, y}, QUIET_TEXT_COLOR);
      _canvas.AddTextRight(_canvas.Small(), std::format("{:.{}f}", before, number.digits), {NOW_RIGHT, y}, TEXT_COLOR);
      if (!then.has_value())
      {
        continue;
      }
      const float after = number.valueOf(*then);
      const Tint change = after > before ? HULL_COLOR : ENEMY_COLOR;
      _canvas.AddTextRight(_canvas.Small(), std::format("{:.{}f}", after, number.digits), {THEN_RIGHT, y},
                           std::abs(after - before) < SAME ? QUIET_TEXT_COLOR : change);
    }
  }

  void HangarView::DrawDetails(Canvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr std::int32_t LEFT = DETAILS.left + INSET;
    constexpr std::int32_t RIGHT = DETAILS.right - INSET;
    constexpr std::int32_t WIDTH = RIGHT - LEFT;
    AddBox(_canvas, DETAILS, DETAILS_FRAME_COLOR);
    std::int32_t y = DETAILS.top + INSET;
    if (!m_selected.has_value())
    {
      _canvas.AddText(_canvas.Large(), "Empty shelves", {LEFT, y}, QUEST_COLOR);
      AddWrapped(_canvas, _canvas.Small(), "Whatever you bring home is kept here. Then you choose what goes on the ship.", {LEFT, y + 20},
                 WIDTH, TEXT_COLOR);
      return;
    }
    const FindText& text = TextOf(*m_selected);
    const FitPlace place = FitPlaceOf(*m_selected);
    _canvas.AddText(_canvas.Large(), text.name, {LEFT, y}, QUEST_COLOR);
    _canvas.AddTextRight(_canvas.Small(), Capitalized(NameOf(place)), {RIGHT, y + 1}, HULL_COLOR);
    struct Part
    {
      std::string_view head;
      std::string_view text;
      Tint tint;
    };
    y += 22;
    for (const Part& part : {Part{"Gives", text.gain, HULL_COLOR}, Part{"Costs", text.cost, HOT_COLOR},
                             Part{"Good for", text.goodFor, QUIET_TEXT_COLOR}, Part{"Bad for", text.badFor, QUIET_TEXT_COLOR}})
    {
      _canvas.AddText(_canvas.Small(), part.head, {LEFT, y}, part.tint);
      y = AddWrapped(_canvas, _canvas.Small(), part.text, {LEFT, y + LINE_HEIGHT}, WIDTH, TEXT_COLOR) + 7;
    }
    const std::optional<FindKind> before = _state.ship.fitted.At(place);
    if (before.has_value() && before != m_selected)
    {
      _canvas.AddBar({LEFT, y}, WIDTH, 1, FRAME_COLOR);
      _canvas.AddText(_canvas.Small(), "Takes the place of", {LEFT, y + 7}, QUIET_TEXT_COLOR);
      _canvas.AddTextRight(_canvas.Small(), TextOf(*before).name, {RIGHT, y + 7}, TEXT_COLOR);
    }

    // Ines, the first in the sheet of the crew.
    constexpr std::int32_t FACE = 48;
    constexpr std::int32_t FACE_TOP = DETAILS.bottom - INSET - FACE;
    constexpr std::int32_t WORDS_LEFT = LEFT + FACE + 8;
    _canvas.AddBar({LEFT - 1, FACE_TOP - 1}, FACE + 2, FACE + 2, FRAME_COLOR);
    _canvas.AddPart(TextureId::CrewPortraits, 0, {0, 0, FACE, FACE}, {LEFT, FACE_TOP});
    _canvas.AddText(_canvas.Large(), "Ines", {WORDS_LEFT, FACE_TOP}, HULL_COLOR);
    AddWrapped(_canvas, _canvas.Small(), text.advice, {WORDS_LEFT, FACE_TOP + 14}, RIGHT - WORDS_LEFT, TEXT_COLOR);
  }

} // namespace Game
