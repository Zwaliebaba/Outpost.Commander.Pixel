#include "pch.h"

#include "HangarView.h"

#include "Abilities.h"
#include "Controls.h"
#include "GameTexts.h"
#include "GameTextures.h"

#include <format>
#include <string>
#include <string_view>

using namespace Neuron;

namespace Game
{

  using DirectX::XMINT2;

  namespace
  {

    constexpr Tint BEHIND{12, 14, 30, 255};
    constexpr Tint GRID{17, 20, 42, 255};
    constexpr Tint HEAD_COLOR{20, 24, 50, 255};
    constexpr Tint FRAME_COLOR{50, 62, 100, 255};
    constexpr Tint DETAILS_FRAME_COLOR{120, 104, 50, 255};
    constexpr Tint BOX_COLOR{8, 10, 24, 255};
    constexpr RowStyle FINDS{.litFill = {40, 52, 96, 255}};
    constexpr Tint MISSING_COLOR{84, 92, 124, 255};

    constexpr ScreenArea LIST{{8, 28}, {204, 302}};
    constexpr ScreenArea SHIP{{220, 28}, {204, 302}};
    constexpr ScreenArea DETAILS{{432, 28}, {200, 302}};
    constexpr std::int32_t INSET = 8;
    constexpr std::int32_t LINE_HEIGHT = 11;

    /// One line of the list: the name of a place, or a find.
    struct Line
    {
      ScreenArea area;
      FitPlace place = FitPlace::Nose;
      std::optional<FindKind> kind{}; // Nothing for the name of a place.
    };

    std::vector<Line> LinesOfList()
    {
      constexpr std::int32_t HEAD_HEIGHT = 15;
      constexpr std::int32_t ROW_HEIGHT = ICON_PIXELS + 2;
      constexpr std::int32_t ABOVE_TEXT = 4;
      std::vector<Line> lines;
      std::int32_t y = LIST.topLeft.y + INSET;
      const auto add = [&](std::int32_t _height, FitPlace _place, std::optional<FindKind> _kind)
      {
        lines.push_back(
          {.area = {{LIST.topLeft.x + 2, y - ABOVE_TEXT}, {LIST.size.x - 4, ROW_HEIGHT - 1}}, .place = _place, .kind = _kind});
        y += _height;
      };
      for (std::size_t i = 0; i < FIT_PLACE_COUNT; ++i)
      {
        const auto place = static_cast<FitPlace>(i);
        add(HEAD_HEIGHT, place, std::nullopt);
        for (std::size_t find = 0; find < FIND_COUNT; ++find)
        {
          const auto kind = static_cast<FindKind>(find);
          if (FitPlaceOf(kind) == place)
          {
            add(ROW_HEIGHT, place, kind);
          }
        }
        y += ROW_HEIGHT;
      }
      return lines;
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

    /// The finds belong to the Wren, and it stands here also when another ship flies.
    BattleSnapshot WithWren(const BattleSnapshot& _state)
    {
      BattleSnapshot state = _state;
      state.ship.kind = OwnShip::Wren;
      state.ship.fitted = {};
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const auto kind = static_cast<FindKind>(i);
        if (StateOf(_state, kind) == FindState::Fitted)
        {
          state.ship.fitted.Add(kind);
        }
      }
      return state;
    }

  } // namespace

  ScreenArea HangarView::AreaOfFitting() noexcept
  {
    return {{SHIP.topLeft.x, SHIP.Bottom() + 7}, {SHIP.size.x, 19}};
  }

  void HangarView::Open(std::optional<FindKind> _brought) noexcept
  {
    m_isOpen = true;
    m_selected = _brought.has_value() ? _brought : m_selected;
    m_openSeconds = 0.0F;
  }

