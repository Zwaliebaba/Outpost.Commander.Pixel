#include "pch.h"

#include "FirstEvening.h"

#include "AbilityTexts.h"
#include "Controls.h"
#include "GameTextures.h"
#include "GameTexts.h"
#include "Salvage.h"
#include "SalvageTexts.h"
#include "StoryTexts.h"

#include <ranges>
#include <utility>

using namespace DirectX;
using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr float NEAR_UNITS = 200.0F;

    float DistanceTo(const BattleSnapshot& _state, const XMFLOAT2& _place) noexcept
    {
      const XMFLOAT2 there = PlaceFromShip(_state, _place);
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&there), XMLoadFloat2(&_state.ship.flight.position))));
    }

    EveningText SaidByInes(std::string_view _line, TextId _action)
    {
      return {.speaker = NameOf(Person::Ines), .face = Person::Ines, .line = std::string(_line), .action = TextOf(_action)};
    }
    EveningText SaidByInes(TextId _line, TextId _action)
    {
      return SaidByInes(TextOf(_line), _action);
    }

    /// A line with what is left of the shield now, and with one more thing in the hold.
    std::string WithShield(TextId _line, int _holdCount)
    {
      const auto percent = [](int _count) { return std::format("{:.0f}", ShieldLeft(_count) * 100.0F); };
      return FillText(TextOf(_line), {{"now", percent(_holdCount)}, {"then", percent(std::min<int>(_holdCount + 1, HOLD_SIZE))}});
    }

    /// Keep the spoken line, and make its action reflect whether the crew can work.
    EveningText WorkingHere(const BattleSnapshot& _state, EveningText _text)
    {
      _text.action = WorkAdvice(_state, _text.action);
      return _text;
    }

    /// Fly there, or what to do when the ship has arrived.
    EveningText AtHome(const BattleSnapshot& _state, TextId _line, TextId _whenThere)
    {
      return DistanceTo(_state, DOCK_PLACE) < DOCK_RADIUS_UNITS ? WorkingHere(_state, SaidByInes(_line, _whenThere))
                                                                : SaidByInes(_line, TextId::EveningFlyHome);
    }

    EveningText ArrivalOf(const BattleSnapshot& _state)
    {
      const float distance = DistanceTo(_state, DOCK_PLACE);
      if (distance > NEAR_UNITS)
      {
        return {.speaker = TextOf(TextId::EveningFarshield),
                .line = std::string(TextOf(TextId::EveningOrder)),
                .action = TextOf(TextId::EveningFlyThere)};
      }
      EveningText text =
        SaidByInes(TextId::EveningDark, distance < DOCK_RADIUS_UNITS ? TextId::EveningStartGenerator : TextId::EveningStopInRing);
      text.speaker = TextOf(TextId::EveningInes); // The first time it also says who that is.
      return distance < DOCK_RADIUS_UNITS ? WorkingHere(_state, std::move(text)) : text;
    }

    bool IsSeen(const Contact& _contact) noexcept
    {
      return _contact.state == ContactState::Seen;
    }

    bool IsAround(const Contact& _contact) noexcept
    {
      return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed;
    }

    /// One Raider, one thing to do about it. What cannot wait comes first.
    EveningText FightOf(const BattleSnapshot& _state, const EveningFight& _fight, const EveningText& _otherwise)
    {
      if (!_state.marks.empty())
      {
        return SaidByInes(TextId::EveningCharge, TextId::EveningBurst);
      }
      bool isJamWaiting = false;
      for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
      {
        const Contact& contact = _state.contacts[i];
        const bool isPreparing = IsSeen(contact) && contact.castFraction > 0.0F;
        if (isPreparing && _state.ship.abilities.jamSeconds <= 0.0F && CanUse(Ability::Jam, _state, i))
        {
          return SaidByInes(TextId::EveningAims, TextId::EveningJam);
        }
        isJamWaiting = isJamWaiting || (isPreparing && _state.ship.abilities.jamSeconds > 0.0F);
      }
      if (!_fight.isAttacking)
      {
        return _otherwise;
      }
      const bool isOpen = _fight.targetIndex < RAIDER_COUNT && _state.contacts[_fight.targetIndex].isOpen;
      const TextId waiting = isJamWaiting ? TextId::EveningJamWaits : TextId::EveningWatch;
      EveningText text = SaidByInes(isOpen ? TextId::EveningIsOpen : waiting, TextId::EveningKeepNose);
      if (!_fight.advice.empty())
      {
        text.action = _fight.advice;
        return text;
      }
      constexpr float HOT = 0.85F;
      if (IsKnown(Ability::Vent, _state) && _state.ship.HeatFraction() > HOT && WaitSeconds(_state.ship, Ability::Vent) <= 0.0F)
      {
        return SaidByInes(TextId::EveningHot, TextId::EveningVent);
      }
      if (IsKnown(Ability::Lance, _state) && IsMomentFor(Ability::Lance, _state, _fight.targetIndex) &&
          CanUse(Ability::Lance, _state, _fight.targetIndex))
      {
        return SaidByInes(TextId::EveningAimed, TextId::EveningLance);
      }
      return text;
    }

    EveningText FirstFightOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      if (std::ranges::none_of(_state.contacts, IsSeen))
      {
        return SaidByInes(TextId::EveningComing, TextId::EveningWait);
      }
      return FightOf(_state, _fight, SaidByInes(TextId::EveningRaider, TextId::EveningAttack));
    }

    /// The evening is over, but nothing of the wreck is at home yet.
    bool IsFirstTrip(const BattleSnapshot& _state) noexcept
    {
      const auto isHome = [](const Find& _find) { return _find.state == FindState::Stored || _find.state == FindState::Fitted; };
      return StepOf(_state.story) == StoryStep::Open && std::ranges::none_of(_state.finds, isHome);
    }

    /// A find that floats away from its place in the wreck, where a ship was lost or where it was dropped.
    std::optional<XMFLOAT2> PlaceOfLost(const BattleSnapshot& _state) noexcept
    {
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        if (_state.finds[i].state == FindState::Floating && !IsInWreck(_state.finds[i], i))
        {
          return _state.finds[i].position;
        }
      }
      return std::nullopt;
    }

    /// The first time out with the hold: one thing to take, what it costs, and then home.
    EveningText TripOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      const int holdCount = _state.ship.holdCount;
      const bool isNearHome = DistanceTo(_state, DOCK_PLACE) < NEAR_UNITS;
      const auto raider = std::ranges::find_if(_state.contacts, IsSeen);
      if (raider != _state.contacts.end() && !isNearHome)
      {
        constexpr int FAR_ABOVE = 3; // Levels.
        const bool isFarAbove = raider->level >= _state.ship.progress.level + FAR_ABOVE;
        const TextId meets = holdCount > 0 ? TextId::EveningTripRaider : TextId::EveningRaider;
        return FightOf(_state, _fight,
                       isFarAbove ? SaidByInes(TextId::EveningFarAbove, TextId::EveningFlyHome)
                                  : SaidByInes(meets, holdCount > 0 ? TextId::EveningAttackOrHome : TextId::EveningAttack));
      }
      if (holdCount > 0 && isNearHome)
      {
        const bool isInRing = DistanceTo(_state, DOCK_PLACE) < DOCK_RADIUS_UNITS;
        EveningText text =
          SaidByInes(WithShield(TextId::EveningCarrying, holdCount), isInRing ? TextId::EveningUnload : TextId::EveningStopInRing);
        return isInRing ? WorkingHere(_state, std::move(text)) : text;
      }
      if (holdCount < HOLD_SIZE && FindToExplain(_state).has_value() && FindInReach(_state.ship.flight, _state.finds) < FIND_COUNT)
      {
        return WorkingHere(_state, holdCount == 0 ? SaidByInes(TextId::EveningTakeFirst, TextId::EveningTake)
                                                  : SaidByInes(WithShield(TextId::EveningTakeMore, holdCount), TextId::EveningTakeOrHome));
      }
      if (holdCount > 0)
      {
        const bool isHeard = std::ranges::any_of(_state.contacts, IsAround);
        return SaidByInes(WithShield(isHeard ? TextId::EveningHeard : TextId::EveningCarrying, holdCount), TextId::EveningFlyHome);
      }
      if (PlaceOfLost(_state).has_value())
      {
        return SaidByInes(TextId::EveningLost, TextId::EveningFlyToLost);
      }
      return DistanceTo(_state, WRECK_PLACE) < NEAR_UNITS ? SaidByInes(TextId::EveningSixThings, TextId::EveningStopBesideOne)
                                                          : SaidByInes(TextId::EveningNext, TextId::EveningFlyToWreck);
    }

  } // namespace

  bool IsLedByTheHand(const BattleSnapshot& _state) noexcept
  {
    return HasSalvage(_state.scenario) && (_state.ship.isPod || StepOf(_state.story) < StoryStep::Open || IsFirstTrip(_state));
  }

  EveningText EveningOutside(const BattleSnapshot& _state, const EveningFight& _fight)
  {
    if (_state.ship.isPod)
    {
      return SaidByInes(PlaceOfLost(_state).has_value() || !_state.piles.empty() ? TextId::EveningPodLeftThings : TextId::EveningPod,
                        TextId::EveningPodSteer);
    }
    switch (StepOf(_state.story))
    {
    case StoryStep::Arrive:
      return ArrivalOf(_state);
    case StoryStep::FindBreaker:
    {
      const float distance = DistanceTo(_state, BREAKER_PLACE);
      if (distance > NEAR_UNITS)
      {
        return SaidByInes(TextId::EveningRed, TextId::EveningFlyToWreck);
      }
      return distance < WORK_REACH_UNITS ? WorkingHere(_state, SaidByInes(TextId::EveningBreaker, TextId::EveningTakeBreaker))
                                         : SaidByInes(TextId::EveningBreaker, TextId::EveningStopBeside);
    }
    case StoryStep::BringBreaker:
      return AtHome(_state, TextId::EveningHaveBreaker, TextId::EveningPutBreaker);
    case StoryStep::SeeBeds:
      return AtHome(_state, TextId::EveningLampsOn, TextId::EveningGoInside);
    case StoryStep::FirstRaider:
      return FirstFightOf(_state, _fight);
    case StoryStep::ComeHome:
      return AtHome(_state, TextId::EveningGone, TextId::EveningGoInside);
    default:
      return TripOf(_state, _fight);
    }
  }

  EveningText EveningVictory()
  {
    EveningText text = SaidByInes(TextId::EveningWon, TextId::EveningGoInside);
    text.action = {};
    return text;
  }

  EveningPage FirstPageOf(const Story& _story) noexcept
  {
    return StepOf(_story) == StoryStep::SeeBeds ? EveningPage::Silence : EveningPage::Look;
  }

  ScreenArea AreaToRead(const Story& _story) noexcept
  {
    // In the pictures that whole_screens in Tools/BakeRooms.py makes.
    return StepOf(_story) == StoryStep::SeeBeds ? ScreenArea{{8, 132}, {62, 108}} : ScreenArea{{258, 234}, {94, 22}};
  }

  std::optional<EveningText> EveningInside(const Story& _story, EveningPage _page)
  {
    const bool isAtBeds = StepOf(_story) == StoryStep::SeeBeds;
    switch (_page)
    {
    case EveningPage::Look:
      return isAtBeds ? SaidByInes(TextId::EveningHello, TextId::EveningReadList) : SaidByInes(TextId::EveningDesk, TextId::EveningReadLog);
    case EveningPage::Talk:
      return isAtBeds ? SaidByInes(TextId::EveningBeds, TextId::EveningLookOutside)
                      : SaidByInes(TextId::EveningTaken, TextId::EveningFlyOut);
    default:
      return std::nullopt;
    }
  }

  void AddPaper(GameCanvas& _canvas, const Story& _story)
  {
    constexpr ScreenArea PAPER{{(SCREEN_WIDTH - 340) / 2, 62}, {340, 236}};
    constexpr Tint PAPER_COLOR{232, 224, 196, 255};
    constexpr Tint RULE_COLOR{206, 196, 166, 255};
    constexpr Tint INK_COLOR{34, 36, 64, 255};
    constexpr Tint BEHIND{0, 0, 0, 150};
    constexpr std::int32_t INSET = 26;
    constexpr std::int32_t LINE_HEIGHT = 18;
    _canvas.AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, BEHIND);
    _canvas.AddBar({PAPER.topLeft.x + 4, PAPER.topLeft.y + 4}, PAPER.size.x, PAPER.size.y, BEHIND);
    AddPanel(_canvas, PAPER, {.fill = PAPER_COLOR, .frame = RULE_COLOR});
    for (std::int32_t y = PAPER.topLeft.y + INSET + 12; y < PAPER.Bottom() - 8; y += LINE_HEIGHT)
    {
      _canvas.AddBar({PAPER.topLeft.x + INSET - 8, y}, PAPER.size.x - 2 * (INSET - 8), 1, RULE_COLOR);
    }
    const XMINT2 first{PAPER.topLeft.x + INSET, PAPER.topLeft.y + INSET};
    if (StepOf(_story) == StoryStep::SeeBeds)
    {
      constexpr std::int32_t COLUMN_WIDTH = 74;
      constexpr std::int32_t ROWS = 10;
      _canvas.AddInk(_canvas.Large(), TextOf(TextId::EveningListTitle), {first.x, first.y - 14}, INK_COLOR);
      std::int32_t index = 0;
      for (const auto name : std::views::split(TextOf(TextId::EveningListNames), '/'))
      {
        _canvas.AddInk(_canvas.Large(), std::string_view(name),
                       {first.x + index / ROWS * COLUMN_WIDTH, first.y + 1 + index % ROWS * LINE_HEIGHT}, INK_COLOR);
        ++index;
      }
      _canvas.AddInk(_canvas.Large(), TextOf(TextId::EveningListNote), {first.x, first.y + 1 + ROWS * LINE_HEIGHT}, INK_COLOR);
    }
    else
    {
      XMINT2 place{first.x, first.y + 1};
      for (const auto line : std::views::split(TextOf(TextId::EveningHalden), '/'))
      {
        _canvas.AddInk(_canvas.Large(), std::string_view(line), place, INK_COLOR);
        place.y += LINE_HEIGHT;
      }
    }
    _canvas.AddTextCentered(_canvas.Large(), TextOf(TextId::EveningPutBack), PAPER.Bottom() + 12, QUEST_COLOR);
  }

  std::optional<EveningGoal> EveningGoalOf(const BattleSnapshot& _state) noexcept
  {
    if (_state.ship.isPod)
    {
      return std::nullopt; // It finds the way by itself.
    }
    const EveningGoal outpost{.place = PlaceFromShip(_state, DOCK_PLACE), .name = TextOf(TextId::PlaceOutpost), .isHome = true};
    switch (StepOf(_state.story))
    {
    case StoryStep::FindBreaker:
    {
      const bool isNear = DistanceTo(_state, BREAKER_PLACE) < NEAR_UNITS;
      return EveningGoal{.place = PlaceFromShip(_state, BREAKER_PLACE), .name = TextOf(isNear ? TextId::PlaceBreaker : TextId::PlaceWreck)};
    }
    case StoryStep::FirstRaider:
      return std::nullopt;
    case StoryStep::Open:
      if (_state.ship.holdCount > 0)
      {
        return outpost;
      }
      if (const std::optional<XMFLOAT2> lost = PlaceOfLost(_state); lost.has_value())
      {
        return EveningGoal{.place = PlaceFromShip(_state, *lost), .name = TextOf(TextId::PlaceLeftBehind)};
      }
      if (const std::optional<FindKind> close = FindToExplain(_state); close.has_value())
      {
        // Which one of the six it is about.
        return EveningGoal{.place = PlaceFromShip(_state, _state.finds[static_cast<std::size_t>(*close)].position),
                           .name = TextOf(*close).name};
      }
      return EveningGoal{.place = PlaceFromShip(_state, WRECK_PLACE), .name = TextOf(TextId::PlaceWreck)};
    default:
      return outpost;
    }
  }

  void AddEveningBox(GameCanvas& _canvas, const EveningText& _text)
  {
    constexpr std::int32_t PORTRAIT_PIXELS = 48;
    constexpr std::int32_t MARGIN = 8;
    constexpr std::int32_t LINE_HEIGHT = 12;
    constexpr Tint FILL{18, 22, 42, 255};
    const XMINT2& corner = EVENING_BOX.topLeft;
    AddPanel(_canvas, EVENING_BOX, {.fill = FILL, .frame = QUEST_COLOR});
    std::int32_t left = corner.x + MARGIN;
    if (_text.face.has_value())
    {
      _canvas.AddPart(TextureId::CrewPortraits, 0,
                      {static_cast<std::int32_t>(*_text.face) * PORTRAIT_PIXELS, 0, PORTRAIT_PIXELS, PORTRAIT_PIXELS},
                      {corner.x + 5, corner.y + 5});
      left = corner.x + EVENING_BOX.size.x - MARGIN - EVENING_TEXT_WIDTH;
    }
    _canvas.AddText(_canvas.Small(), _text.speaker, {left, corner.y + 5}, QUIET_TEXT_COLOR);
    AddWrappedText(_canvas, _canvas.Large(), _text.line,
                   {.topLeft = {left, corner.y + 15}, .widthPixels = EVENING_TEXT_WIDTH, .lineHeightPixels = LINE_HEIGHT}, TEXT_COLOR);
    _canvas.AddText(_canvas.Large(), _text.action, {left, corner.y + 43}, QUEST_COLOR);
  }

} // namespace Game
