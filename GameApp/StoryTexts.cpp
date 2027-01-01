#include "pch.h"

#include "StoryTexts.h"

#include "Salvage.h"

#include <array>
#include <span>

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVector2Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

namespace
{

float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
}

/// A word of a Raider, with what stands behind it, and how much Raider speech it takes to make it out.
struct HeardWord
{
  std::string_view text;
  std::string_view after;
  int speech;
};

// Each of them teaches one word, and that word is in it. The first line is the last one that anybody can read as a whole.
constexpr std::array<HeardWord, 5> LINE_1{
  {{"The", " ", 20}, {"prisoners", " ", 30}, {"are", " ", 10}, {"still", " ", 20}, {"here", ".", 30}}};
constexpr std::array<HeardWord, 6> LINE_2{
  {{"We", " ", 2}, {"count", " ", 40}, {"the", " ", 20}, {"stars", " ", 30}, {"and", " ", 20}, {"wait", ".", 30}}};
constexpr std::array<HeardWord, 6> LINE_3{
  {{"No", " ", 4}, {"lights", ". ", 40}, {"No", " ", 4}, {"voices", ". ", 40}, {"We", " ", 2}, {"wait", ".", 30}}};
constexpr std::array<HeardWord, 6> LINE_4{
  {{"One", " ", 20}, {"small", " ", 30}, {"ship", ". ", 6}, {"No", " ", 4}, {"other", " ", 30}, {"ship", ".", 6}}};
constexpr std::array<HeardWord, 6> LINE_5{
  {{"The", " ", 20}, {"rocks", " ", 40}, {"are", " ", 10}, {"cold", ". ", 8}, {"We", " ", 2}, {"wait", ".", 30}}};
constexpr std::array<HeardWord, 6> LINE_6{
  {{"We", " ", 2}, {"are", " ", 10}, {"far", " ", 30}, {"from", " ", 20}, {"the", " ", 20}, {"others", ".", 40}}};
constexpr std::array<std::span<const HeardWord>, LINE_COUNT> LINES{LINE_1, LINE_2, LINE_3, LINE_4, LINE_5, LINE_6};

} // namespace

std::string_view NameOf(Person _person) noexcept
{
  constexpr std::array<std::string_view, PERSON_COUNT> NAMES{"Ines", "Renn", "Suri", "Marrow"};
  return NAMES[static_cast<std::size_t>(_person)];
}

std::string_view NameOf(Room _room) noexcept
{
  constexpr std::array<std::string_view, ROOM_COUNT> NAMES{"Hangar", "Quarters", "Stores", "Halden's rooms", "Radio room"};
  return NAMES[static_cast<std::size_t>(_room)];
}

std::string_view NameOf(Word _word) noexcept
{
  constexpr std::array<std::string_view, WORD_COUNT> NAMES{"The made beds", "The fire",       "The duty list", "The light switch",
                                                           "The caller",    "The first line", "The coils",     "The still"};
  return NAMES[static_cast<std::size_t>(_word)];
}

std::string_view WorkOf(Person _person) noexcept
{
  constexpr std::array<std::string_view, PERSON_COUNT> WORK{"Engineer", "Gunner", "Scanner", "Cargo"};
  return WORK[static_cast<std::size_t>(_person)];
}

