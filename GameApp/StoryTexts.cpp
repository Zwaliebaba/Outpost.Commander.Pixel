#include "pch.h"

#include "StoryTexts.h"

#include "GameTexts.h"
#include "Salvage.h"
#include "SalvageTexts.h"

#include <array>
#include <ranges>
#include <span>

using namespace DirectX;

namespace Game
{

  namespace
  {

    float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
    }

    bool IsRaiderAround(const BattleSnapshot& _state) noexcept
    {
      const auto isAround = [](const Contact& _contact)
      { return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed; };
      return std::ranges::any_of(_state.contacts, isAround);
    }

    /// Something is left to take, which is what calls a Raider.
    bool IsBaitLeft(const BattleSnapshot& _state) noexcept
    {
      return std::ranges::any_of(FindsOfWreck(_state), [](const Find& _f) { return _f.state <= FindState::Floating; });
    }

    bool HasNoticed(const Contact& _contact) noexcept
    {
      return _contact.state == ContactState::Seen && _contact.noticeFraction >= 1.0F;
    }

    /// What to fly out for, until somebody else on the station has an errand.
    TextId NextOutside(const BattleSnapshot& _state) noexcept
    {
      switch (StepOf(_state.story))
      {
      case StoryStep::Open:
        return IsAnyAtHome(_state) ? TextId::TaskFollowRaider : TextId::TaskBringHome;
      case StoryStep::BreakWall:
        return TextId::TaskBreakWall;
      case StoryStep::FindForty:
        return IsAnyOutside(_state) ? TextId::TaskBringHome : TextId::TaskNothingLeft;
      case StoryStep::FindCourier:
      case StoryStep::ReadLetter:
      case StoryStep::BringCourier:
      case StoryStep::SendCourier:
        return TextId::TaskFindCourier;
      default:
        return TextId::TaskFindWarren;
      }
    }

