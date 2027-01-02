#include "pch.h"

#include "WorkshopView.h"

#include "Controls.h"
#include "FirstEvening.h"
#include "StoryTexts.h"

#include <functional>
#include <ranges>

using namespace DirectX;
using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr std::array<OwnShip, OWN_SHIP_COUNT> SHIPS{OwnShip::Wren, OwnShip::RamWithShield, OwnShip::RamWithCallSign};
    constexpr std::uint32_t TO_THE_RIGHT = 0; // And a little towards us, as the floor lies.
    constexpr Tint BOX_FILL{10, 13, 26, 230};
    constexpr Tint WITHOUT_LAMP{112, 116, 142, 255};

    Parts AtHand(const BattleSnapshot& _state) noexcept
    {
      Parts parts = _state.storedParts;
      parts.Add(_state.locker);
      return parts;
    }

    /// In the middle, with each of its pixels as so many on the scene.
    void AddShip(GameCanvas& _canvas, TextureId _texture, std::uint32_t _slice, const XMINT2& _middle, std::int32_t _scale, Tint _tint = {})
    {
      const XMINT2& size = _canvas.PictureSize(_texture);
      _canvas.AddPart(_texture, _slice, {0, 0, size.x, size.y}, {_middle.x - size.x * _scale / 2, _middle.y - size.y * _scale / 2}, _scale,
                      _tint);
    }

    TextId ChosenLine(OwnShip _ship) noexcept
    {
      constexpr std::array<TextId, OWN_SHIP_COUNT> LINES{TextId::RepairChoseWren, TextId::RepairChoseShield, TextId::RepairChoseCallSign};
      return LINES[static_cast<std::size_t>(_ship)];
    }

  } // namespace

  TextureId TextureOf(OwnShip _ship) noexcept
  {
    constexpr std::array<TextureId, OWN_SHIP_COUNT> TEXTURES{TextureId::Wren, TextureId::OwnRam, TextureId::DisguisedRam};
    return TEXTURES[static_cast<std::size_t>(_ship)];
  }

  Parts PartsToFind(const BattleSnapshot& _state) noexcept
  {
    Parts parts = _state.story.secondShip.IsInWork() ? PartsMissing(_state.story.secondShip) : Parts{};
    parts.Remove(AtHand(_state));
    return parts;
  }

  bool IsAnyOf(const Parts& _parts, const Parts& _wanted) noexcept
  {
    return std::ranges::any_of(std::views::iota(std::size_t{0}, PART_COUNT),
                               [&](std::size_t _kind) { return _parts.counts[_kind] > 0 && _wanted.counts[_kind] > 0; });
  }

  bool IsRepairAboard(const BattleSnapshot& _state) noexcept
  {
    const SecondShip& ram = _state.story.secondShip;
    return ram.isIceAboard || (ram.IsInWork() && IsAnyOf(_state.locker, PartsMissing(ram)));
  }

  TextId NextFor(const SecondShip& _ram, TextId _otherwise) noexcept
  {
    constexpr std::array<TextId, RAM_SECTION_COUNT> NEXT{TextId::RepairNextIce, TextId::RepairNextServos, TextId::RepairNextCoils,
                                                         TextId::RepairNextLenses};
    if (std::ranges::count(_ram.isDone, false) != 1)
    {
      return _otherwise;
    }
    return NEXT[static_cast<std::size_t>(std::ranges::find(_ram.isDone, false) - _ram.isDone.begin())];
  }

  std::array<RepairRow, RAM_SECTION_COUNT> RepairRows(const BattleSnapshot& _state)
  {
    struct Names
    {
      TextId section;
      TextId thing;
      TextId where;
      TextId works;
    };
    constexpr std::array<Names, RAM_SECTION_COUNT> NAMES{{
      {TextId::RepairFuel, TextId::RepairIce, TextId::RepairWhereIce, TextId::RepairFuelWorks},
      {TextId::RepairEngine, TextId::RepairServos, TextId::RepairWhereServos, TextId::RepairEngineWorks},
      {TextId::RepairCooling, TextId::RepairCoils, TextId::RepairWhereCoils, TextId::RepairCoolingWorks},
      {TextId::RepairEyes, TextId::RepairLenses, TextId::RepairWhereLenses, TextId::RepairEyesWork},
    }};
    const SecondShip& ram = _state.story.secondShip;
    const Parts atHand = AtHand(_state);
    std::array<RepairRow, RAM_SECTION_COUNT> rows;
    for (std::size_t i = 0; i < RAM_SECTION_COUNT; ++i)
    {
      const auto section = static_cast<RamSection>(i);
      int all = 1;
      int count = ram.isIceAboard ? 1 : 0;
      for (std::size_t kind = 0; kind < PART_COUNT; ++kind)
      {
        if (const int wanted = PartsFor(section).counts[kind]; wanted > 0) // One kind for each section.
        {
          all = wanted;
          count = std::min<int>(atHand.counts[kind], wanted);
        }
      }
      const bool isDone = ram.Has(section);
      rows[i] = {.section = TextOf(NAMES[i].section),
                 .thing = TextOf(NAMES[i].thing),
                 .count = isDone ? std::string(TextOf(TextId::RepairDone))
                                 : FillText(TextOf(TextId::RepairCount), {{"count", std::to_string(count)}, {"all", std::to_string(all)}}),
                 .note = TextOf(isDone ? NAMES[i].works : NAMES[i].where),
                 .isDone = isDone,
                 .isEnough = isDone || count == all};
    }
    return rows;
  }

  bool WorkshopView::IsShown(const Story& _story) noexcept
  {
    return HasWreckAtHome(_story) && _story.secondShip.isLookedAt;
  }

  ScreenArea WorkshopView::AreaOf(OwnShip _ship, const SecondShip& _known) noexcept
  {
    constexpr std::int32_t TOP = 20;
    constexpr std::int32_t HEIGHT = 244;
    const auto index = static_cast<std::int32_t>(_ship);
    if (!_known.IsWhole())
    {
      return {};
    }
    if (_known.hasChosen)
    {
      return {{11 + index * 209, TOP}, {200, HEIGHT}};
    }
    return _ship == OwnShip::Wren ? ScreenArea{} : ScreenArea{{40 + (index - 1) * 290, TOP}, {270, HEIGHT}};
  }

  StoryCommand WorkshopView::Step(const BattleSnapshot& _state, const XMINT2& _mousePixel, bool _isClicked) noexcept
  {
    const SecondShip& ram = _state.story.secondShip;
    if (!_state.isDocked)
    {
      m_doneBefore = ram.isDone;
      m_hasJustChosen = false;
      return {};
    }
    for (const OwnShip ship : SHIPS)
    {
      if (_isClicked && AreaOf(ship, ram).Contains(_mousePixel))
      {
        m_hasJustChosen = true;
        return {.action = StoryAction::Fly, .person = {}, .word = {}, .ship = ship};
      }
    }
    return {};
  }

  void WorkshopView::DrawList(GameCanvas& _canvas, const BattleSnapshot& _state) const
  {
    constexpr XMINT2 SHIP_MIDDLE{470, 186};
    constexpr std::int32_t SCALE = 3;
    const SecondShip& ram = _state.story.secondShip;
    // It stands further back than the light, and each section that is done brings a lamp.
    const auto doneCount = static_cast<std::uint8_t>(std::ranges::count(ram.isDone, true));
    const auto light = [&](std::uint8_t _dark, std::uint8_t _each) { return static_cast<std::uint8_t>(_dark + _each * doneCount); };
    const Tint wreckTint{light(132, 24), light(134, 24), light(156, 20), 255};
    if (ram.Has(RamSection::Engine))
    {
      AddShip(_canvas, TextureId::Ram, ShipAnimationSlice(TO_THE_RIGHT, _state.elapsedSeconds, true), SHIP_MIDDLE, SCALE);
    }
    else
    {
      AddShip(_canvas, TextureId::RamWreck, WreckAnimationSlice(TextureId::RamWreck, TO_THE_RIGHT, _state.elapsedSeconds), SHIP_MIDDLE,
              SCALE, wreckTint);
    }

    constexpr ScreenArea LIST{{24, 70}, {262, 148}};
    constexpr std::int32_t INSET = 10;
    constexpr std::int32_t THING_LEFT = 80;
    constexpr std::int32_t ROW_HEIGHT = 29;
    AddPanel(_canvas, LIST, {.fill = BOX_FILL, .frame = QUEST_COLOR});
    const XMINT2& corner = LIST.topLeft;
    _canvas.AddText(_canvas.Large(), TextOf(TextId::RepairTitle), {corner.x + INSET, corner.y + 8}, TEXT_COLOR);
    std::int32_t y = corner.y + 30;
    for (const RepairRow& row : RepairRows(_state))
    {
      _canvas.AddText(_canvas.Large(), row.section, {corner.x + INSET, y}, row.isDone ? HULL_COLOR : TEXT_COLOR);
      _canvas.AddText(_canvas.Large(), row.thing, {corner.x + THING_LEFT, y}, row.isDone ? HULL_COLOR : QUEST_COLOR);
      _canvas.AddTextRight(_canvas.Large(), row.count, {LIST.Right() - INSET, y}, row.isDone ? HULL_COLOR : QUIET_TEXT_COLOR);
      _canvas.AddText(_canvas.Small(), row.note, {corner.x + THING_LEFT, y + 12}, QUIET_TEXT_COLOR);
      y += ROW_HEIGHT;
    }

    // What is new comes first. Otherwise what is left to do.
    const auto isNew = [&](RamSection _section) { return ram.Has(_section) && !m_doneBefore[static_cast<std::size_t>(_section)]; };
    const auto missing = std::ranges::count(ram.isDone, false);
    TextId line = missing == RAM_SECTION_COUNT ? TextId::RepairFourThings : TextId::RepairNotYet;
    if (isNew(RamSection::Engine))
    {
      line = ram.Has(RamSection::Eyes) ? TextId::RepairHasEngine : TextId::RepairHasEngineBlind;
    }
    else if (isNew(RamSection::Eyes))
    {
      line = TextId::RepairHasEyes;
    }
    else if (isNew(RamSection::Cooling))
    {
      line = TextId::RepairHasCooling;
    }
    else if (isNew(RamSection::Fuel))
    {
      line = TextId::RepairHasFuel;
    }
    AddEveningBox(_canvas, {.speaker = NameOf(Person::Ines),
                            .face = Person::Ines,
                            .line = std::string(TextOf(line)),
                            .action = TextOf(NextFor(ram, TextId::RepairAnyOrder))});
  }

  void WorkshopView::DrawShips(GameCanvas& _canvas, const BattleSnapshot& _state, const XMINT2& _mousePixel) const
  {
    constexpr std::array<TextId, OWN_SHIP_COUNT> TITLES{TextId::RepairWren, TextId::RepairOurShield, TextId::RepairCallSign};
    constexpr std::array<TextId, OWN_SHIP_COUNT> ABOUT{TextId::RepairWrenIs, TextId::RepairOurShieldIs, TextId::RepairCallSignIs};
    constexpr std::int32_t SHIP_BELOW_TOP = 88;
    constexpr std::int32_t TEXT_BELOW_TOP = 166;
    constexpr std::int32_t LINE_HEIGHT = 12;
    const SecondShip& ram = _state.story.secondShip;
    for (const OwnShip ship : SHIPS)
    {
      const ScreenArea area = AreaOf(ship, ram);
      if (area.size.x == 0)
      {
        continue;
      }
      const auto index = static_cast<std::size_t>(ship);
      const bool isBelowMouse = area.Contains(_mousePixel);
      const bool isFlown = ram.hasChosen && ram.flown == ship;
      const bool isLit = isBelowMouse || isFlown || !ram.hasChosen; // One lamp, over the ship that flies.
      AddPanel(_canvas, area, {.fill = isBelowMouse ? Tint{24, 29, 50, 235} : BOX_FILL, .frame = FRAME_COLOR});
      const XMINT2 middle{area.Middle().x, area.topLeft.y + SHIP_BELOW_TOP};
      if (ship == OwnShip::RamWithShield)
      {
        constexpr std::int32_t DOT_COUNT = 72;
        for (std::int32_t i = 0; i < DOT_COUNT; ++i)
        {
          const float angle = XM_2PI * static_cast<float>(i) / static_cast<float>(DOT_COUNT);
          _canvas.AddBar({middle.x + static_cast<std::int32_t>(94.0F * std::cos(angle)),
                          middle.y + 4 + static_cast<std::int32_t>(56.0F * std::sin(angle))},
                         2, 2, SHIELD_COLOR);
        }
      }
      AddShip(_canvas, TextureOf(ship), ShipAnimationSlice(TO_THE_RIGHT, _state.elapsedSeconds, isFlown), middle, 2,
              isLit ? Tint{} : WITHOUT_LAMP);
      const std::string_view title = TextOf(TITLES[index]);
      _canvas.AddText(_canvas.Large(), title, {middle.x - TextWidth(_canvas.Large(), title) / 2, area.topLeft.y + 10}, QUEST_COLOR);
      constexpr std::int32_t INSET = 10;
      std::int32_t y = area.topLeft.y + TEXT_BELOW_TOP;
      for (const auto part : std::views::split(TextOf(ABOUT[index]), '/'))
      {
        y =
          AddWrappedText(_canvas, _canvas.Large(), std::string_view(part),
                         {.topLeft = {area.topLeft.x + INSET, y}, .widthPixels = area.size.x - 2 * INSET, .lineHeightPixels = LINE_HEIGHT},
                         TEXT_COLOR) +
          2;
      }
      if (isBelowMouse || isFlown)
      {
        _canvas.AddCorners(area.Middle(), {area.size.x / 2 + 3, area.size.y / 2 + 2}, isFlown ? QUEST_COLOR : TEXT_COLOR);
      }
    }
    const bool isAtWall = StepOf(_state.story) == StoryStep::BreakWall;
    TextId later = m_hasJustChosen ? ChosenLine(ram.flown) : TextId::RepairIsReady;
    later = isAtWall && ram.flown == OwnShip::Wren ? TextId::RepairOnlyHeavy : later;
    TextId action = ram.hasChosen ? TextId::RepairClickShips : TextId::RepairClickOne;
    if (IsHeatStoreNotAboard(_state))
    {
      const bool isStored = IsHeatStoreAtHome(_state);
      later = isStored ? TextId::CourierPutOn : TextId::CourierOnlyWren;
      action = isStored ? TextId::TaskFitHeatStore : action;
    }
    AddEveningBox(_canvas, {.speaker = NameOf(Person::Ines),
                            .face = Person::Ines,
                            .line = std::string(TextOf(ram.hasChosen ? later : TextId::RepairOneMoreBox)),
                            .action = TextOf(action)});
  }

  void WorkshopView::Draw(GameCanvas& _canvas, const BattleSnapshot& _state, const XMINT2& _mousePixel) const
  {
    _canvas.AddPicture(TextureId::FirstEvening, static_cast<std::uint32_t>(ScenePicture::Hangar), {0, 0});
    if (_state.story.secondShip.IsWhole())
    {
      DrawShips(_canvas, _state, _mousePixel);
    }
    else
    {
      DrawList(_canvas, _state);
    }
    if (!_state.story.secondShip.hasChosen)
    {
      _canvas.AddTextRight(_canvas.Small(), TextOf(TextId::RepairFlyOut), {SCREEN_WIDTH - 8, 6}, QUIET_TEXT_COLOR);
    }
  }

} // namespace Game