std::string_view AnswerOf(Person _person, Word _word) noexcept
{
  using Answers = std::array<std::string_view, PERSON_COUNT>; // In the order of Person.
  static constexpr std::array<Answers, WORD_COUNT> ANSWERS{{
    {"Nobody ran, Commander. People who run leave a mess.", "Then somebody gave them time.",
     "Forty beds and not one crease. I keep listening for somebody who breathes.", "I wouldn't know. Never been here."},
    {"It began in here, on this side of the doors. And the doors were not forced. I don't like that.",
     "A fight leaves holes in the walls. I count none. So this was no fight.",
     "Fire is loud. Somebody must have shouted. I would have heard it, had there been anybody to tell me.",
     "Fires happen. Mind the third step there, it is loose."},
    {"They filled in the next day as well. You only do that when you expect one.",
     "Two gunners on watch that night, and not one shot fired. I would have fired.",
     "Somebody drew a small bird beside every birthday. The next one is in March.", "Names are names. Better not to read them out loud."},
    {"A strange place for one. I was still feeling along the other wall when the light came on.",
     "Marrow found it in the dark. I noticed. Did you?", "I heard Marrow walk straight to it. Not one step too many.",
     "Every station has one. By the door, on the right, behind the pipe. It's always behind the pipe."},
    {"No screws, no maker's mark, and it runs cold. I can take it apart once. Then we have no caller.",
     "With that I can shout at one of them, and the others hear nothing. One comes. One is enough.",
     "It whispers all the time. Give me a quiet ship, and I write down what it says.", "They talk a lot, for people who never answer."},
    {"If it is about us, I want to know it before they come back.", "They sound calm. I don't like it when they are calm.",
     "Five words, always the same five. The third one is the shortest. That is where I begin.",
     "Write it down, all of it. One day you read it back, and then it is plain."},
    {"Good copper, and cold to the touch. Two of those and a lens, and I lay a line. Then Suri and Renn both have the caller.",
     "So that is why we never see a Lurker coming. Rams have no coils. They have servos, to hold up all that plate.",
     "They hum, very low. I slept beside one once, in training. I slept well.",
     "Two of those and a servo, Commander, and something behind my crates starts to drip again. Don't tell Ines."},
    {"It drinks from my cooling system. And the pipe it hangs on was soldered long before we came.",
     "Good stuff. Too good for a first try. Ask Marrow who taught him.",
     "It drips every four seconds. I like it. Somebody put a cup under it. There is a ring on the floor.",
     "I found it like this. Somebody had taste. I only gave it what was missing."},
  }};
  return ANSWERS[static_cast<std::size_t>(_word)][static_cast<std::size_t>(_person)];
}

std::string_view RepairText() noexcept
{
  return "Ines counts to three. Lamp after lamp comes on, away from you, into the station, and one window has light in it. There should "
         "be more, says Marrow. Look around, and ask them.";
}

std::string_view GreetingOf(Person _person, Power _power) noexcept
{
  constexpr std::array<std::string_view, PERSON_COUNT> WITHOUT_BREAKER{
    "The main breaker is burnt through. I can't make one, and we need ours to fly. Every ship of ours has one.",
    "Red light and no eyes. I don't like standing here. Where do we get that part?",
    "Something out there still sends our signal. Very weak. A ship, and nobody on it answers.",
    "On a ship of ours the breaker sits behind the hatch on the left. It is always on the left."};
  if (_power == Power::Emergency)
  {
    return WITHOUT_BREAKER[static_cast<std::size_t>(_person)];
  }
  constexpr std::array<std::string_view, PERSON_COUNT> GREETINGS{
    "Ask me about anything that has a bolt in it.", "Commander. Tell me that we go out again.", "Shh. No, go on. I can do both.",
    "The cargo is counted. That was quick. There is none."};
  return GREETINGS[static_cast<std::size_t>(_person)];
}

std::string_view ThanksOf(Person _receiver) noexcept
{
  return _receiver == Person::Suri
           ? "Quiet, all of you. There. That is one of them talking. I will write it down. Bring me close to more of them, cold and still."
           : "Select one that has not seen us, and press T. It comes to look, and it comes alone. But Suri caught something on it first.";
}

std::string_view PaidText(Person _person) noexcept
{
  return _person == Person::Marrow
           ? "Listen to that. Like nothing ever happened. Now, cargo I do know: select a Raider, and I tell you what it carries."
           : "There. One box, two ends. Suri hears them, and Renn talks back. Not at the same time, please.";
}

std::string_view SightOf(Room _room, const Story& _story) noexcept
{
  switch (_room)
  {
  case Room::Hangar:
    return "The hangar. The big door stands open, and the soot is on the inside.";
  case Room::Quarters:
    if (!IsLit(_room, _story.power))
    {
      return "It is black in here. Beds, more than your lamp can reach, and a list that you cannot read. This side waits for the breaker.";
    }
    return _story.Knows(Word::LightSwitch) ? "The quarters. It is very quiet here."
                                           : "It is dark in here. Then Marrow reaches past you, and the light is on.";
  case Room::Stores:
    return "Shut. The lock wants a Farshield card, and nobody has forced it.";
  case Room::CommandersRooms:
    return "Shut. Halden commanded this station, and nobody has been in here since.";
  default:
    return "Shut, and dead: this side has no power yet. Suri keeps looking at the door.";
  }
}