    /// Suri has the caller, and has not heard anything outside yet.
    bool IsFirstListening(const Story& _story) noexcept
    {
      return StepOf(_story) == StoryStep::WithCaller && _story.IsHeard() && _story.lineCount == 1;
    }

  } // namespace

  std::string_view NameOf(Person _person) noexcept
  {
    return TextsInUse().people[static_cast<std::size_t>(_person)].name;
  }

  std::string_view NameOf(Room _room) noexcept
  {
    return TextsInUse().rooms[static_cast<std::size_t>(_room)];
  }

  std::string_view NameOf(Word _word) noexcept
  {
    return TextsInUse().words[static_cast<std::size_t>(_word)].name;
  }

  std::string_view WorkOf(Person _person) noexcept
  {
    return TextsInUse().people[static_cast<std::size_t>(_person)].work;
  }

  std::string_view AnswerOf(Person _person, Word _word) noexcept
  {
    return TextsInUse().words[static_cast<std::size_t>(_word)].answers[static_cast<std::size_t>(_person)];
  }

  std::string_view GreetingOf(Person _person) noexcept
  {
    return TextsInUse().people[static_cast<std::size_t>(_person)].greeting;
  }

  std::string_view PaidText(Person _person) noexcept
  {
    return TextOf(_person == Person::Marrow ? TextId::PaidMarrow : TextId::PaidInes);
  }

  std::string_view SightOf(Room _room, const Story& _story) noexcept
  {
    switch (_room)
    {
    case Room::Hangar:
      return TextOf(TextId::SightHangar);
    case Room::Quarters:
      return _story.Knows(Word::LightSwitch) ? TextOf(TextId::SightQuarters) : TextOf(TextId::SightQuartersDark);
    case Room::Stores:
      return TextOf(TextId::SightStores);
    case Room::CommandersRooms:
      return TextOf(TextId::SightCommandersRooms);
    default:
      return TextOf(TextId::SightRadioRoom);
    }
  }

  std::string_view WhyShut(Room _room) noexcept
  {
    return _room == Room::RadioRoom ? TextOf(TextId::ShutNoPower) : TextOf(TextId::ShutNeedsCard);
  }

  bool IsAnyOutside(const BattleSnapshot& _state) noexcept
  {
    return std::ranges::any_of(FindsOfWreck(_state),
                               [](const Find& _find) { return _find.state == FindState::Unknown || _find.state == FindState::Floating; });
  }

  bool IsAnyAtHome(const BattleSnapshot& _state) noexcept
  {
    return std::ranges::any_of(_state.finds,
                               [](const Find& _find) { return _find.state == FindState::Stored || _find.state == FindState::Fitted; });
  }

  bool HasOnlyStored(const BattleSnapshot& _state) noexcept
  {
    const auto isIn = [&](FindState _wanted) { return std::ranges::contains(_state.finds, _wanted, &Find::state); };
    return isIn(FindState::Stored) && !isIn(FindState::Fitted);
  }

  bool IsHeatStoreAtHome(const BattleSnapshot& _state) noexcept
  {
    return StepOf(_state.story) == StoryStep::ReadLetter &&
           _state.finds[static_cast<std::size_t>(FindKind::HeatStore)].state == FindState::Stored;
  }

  bool IsHeatStoreNotAboard(const BattleSnapshot& _state) noexcept
  {
    return IsHeatStoreAtHome(_state) || (StepOf(_state.story) == StoryStep::ReadLetter && _state.ship.kind != OwnShip::Wren);
  }

  std::span<const Spoken> ClueOf(Word _thing) noexcept
  {
    constexpr std::array<SceneId, THING_COUNT> CLUES{SceneId::MadeBeds, SceneId::Fire, SceneId::DutyList, SceneId::LightSwitch};
    return static_cast<std::size_t>(_thing) < THING_COUNT ? SpokenIn(CLUES[static_cast<std::size_t>(_thing)]) : std::span<const Spoken>{};
  }

  std::span<const Spoken> SceneOf(StoryStep _step) noexcept
  {
    return SpokenIn(_step == StoryStep::GiveCaller ? SceneId::WithCaller : SceneId::Home);
  }

  std::span<const Spoken> GivingScene(Person _receiver) noexcept
  {
    return SpokenIn(_receiver == Person::Suri ? SceneId::ToSuri : SceneId::ToRenn);
  }

  std::span<const Spoken> UnloadedScene() noexcept
  {
    return SpokenIn(SceneId::Unloaded);
  }

  std::string_view QuestionOf(const Story& _story) noexcept
  {
    switch (StepOf(_story))
    {
    case StoryStep::FindForty:
      return TextOf(TextId::QuestionSoFar);
    case StoryStep::Open:
    case StoryStep::FindWarren:
    case StoryStep::FindWall:
    case StoryStep::BreakWall:
    case StoryStep::TakeKey:
    case StoryStep::BringKey:
    case StoryStep::ReadList:
    case StoryStep::FindCourier:
    case StoryStep::ReadLetter:
    case StoryStep::BringCourier:
    case StoryStep::SendCourier:
    case StoryStep::GiveCaller:
      return TextOf(TextId::QuestionWhereTo);
    case StoryStep::WithCaller:
      return TextOf(TextId::QuestionWhatTheySay);
    default:
      return TextOf(TextId::QuestionWhereAreThey);
    }
  }

  std::string_view QuestionOf(const BattleSnapshot& _state) noexcept
  {
    return QuestionOf(_state.story);
  }

  std::string StationGoal(const BattleSnapshot& _state)
  {
    const Story& story = _state.story;
    const StoryStep step = StepOf(story);
    if (step == StoryStep::GiveCaller)
    {
      return std::string(TextOf(TextId::TaskGiveCaller));
    }
    if (IsHeatStoreAtHome(_state))
    {
      return std::string(TextOf(TextId::TaskFitHeatStore));
    }
    if (step >= StoryStep::Open && step <= StoryStep::FindForty)
    {
      return std::string(TextOf(HasOnlyStored(_state) ? TextId::TaskFit : NextOutside(_state)));
    }
    const bool isFirstEvening = story.lineCount == 1;
    if (isFirstEvening && HasOnlyStored(_state))
    {
      return std::string(TextOf(TextId::TaskFit));
    }
    const auto hasHeardOfCoils = [&](std::size_t _person) { return story.HasAsked(static_cast<Person>(_person), Word::Coils); };
    if (story.Knows(Word::Coils) && std::ranges::none_of(std::views::iota(std::size_t{0}, PERSON_COUNT), hasHeardOfCoils))
    {
      return std::string(TextOf(TextId::TaskAskCoils));
    }
    if (isFirstEvening && story.IsCalling() && !story.IsHeard())
    {
      return std::string(TextOf(TextId::TaskCallRaider));
    }
    return std::string(story.IsHeard() && story.lineCount < LINE_COUNT ? TextOf(TextId::TaskListen) : TextOf(TextId::TaskBringHome));
  }

  std::string_view NoteOf(Word _word) noexcept
  {
    return TextsInUse().words[static_cast<std::size_t>(_word)].note;
  }

  std::string RaiderLine(std::size_t _index, int _speech)
  {
    std::string line;
    for (const HeardWord& word : TextsInUse().raiderLines[_index])
    {
      line += word.speech <= _speech ? word.text : std::string(Neuron::LetterCount(word.text), '~');
      line += word.after;
    }
    return line;
  }

  std::string StoryQuest(const BattleSnapshot& _state)
  {
    if (!HasSalvage(_state.scenario))
    {
      return {};
    }
    const Story& story = _state.story;
    if (story.caller == CallerState::Floating)
    {
      return std::string(TextOf(TextId::QuestSeeWhatIsLeft));
    }
    const bool isRaiderAround = IsRaiderAround(_state);
    if (StepOf(story) == StoryStep::GiveCaller)
    {
      return std::string(TextOf(TextId::QuestCallerHome));
    }
    if (StepOf(story) == StoryStep::Open && isRaiderAround)
    {
      return std::string(TextOf(TextId::QuestFightOrHome));
    }
    if (IsFirstListening(story) && _state.outcome != Outcome::Won)
    {
      if (std::ranges::any_of(_state.contacts, HasNoticed))
      {
        return std::string(TextOf(TextId::QuestItSawYou));
      }
      if (isRaiderAround)
      {
        return std::string(TextOf(TextId::QuestLetSuriListen));
      }
      // Nobody is out there before something is taken.
      return std::string(IsBaitLeft(_state) ? TextOf(TextId::QuestTakeBait) : TextOf(TextId::QuestFindRaider));
    }
    const bool isDone = _state.outcome == Outcome::Won && !IsAnyOutside(_state);
    return std::string(isDone ? TextOf(TextId::QuestQuiet) : std::string_view{});
  }

  std::array<Condition, 4> ListeningConditions(const BattleSnapshot& _state) noexcept
  {
    const bool isClose = _state.hearing >= Hearing::Disturbed;
    const bool isStill = _state.ship.IsStill();
    const bool isCold = _state.ship.Heat() == HeatState::Cold;
    return {{{isClose ? TextOf(TextId::ListeningClose) : TextOf(TextId::ListeningNotClose), isClose},
             {isStill ? TextOf(TextId::ListeningStill) : TextOf(TextId::ListeningNotStill), isStill},
             {isCold ? TextOf(TextId::ListeningCold) : TextOf(TextId::ListeningNotCold), isCold},
             {_state.isSeen ? TextOf(TextId::ListeningSeen) : TextOf(TextId::ListeningUnseen), !_state.isSeen}}};
  }

  bool ShowsListening(const BattleSnapshot& _state) noexcept
  {
    const Story& story = _state.story;
    if (!HasSalvage(_state.scenario) || !IsInRegion(_state) || !IsPlaying(_state) || _state.isDocked || !story.IsHeard() ||
        story.lineCount >= LINE_COUNT || std::ranges::any_of(_state.contacts, HasNoticed))
    {
      return false;
    }
    return _state.hearing >= Hearing::Disturbed || (IsFirstListening(story) && (_state.hearing == Hearing::Far || IsRaiderAround(_state)));
  }

  std::string_view StoryPrompt(const BattleSnapshot& _state) noexcept
  {
    if (!HasSalvage(_state.scenario) || _state.outcome == Outcome::Lost || !IsInRegion(_state))
    {
      return {};
    }
    const XMFLOAT2& ship = _state.ship.flight.position;
    if (_state.story.caller == CallerState::Floating && DistanceBetween(ship, _state.callerPlace) < CALLER_REACH_UNITS)
    {
      return TextOf(TextId::PromptTake);
    }
    if (DistanceBetween(ship, DOCK_PLACE) < DOCK_RADIUS_UNITS)
    {
      return TextOf(TextId::PromptGoInside);
    }
    return {};
  }

  std::string_view StoryCallout(const BattleSnapshot& _state) noexcept
  {
    if (!HasSalvage(_state.scenario))
    {
      return {};
    }
    const Story& story = _state.story;
    const XMFLOAT2& ship = _state.ship.flight.position;
    if (story.caller == CallerState::Floating)
    {
      return TextOf(TextId::CalloutStillTalking);
    }
    if (StepOf(story) == StoryStep::GiveCaller && !IsRaiderAround(_state))
    {
      return TextOf(TextId::CalloutGoHome);
    }
    const auto isAlone = [&](const Contact& _contact)
    {
      return (_contact.state == ContactState::Seen || _contact.state == ContactState::Trace) && _contact.noticeFraction <= 0.0F &&
             DistanceBetween(_contact.position, ship) < CALL_REACH_UNITS;
    };
    if (std::ranges::any_of(_state.contacts, isAlone))
    {
      if (story.IsCalling() && _state.callSeconds <= 0.0F)
      {
        return TextOf(TextId::CalloutCallIt);
      }
    }
    const std::array<std::string_view, 4> hearings{std::string_view{}, TextOf(TextId::CalloutHearsFar), TextOf(TextId::CalloutHearsNear),
                                                   TextOf(TextId::CalloutWriting)};
    return hearings[static_cast<std::size_t>(_state.hearing)];
  }

} // namespace Game
