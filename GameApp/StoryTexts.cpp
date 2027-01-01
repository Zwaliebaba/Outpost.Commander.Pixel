#include "pch.h"

#include "StoryTexts.h"

#include "GameTexts.h"
#include "Salvage.h"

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
      return std::ranges::any_of(_state.finds, [](const Find& _f) { return _f.state <= FindState::Floating; });
    }

    bool HasNoticed(const Contact& _contact) noexcept
    {
      return _contact.state == ContactState::Seen && _contact.noticeFraction >= 1.0F;
    }

    /// Suri has the caller, and has not heard anything outside yet.
    bool IsFirstListening(const Story& _story) noexcept
    {
      return StepOf(_story) == StoryStep::Open && _story.IsHeard() && _story.lineCount == 1;
    }

    std::string ClueText(TextId _id, const Story& _story)
    {
      return Neuron::FillText(TextOf(_id), {{"done", std::to_string(ClueCount(_story))}, {"all", std::to_string(THING_COUNT)}});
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

  bool HasOnlyStored(const BattleSnapshot& _state) noexcept
  {
    const auto isIn = [&](FindState _wanted) { return std::ranges::contains(_state.finds, _wanted, &Find::state); };
    return isIn(FindState::Stored) && !isIn(FindState::Fitted);
  }

  std::span<const Spoken> ClueOf(Word _thing) noexcept
  {
    constexpr std::array<SceneId, THING_COUNT> CLUES{SceneId::MadeBeds, SceneId::Fire, SceneId::DutyList, SceneId::LightSwitch};
    return static_cast<std::size_t>(_thing) < THING_COUNT ? SpokenIn(CLUES[static_cast<std::size_t>(_thing)]) : std::span<const Spoken>{};
  }

  std::span<const Spoken> SceneOf(StoryStep _step) noexcept
  {
    switch (_step)
    {
    case StoryStep::Arrive:
    case StoryStep::FindBreaker:
      return SpokenIn(SceneId::RedLight);
    case StoryStep::BringBreaker:
      return SpokenIn(SceneId::WithBreaker);
    case StoryStep::LookAround:
      return SpokenIn(SceneId::LampsOn);
    case StoryStep::FirstRaider:
      return SpokenIn(SceneId::BeforeTheRaider);
    case StoryStep::MoreRaiders:
      return SpokenIn(SceneId::AfterFirstRaider);
    case StoryStep::GiveCaller:
      return SpokenIn(SceneId::WithCaller);
    default:
      return SpokenIn(SceneId::Home);
    }
  }

  std::span<const Spoken> SceneOf(const Story& _story) noexcept
  {
    const StoryStep step = StepOf(_story);
    return step == StoryStep::MoreRaiders && _story.raiderCount > 1 ? SpokenIn(SceneId::AfterSecondRaider) : SceneOf(step);
  }

  std::span<const Spoken> RepairScene() noexcept
  {
    return SpokenIn(SceneId::Repair);
  }

  std::span<const Spoken> ConclusionScene() noexcept
  {
    return SpokenIn(SceneId::Conclusion);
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
    case StoryStep::FirstRaider:
    case StoryStep::MoreRaiders:
    case StoryStep::GiveCaller:
      return TextOf(TextId::QuestionWhereTo);
    case StoryStep::Open:
      return TextOf(TextId::QuestionWhatTheySay);
    default:
      return TextOf(TextId::QuestionWhereAreThey);
    }
  }

  std::string StationGoal(const BattleSnapshot& _state)
  {
    const Story& story = _state.story;
    switch (StepOf(story))
    {
    case StoryStep::Arrive:
    case StoryStep::FindBreaker:
      return std::string(TextOf(TextId::TaskFetchBreaker));
    case StoryStep::BringBreaker:
      return std::string(TextOf(TextId::TaskPutBreaker));
    case StoryStep::LookAround:
      return ClueText(TextId::TaskLookAround, story);
    case StoryStep::FirstRaider:
    {
      // Whoever got away from the Raider has the finds, and still needs what the Raider leaves.
      const bool isSomethingHome = HasOnlyStored(_state) || std::ranges::contains(_state.finds, FindState::Fitted, &Find::state);
      return std::string(isSomethingHome && IsRaiderAround(_state) ? TextOf(TextId::TaskDestroyRaider) : TextOf(TextId::TaskFetchFind));
    }
    case StoryStep::MoreRaiders:
      if (HasOnlyStored(_state))
      {
        return std::string(TextOf(TextId::TaskFit));
      }
      return Neuron::FillText(TextOf(TextId::TaskMoreRaiders),
                              {{"done", std::to_string(story.raiderCount)}, {"all", std::to_string(RAIDERS_BEFORE_CALLER)}});
    case StoryStep::GiveCaller:
      return std::string(TextOf(TextId::TaskGiveCaller));
    default:
      break;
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
    constexpr float NEAR_UNITS = 200.0F;
    if (!HasSalvage(_state.scenario))
    {
      return {};
    }
    const Story& story = _state.story;
    const StoryStep step = StepOf(story);
    if (step == StoryStep::Arrive)
    {
      return std::string(DistanceBetween(_state.ship.flight.position, PlaceFromShip(_state, DOCK_PLACE)) < NEAR_UNITS
                           ? TextOf(TextId::QuestStartGenerator)
                           : TextOf(TextId::QuestFlyToOutpost));
    }
    if (story.caller == CallerState::Floating)
    {
      return std::string(TextOf(TextId::QuestSeeWhatIsLeft));
    }
    const bool isRaiderAround = IsRaiderAround(_state);
    switch (step)
    {
    case StoryStep::FindBreaker:
      return std::string(TextOf(TextId::QuestTakeBreaker));
    case StoryStep::BringBreaker:
      return std::string(TextOf(TextId::QuestBreakerHome));
    case StoryStep::LookAround:
      if (story.caller == CallerState::Nowhere)
      {
        return ClueText(TextId::QuestLookAround, story);
      }
      return std::string(TextOf(TextId::QuestCallerHome));
    case StoryStep::GiveCaller:
      return std::string(TextOf(TextId::QuestCallerHome));
    case StoryStep::FirstRaider:
      if (isRaiderAround)
      {
        return std::string(TextOf(TextId::QuestFightOrHome));
      }
      if (_state.ship.holdCount == 0 && IsBaitLeft(_state))
      {
        return std::string(TextOf(TextId::QuestFetchSomething));
      }
      break;
    case StoryStep::MoreRaiders:
      if (isRaiderAround)
      {
        return std::string(TextOf(TextId::QuestFightOrHome));
      }
      if (_state.ship.holdCount == 0 && IsBaitLeft(_state) && _state.outcome != Outcome::Won)
      {
        return std::string(TextOf(TextId::QuestTakeBait));
      }
      break;
    default:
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
      break;
    }
    return std::string(_state.outcome == Outcome::Won ? TextOf(TextId::QuestQuiet) : std::string_view{});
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
      return "Hold F: take it";
    }
    if (_state.story.power == Power::Emergency && DistanceBetween(ship, BREAKER_PLACE) < WORK_REACH_UNITS)
    {
      return TextOf(TextId::PromptTakeBreaker);
    }
    if (DistanceBetween(ship, DOCK_PLACE) < DOCK_RADIUS_UNITS)
    {
      return _state.story.power == Power::Dark ? TextOf(TextId::PromptStartGenerator) : TextOf(TextId::PromptGoInside);
    }
    return {};
  }

  std::string_view StoryCallout(const BattleSnapshot& _state) noexcept
  {
    constexpr float NEAR_UNITS = 200.0F;
    if (!HasSalvage(_state.scenario))
    {
      return {};
    }
    const Story& story = _state.story;
    const XMFLOAT2& ship = _state.ship.flight.position;
    if (story.power == Power::Dark)
    {
      const float distance = DistanceBetween(ship, PlaceFromShip(_state, DOCK_PLACE));
      return distance < DOCK_RADIUS_UNITS ? TextOf(TextId::CalloutGeneratorHere)
             : distance < NEAR_UNITS      ? TextOf(TextId::CalloutGeneratorNear)
                                          : TextOf(TextId::CalloutNoAnswer);
    }
    if (story.caller == CallerState::Floating)
    {
      return TextOf(TextId::CalloutStillTalking);
    }
    if (StepOf(story) == StoryStep::MoreRaiders && !_state.piles.empty() && !IsRaiderAround(_state))
    {
      return TextOf(TextId::CalloutWhisper);
    }
    if (StepOf(story) == StoryStep::GiveCaller && !IsRaiderAround(_state))
    {
      return TextOf(TextId::CalloutGoHome);
    }
    if (StepOf(story) == StoryStep::LookAround && DistanceBetween(ship, PlaceFromShip(_state, DOCK_PLACE)) < NEAR_UNITS)
    {
      return TextOf(TextId::CalloutLookAround);
    }
    if (story.power == Power::Emergency)
    {
      return DistanceBetween(ship, PlaceFromShip(_state, BREAKER_PLACE)) < NEAR_UNITS ? TextOf(TextId::CalloutBreakerNear)
                                                                                      : TextOf(TextId::CalloutWreckOfOurs);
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