std::string_view SightOf(Word _thing) noexcept
{
  constexpr std::array<std::string_view, THING_COUNT> SIGHTS{
    "Forty beds, and every one of them is made. All the blankets are folded in the same way.",
    "Something burned here, and not for long. The soot begins in this corner, and nothing came in from outside.",
    "The watch of a day ten months ago. Forty names, all of them ticked off. The page for the day after is filled in too.",
    "Behind a pipe, where nobody would look for it. Marrow did not look for it."};
  return static_cast<std::size_t>(_thing) < THING_COUNT ? SIGHTS[static_cast<std::size_t>(_thing)] : std::string_view{};
}

std::string_view WelcomeText(const Story& _story) noexcept
{
  if (_story.power == Power::Emergency)
  {
    return "The generator runs, and only the red lamps come on. Ines opens the switchboard: one breaker is burnt through. There is no "
           "other one here, she says. But one of our ships may still have it.";
  }
  if (_story.power == Power::BreakerAboard)
  {
    return "You have the breaker, and Ines holds the switchboard open for you.";
  }
  if (_story.words == 0)
  {
    return "The generator runs. Ines counts one window with a light in it. There should be more, says Marrow. Look around, and ask them.";
  }
  if (_story.caller == CallerState::Aboard)
  {
    return "The thing that the Raider left lies on the hangar floor, and it whispers. Suri wants it. Renn wants it too.";
  }
  return "Home. The hull is being looked after, and nobody can reach you here.";
}

std::string_view NoteOf(Word _word) noexcept
{
  constexpr std::array<std::string_view, WORD_COUNT> NOTES{"Forty beds, all made. No bodies.",
                                                           "Burned from the inside. Doors not forced.",
                                                           "Forty names. The next day was planned.",
                                                           "Marrow found the light in the dark.",
                                                           "Raiders talk through a box. We have one.",
                                                           {},
                                                           {},
                                                           "Marrow got an old still running again."};
  return NOTES[static_cast<std::size_t>(_word)];
}

std::string RaiderLine(std::size_t _index, int _speech)
{
  std::string line;
  for (const HeardWord& word : LINES[_index])
  {
    line += word.speech <= _speech ? std::string(word.text) : std::string(word.text.size(), '~');
    line += word.after;
  }
  return line;
}

std::string_view StoryQuest(const BattleSnapshot& _state) noexcept
{
  if (!HasSalvage(_state.scenario))
  {
    return {};
  }
  if (_state.story.power == Power::Dark)
  {
    return "Find out why the outpost is dark";
  }
  if (_state.story.caller == CallerState::Floating)
  {
    return "See what the Raider left behind";
  }
  if (_state.story.power == Power::Emergency)
  {
    return "Find a breaker for the station";
  }
  if (_state.story.power == Power::BreakerAboard)
  {
    return "Bring the breaker home";
  }
  if (_state.story.caller == CallerState::Aboard)
  {
    return "Bring home what the Raider left";
  }
  return _state.outcome == Outcome::Won ? "It is quiet now. R: more Raiders" : std::string_view{};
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
    return "Hold F: take the breaker";
  }
  if (DistanceBetween(ship, DOCK_PLACE) < DOCK_RADIUS_UNITS)
  {
    return _state.story.power == Power::Dark ? "Hold F: start the generator" : "Hold F: go inside";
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
    return DistanceBetween(ship, PlaceFromShip(_state, DOCK_PLACE)) < NEAR_UNITS
             ? "Ines: The generator is here. Stop in the ring, and hold F"
             : "Suri: No light, no voice, no answer";
  }
  if (story.caller == CallerState::Floating)
  {
    return "Suri: It left something behind, and that is still talking";
  }
  if (story.power == Power::Emergency)
  {
    return DistanceBetween(ship, PlaceFromShip(_state, BREAKER_PLACE)) < NEAR_UNITS ? "Ines: There, the breaker. Stop beside it, and hold F"
                                                                                    : "Suri: Our own signal, from a ship. It is weak";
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
      return "Renn: Select it and press T. It will come alone";
    }
  }
  constexpr std::array<std::string_view, 4> HEARINGS{"", "Suri: One of them is talking, somewhere. Too far for words",
                                                     "Suri: I can hear it. Stop, and stay cold", "Suri: Shh. I am writing"};
  return HEARINGS[static_cast<std::size_t>(_state.hearing)];
}

} // namespace Game
