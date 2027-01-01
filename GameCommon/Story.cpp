#include "pch.h"

#include "Story.h"

namespace Game
{

  namespace
  {

    constexpr std::uint8_t BitOf(Word _word) noexcept
    {
      return static_cast<std::uint8_t>(1U << static_cast<unsigned>(_word));
    }

  } // namespace

  bool Story::Knows(Word _word) const noexcept
  {
    return (words & BitOf(_word)) != 0;
  }

  void Story::Learn(Word _word) noexcept
  {
    words = static_cast<std::uint8_t>(words | BitOf(_word));
  }

  bool Story::HasAsked(Person _person, Word _word) const noexcept
  {
    return (asked[static_cast<std::size_t>(_person)] & BitOf(_word)) != 0;
  }

  void Story::Ask(Person _person, Word _word) noexcept
  {
    std::uint8_t& bits = asked[static_cast<std::size_t>(_person)];
    bits = static_cast<std::uint8_t>(bits | BitOf(_word));
  }

  bool Story::IsGiven() const noexcept
  {
    return caller == CallerState::WithSuri || caller == CallerState::WithRenn;
  }

  bool Story::IsHeard() const noexcept
  {
    return caller == CallerState::WithSuri || (isCallerShared && IsGiven());
  }

  bool Story::IsCalling() const noexcept
  {
    return caller == CallerState::WithRenn || (isCallerShared && IsGiven());
  }

  std::size_t ClueCount(const Story& _story) noexcept
  {
    std::size_t count = 0;
    for (std::size_t i = 0; i < THING_COUNT; ++i)
    {
      count += _story.Knows(static_cast<Word>(i)) ? 1 : 0;
    }
    return count;
  }

  StoryStep StepOf(const Story& _story) noexcept
  {
    // The light comes first, also for a story from before the breaker, when the caller could be given away in the dark.
    switch (_story.power)
    {
    case Power::Dark:
      return StoryStep::Arrive;
    case Power::Emergency:
      return StoryStep::FindBreaker;
    case Power::BreakerAboard:
      return StoryStep::BringBreaker;
    default:
      break;
    }
    if (_story.IsGiven())
    {
      return StoryStep::Open;
    }
    if (ClueCount(_story) < THING_COUNT)
    {
      return StoryStep::LookAround;
    }
    if (_story.caller == CallerState::Aboard)
    {
      return StoryStep::GiveCaller;
    }
    return _story.raiderCount == 0 ? StoryStep::FirstRaider : StoryStep::MoreRaiders;
  }

  Parts WantOf(const Story& _story, Person _person) noexcept
  {
    // Both want coils, and a round has only enough for one of them. Nobody can be served after the first Raider.
    constexpr Parts FOR_THE_STILL{{2, 1, 0}};
    constexpr Parts FOR_THE_LINE{{2, 0, 1}};
    if (_story.power != Power::Full || !_story.HasAsked(_person, Word::Coils))
    {
      return {};
    }
    if (_person == Person::Marrow && !_story.Knows(Word::Still))
    {
      return FOR_THE_STILL;
    }
    return _person == Person::Ines && _story.IsGiven() && !_story.isCallerShared ? FOR_THE_LINE : Parts{};
  }

  int RaiderSpeech(const Story& _story) noexcept
  {
    constexpr int POINTS_PER_LINE = 2;
    return std::max(0, _story.lineCount - 1) * POINTS_PER_LINE; // The first one is only noise.
  }

  bool IsShut(Room _room) noexcept
  {
    return _room != Room::Hangar && _room != Room::Quarters;
  }

  bool IsLit(Room _room, Power _power) noexcept
  {
    return _power == Power::Full || (_power != Power::Dark && _room == Room::Hangar);
  }

  Room RoomOf(Word _thing) noexcept
  {
    return _thing == Word::Fire ? Room::Hangar : Room::Quarters;
  }

  bool IsPossible(const Story& _story) noexcept
  {
    const bool isGiven = _story.IsGiven();
    const bool hasTaken = isGiven || _story.caller == CallerState::Aboard;
    const bool isAskedKnown =
      std::ranges::all_of(_story.asked, [&](std::uint8_t _bits) { return (_bits & ~static_cast<unsigned>(_story.words)) == 0; });
    bool isSeenInLight = true;
    for (std::size_t i = 0; i < THING_COUNT; ++i)
    {
      const auto thing = static_cast<Word>(i);
      isSeenInLight = isSeenInLight && (!_story.Knows(thing) || IsLit(RoomOf(thing), _story.power));
    }
    return _story.power <= Power::Full && isSeenInLight && isAskedKnown && _story.lineCount <= LINE_COUNT &&
           _story.caller <= CallerState::WithRenn && (_story.power != Power::Dark || (_story.asked == Story{}.asked && !isGiven)) &&
           _story.raiderCount <= RAIDERS_BEFORE_CALLER && (!hasTaken || _story.raiderCount == RAIDERS_BEFORE_CALLER) &&
           hasTaken == _story.Knows(Word::Caller) && isGiven == _story.Knows(Word::FirstLine) && isGiven == (_story.lineCount > 0) &&
           (_story.lineCount <= 1 || _story.IsHeard()) &&
           (!_story.isCallerShared || (isGiven && _story.power == Power::Full && _story.HasAsked(Person::Ines, Word::Coils))) &&
           (!_story.Knows(Word::Still) || (_story.power == Power::Full && _story.HasAsked(Person::Marrow, Word::Coils)));
  }

} // namespace Game
