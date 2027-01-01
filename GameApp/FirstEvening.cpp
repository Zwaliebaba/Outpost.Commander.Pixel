#include "pch.h"

#include "FirstEvening.h"

#include "Controls.h"
#include "GameTextures.h"
#include "GameTexts.h"
#include "Salvage.h"
#include "StoryTexts.h"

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

    EveningText SaidByInes(TextId _line, TextId _action) noexcept
    {
      return {.speaker = NameOf(Person::Ines), .face = Person::Ines, .line = TextOf(_line), .action = TextOf(_action)};
    }

    /// Fly there, or what to do when the ship has arrived.
    TextId AtHome(const BattleSnapshot& _state, TextId _whenThere) noexcept
    {
      return DistanceTo(_state, DOCK_PLACE) < DOCK_RADIUS_UNITS ? _whenThere : TextId::EveningFlyHome;
    }

    EveningText ArrivalOf(const BattleSnapshot& _state) noexcept
    {
      const float distance = DistanceTo(_state, DOCK_PLACE);
      if (distance > NEAR_UNITS)
      {
        return {
          .speaker = TextOf(TextId::EveningFarshield), .line = TextOf(TextId::EveningOrder), .action = TextOf(TextId::EveningFlyThere)};
      }
      EveningText text =
        SaidByInes(TextId::EveningDark, distance < DOCK_RADIUS_UNITS ? TextId::EveningStartGenerator : TextId::EveningStopInRing);
      text.speaker = TextOf(TextId::EveningInes); // The first time it also says who that is.
      return text;
    }

    EveningText FightOf(const BattleSnapshot& _state, bool _isAttacking, std::string_view _advice) noexcept
    {
      const auto isSeen = [](const Contact& _contact) { return _contact.state == ContactState::Seen; };
      if (std::ranges::none_of(_state.contacts, isSeen))
      {
        return SaidByInes(TextId::EveningComing, TextId::EveningWait);
      }
      EveningText text = SaidByInes(TextId::EveningRaider, _isAttacking ? TextId::EveningKeepNose : TextId::EveningAttack);
      if (_isAttacking && !_advice.empty())
      {
        text.action = _advice;
      }
      return text;
    }

    /// The evening is over, but nothing of the wreck is on board or at home yet.
    bool IsBeforeTheFirstFind(const BattleSnapshot& _state) noexcept
    {
      const auto isUntouched = [](const Find& _find) { return _find.state == FindState::Unknown || _find.state == FindState::Floating; };
      const auto isAround = [](const Contact& _contact)
      { return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed; };
      return StepOf(_state.story) == StoryStep::Open && _state.story.raiderCount == 1 && std::ranges::all_of(_state.finds, isUntouched) &&
             std::ranges::none_of(_state.contacts, isAround) && DistanceTo(_state, WRECK_PLACE) > NEAR_UNITS;
    }

    /// Whether something floats that was on board: a find away from its place in the wreck, or what was in the locker.
    bool HasLeftSomething(const BattleSnapshot& _state) noexcept
    {
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        if (_state.finds[i].state == FindState::Floating && !IsInWreck(_state.finds[i], i))
        {
          return true;
        }
      }
      return !_state.piles.empty();
    }

  } // namespace

  bool IsLedByTheHand(const BattleSnapshot& _state) noexcept
  {
    return HasSalvage(_state.scenario) && (_state.ship.isPod || StepOf(_state.story) < StoryStep::Open || IsBeforeTheFirstFind(_state));
  }

  EveningText EveningOutside(const BattleSnapshot& _state, bool _isAttacking, std::string_view _advice) noexcept
  {
    if (_state.ship.isPod)
    {
      return SaidByInes(HasLeftSomething(_state) ? TextId::EveningPodLeftThings : TextId::EveningPod, TextId::EveningPodSteer);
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
      return SaidByInes(TextId::EveningBreaker, distance < WORK_REACH_UNITS ? TextId::EveningTakeBreaker : TextId::EveningStopBeside);
    }
    case StoryStep::BringBreaker:
      return SaidByInes(TextId::EveningHaveBreaker, AtHome(_state, TextId::EveningPutBreaker));
    case StoryStep::SeeBeds:
      return SaidByInes(TextId::EveningLampsOn, AtHome(_state, TextId::EveningGoInside));
    case StoryStep::FirstRaider:
      return FightOf(_state, _isAttacking, _advice);
    case StoryStep::ComeHome:
      return SaidByInes(TextId::EveningGone, AtHome(_state, TextId::EveningGoInside));
    default:
      return SaidByInes(TextId::EveningNext, TextId::EveningFlyToWreck);
    }
  }

  EveningText EveningInside(const Story& _story, std::size_t _page) noexcept
  {
    if (StepOf(_story) == StoryStep::SeeBeds)
    {
      return SaidByInes(TextId::EveningBeds, TextId::EveningLookOutside);
    }
    return _page == 0 ? SaidByInes(TextId::EveningLog, TextId::EveningGoOn) : SaidByInes(TextId::EveningTaken, TextId::EveningFlyOut);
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