  std::uint8_t HangarView::Step(const BattleSnapshot& _state, const HangarInput& _input)
  {
    if (_input.leaves || !_state.isDocked)
    {
      m_isOpen = false;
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
      confirms = confirms || AreaOfFitting().Contains(*_input.clickPixel);
      for (const Line& line : LinesOfList())
      {
        if (line.kind.has_value() && IsOwned(_state, *line.kind) && line.area.Contains(*_input.clickPixel))
        {
          confirms = confirms || m_selected == line.kind; // The second click on the same one.
          m_selected = line.kind;
        }
      }
    }
    return confirms ? static_cast<std::uint8_t>(*m_selected) : NO_FIND;
  }

  void HangarView::Draw(GameCanvas& _canvas, const BattleSnapshot& _state) const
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
    _canvas.AddText(_canvas.Large(), TextOf(TextId::HangarTitle), {INSET, 6}, QUEST_COLOR);
    _canvas.AddText(_canvas.Small(), FillText(TextOf(TextId::HangarShip), {{"level", std::to_string(_state.ship.progress.level)}}), {74, 7},
                    QUIET_TEXT_COLOR);
    _canvas.AddTextRight(_canvas.Small(), TextOf(TextId::HangarLeave), {SCREEN_WIDTH - INSET, 7}, QUIET_TEXT_COLOR);
    const BattleSnapshot state = WithWren(_state);
    DrawList(_canvas, state);
    DrawShip(_canvas, state);
    DrawDetails(_canvas, state);
    _canvas.AddBar({0, FOOT_TOP}, SCREEN_WIDTH, SCREEN_HEIGHT - FOOT_TOP, HEAD_COLOR);
    if (m_selected.has_value())
    {
      const bool isFitted = StateOf(_state, *m_selected) == FindState::Fitted;
      _canvas.AddText(_canvas.Small(), TextOf(TextId::HangarChoose), {INSET, FOOT_TOP + 7}, QUIET_TEXT_COLOR);
      AddButton(_canvas,
                {.area = AreaOfFitting(), .text = TextOf(isFitted ? TextId::HangarTakeOff : TextId::HangarPutOn), .tint = QUEST_COLOR},
                {.fill = FINDS.litFill, .litFill = FINDS.litFill});
      _canvas.AddTextRight(_canvas.Small(), TextOf(TextId::HangarEnter), {SCREEN_WIDTH - INSET, FOOT_TOP + 7}, QUIET_TEXT_COLOR);
    }
  }

  void HangarView::DrawList(GameCanvas& _canvas, const BattleSnapshot& _state) const
  {
    AddPanel(_canvas, LIST, {.fill = BOX_COLOR, .frame = FRAME_COLOR});
    for (const Line& line : LinesOfList())
    {
      if (!line.kind.has_value())
      {
        _canvas.AddText(_canvas.Large(), TextOf(line.place).name, {LIST.topLeft.x + INSET, line.area.topLeft.y + 4}, QUEST_COLOR);
        continue;
      }
      const bool isOwned = IsOwned(_state, *line.kind);
      const bool isFitted = StateOf(_state, *line.kind) == FindState::Fitted;
      const Tint quiet = isOwned ? TEXT_COLOR : MISSING_COLOR;
      AddRow(_canvas, _canvas.Small(),
             {.area = line.area,
              .text = isOwned ? TextOf(*line.kind).name : TextOf(TextId::HangarNotFound),
              .tint = isFitted ? HULL_COLOR : quiet,
              .note = isOwned && !isFitted ? TextOf(TextId::HangarInStorage) : std::string_view{},
              .noteTint = QUIET_TEXT_COLOR,
              .isChosen = m_selected == line.kind,
              .textInset = 24,
              .noteInset = 6},
             FINDS);
      const XMINT2& corner = line.area.topLeft;
      if (isOwned)
      {
        constexpr std::int32_t ICON_INSET = 4;
        _canvas.AddPart(TextureId::MvpUi, 0, FIND_ICONS[static_cast<std::size_t>(*line.kind)], {corner.x + ICON_INSET, corner.y});
      }
      if (isFitted)
      {
        _canvas.AddPart(TextureId::MvpUi, 0, FITTED_ICON, {line.area.Right() - ICON_PIXELS - 4, corner.y});
      }
    }
    _canvas.AddText(_canvas.Small(), TextOf(TextId::HangarSafe), {LIST.topLeft.x + INSET, LIST.Bottom() - 16}, QUIET_TEXT_COLOR);
  }

  void HangarView::DrawShip(GameCanvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr std::int32_t COLUMN = 66;
    constexpr std::int32_t MARGIN = 10;
    constexpr float TURNS_PER_SECOND = 1.6F; // From one picture to the next.
    constexpr std::int32_t SCALE = 2;
    constexpr std::int32_t MIDDLE_Y = 142;
    AddPanel(_canvas, SHIP, {.fill = BOX_COLOR, .frame = FRAME_COLOR});
    // It turns, or nobody would see what is on the stern.
    const auto facing = static_cast<std::uint32_t>(m_openSeconds * TURNS_PER_SECOND + 2.0F) % static_cast<std::uint32_t>(FACING_COUNT);
    const XMINT2& size = _canvas.PictureSize(TextureId::Wren);
    const XMINT2 topLeft{SHIP.Middle().x - size.x * SCALE / 2, MIDDLE_Y - size.y * SCALE / 2};
    const SpriteRect whole{0, 0, size.x, size.y};
    _canvas.AddPart(TextureId::Wren, ShipAnimationSlice(facing, m_openSeconds, false), whole, topLeft, SCALE);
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
      const std::int32_t x = SHIP.topLeft.x + MARGIN + i * COLUMN;
      _canvas.AddText(_canvas.Small(), TextOf(place).name, {x, SHIP.topLeft.y + MARGIN}, QUEST_COLOR);
      _canvas.AddText(_canvas.Small(), kind.has_value() ? TextOf(*kind).name : TextOf(TextId::HangarEmpty),
                      {x, SHIP.topLeft.y + 2 * MARGIN}, kind.has_value() ? TEXT_COLOR : MISSING_COLOR);
    }
    DrawNumbers(_canvas, _state);
  }

  void HangarView::DrawNumbers(GameCanvas& _canvas, const BattleSnapshot& _state) const
  {
    struct Number
    {
      TextId name;
      float (*valueOf)(const CombatShip&);
      int digits;
    };
    constexpr std::array<Number, 6> NUMBERS{{
      {TextId::HangarHull, [](const CombatShip& _ship) { return _ship.FullHull(); }, 0},
      {TextId::HangarShield, [](const CombatShip& _ship) { return _ship.WholeShield(); }, 0},
      {TextId::HangarSpeed, [](const CombatShip& _ship) { return TuningOf(_ship).maxSpeedUnitsPerSecond; }, 0},
      {TextId::HangarTurning, [](const CombatShip& _ship) { return DirectX::XMConvertToDegrees(TuningOf(_ship).turnRadiansPerSecond); }, 0},
      {TextId::HangarDamage, [](const CombatShip& _ship) { return CannonDamage(_ship) / CannonSeconds(_ship); }, 1},
      {TextId::HangarReach, [](const CombatShip& _ship) { return ReachUnits(_ship, Ability::Cannon); }, 0},
    }};
    constexpr std::int32_t ROW_HEIGHT = 12;
    constexpr std::int32_t NOW_RIGHT = SHIP.Right() - 54;
    constexpr std::int32_t THEN_RIGHT = SHIP.Right() - 10;
    constexpr float SAME = 0.05F;
    CombatShip now = _state.ship;
    now.isOverheated = false;
    const std::optional<CombatShip> then = m_selected.has_value() ? std::optional{Changed(now, *m_selected)} : std::nullopt;
    std::int32_t y = SHIP.Bottom() - 10 - (static_cast<std::int32_t>(NUMBERS.size()) + 1) * ROW_HEIGHT;
    _canvas.AddTextRight(_canvas.Small(), TextOf(TextId::HangarNow), {NOW_RIGHT, y}, QUIET_TEXT_COLOR);
    if (then.has_value())
    {
      _canvas.AddTextRight(_canvas.Small(), TextOf(now.fitted.Has(*m_selected) ? TextId::HangarWithout : TextId::HangarWithIt),
                           {THEN_RIGHT, y}, QUIET_TEXT_COLOR);
    }
    for (const Number& number : NUMBERS)
    {
      y += ROW_HEIGHT;
      const float before = number.valueOf(now);
      _canvas.AddText(_canvas.Small(), TextOf(number.name), {SHIP.topLeft.x + 10, y}, QUIET_TEXT_COLOR);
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

  void HangarView::DrawDetails(GameCanvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr std::int32_t LEFT = DETAILS.topLeft.x + INSET;
    constexpr std::int32_t RIGHT = DETAILS.Right() - INSET;
    constexpr std::int32_t WIDTH = RIGHT - LEFT;
    AddPanel(_canvas, DETAILS, {.fill = BOX_COLOR, .frame = DETAILS_FRAME_COLOR});
    std::int32_t y = DETAILS.topLeft.y + INSET;
    if (!m_selected.has_value())
    {
      _canvas.AddText(_canvas.Large(), TextOf(TextId::HangarEmptyShelves), {LEFT, y}, QUEST_COLOR);
      AddWrappedText(_canvas, _canvas.Small(), TextOf(TextId::HangarKept), {{LEFT, y + 20}, WIDTH, LINE_HEIGHT}, TEXT_COLOR);
      return;
    }
    const FindText& text = TextOf(*m_selected);
    const FitPlace place = FitPlaceOf(*m_selected);
    _canvas.AddText(_canvas.Large(), text.name, {LEFT, y}, QUEST_COLOR);
    _canvas.AddTextRight(_canvas.Small(), TextOf(place).name, {RIGHT, y + 1}, HULL_COLOR);
    struct Part
    {
      std::string_view head;
      std::string_view text;
      Tint tint;
    };
    y += 22;
    for (const Part& part :
         {Part{TextOf(TextId::HangarGives), text.gain, HULL_COLOR}, Part{TextOf(TextId::HangarCosts), text.cost, HOT_COLOR},
          Part{TextOf(TextId::HangarGoodFor), text.goodFor, QUIET_TEXT_COLOR},
          Part{TextOf(TextId::HangarBadFor), text.badFor, QUIET_TEXT_COLOR}})
    {
      _canvas.AddText(_canvas.Small(), part.head, {LEFT, y}, part.tint);
      y = AddWrappedText(_canvas, _canvas.Small(), part.text, {{LEFT, y + LINE_HEIGHT}, WIDTH, LINE_HEIGHT}, TEXT_COLOR) + 7;
    }
    const std::optional<FindKind> before = _state.ship.fitted.At(place);
    if (before.has_value() && before != m_selected)
    {
      _canvas.AddBar({LEFT, y}, WIDTH, 1, FRAME_COLOR);
      _canvas.AddText(_canvas.Small(), TextOf(TextId::HangarReplaces), {LEFT, y + 7}, QUIET_TEXT_COLOR);
      _canvas.AddTextRight(_canvas.Small(), TextOf(*before).name, {RIGHT, y + 7}, TEXT_COLOR);
    }

    // Ines, the first in the sheet of the crew.
    constexpr std::int32_t FACE = 48;
    constexpr std::int32_t FACE_TOP = DETAILS.Bottom() - INSET - FACE;
    constexpr std::int32_t WORDS_LEFT = LEFT + FACE + 8;
    _canvas.AddBar({LEFT - 1, FACE_TOP - 1}, FACE + 2, FACE + 2, FRAME_COLOR);
    _canvas.AddPart(TextureId::CrewPortraits, 0, {0, 0, FACE, FACE}, {LEFT, FACE_TOP});
    _canvas.AddText(_canvas.Large(), NameOf(Person::Ines), {WORDS_LEFT, FACE_TOP}, HULL_COLOR);
    AddWrappedText(_canvas, _canvas.Small(), text.advice, {{WORDS_LEFT, FACE_TOP + 14}, RIGHT - WORDS_LEFT, LINE_HEIGHT}, TEXT_COLOR);
  }

} // namespace Game
