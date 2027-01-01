#include "pch.h"

#include "StoryTexts.h"

#include "Salvage.h"

#include <array>
#include <format>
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

    bool IsRaiderAround(const BattleSnapshot& _state) noexcept
    {
      const auto isAround = [](const Contact& _contact)
      { return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed; };
      return std::ranges::any_of(_state.contacts, isAround);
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
       "I told you. They all have one there. Is there anything else, Commander?"},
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

  std::string_view GreetingOf(Person _person) noexcept
  {
    constexpr std::array<std::string_view, PERSON_COUNT> GREETINGS{
      "Ask me about anything that has a bolt in it.", "Commander. Tell me that we go out again.", "Shh. No, go on. I can do both.",
      "The cargo is counted. That was quick. There is none."};
    return GREETINGS[static_cast<std::size_t>(_person)];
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
      return _story.Knows(Word::LightSwitch) ? "The quarters. It is very quiet here."
                                             : "It is still dark in here. Then Marrow reaches past you, and the light is on.";
    case Room::Stores:
      return "Locked. It wants a Farshield card, and we have none. There must be one left somewhere out there.";
    case Room::CommandersRooms:
      return "Locked, and it wants the same card. Halden commanded this station. Whatever Halden knew is behind this door.";
    default:
      return "Locked. This side of the station has no power yet. Suri keeps looking at the door.";
    }
  }

  std::string_view WhyShut(Room _room) noexcept
  {
    return _room == Room::RadioRoom ? "no power" : "needs a card";
  }

  bool HasOnlyStored(const BattleSnapshot& _state) noexcept
  {
    const auto isIn = [&](FindState _wanted) { return std::ranges::contains(_state.finds, _wanted, &Find::state); };
    return isIn(FindState::Stored) && !isIn(FindState::Fitted);
  }

  std::span<const Spoken> ClueOf(Word _thing) noexcept
  {
    static constexpr std::array<Spoken, 1> BEDS{{{Person::Suri, "Forty beds, and all of them made. Whoever lived here did not run."}}};
    static constexpr std::array<Spoken, 1> FIRE{
      {{Person::Ines, "This fire was lit in here, on our side of the door. And nobody forced the door."}}};
    static constexpr std::array<Spoken, 1> DUTY_LIST{
      {{Person::Renn, "The list of who is on watch. Forty names, and the next day is filled in too. They did not plan to leave."}}};
    static constexpr std::array<Spoken, 2> LIGHT_SWITCH{{
      {Person::Renn,
       "It was dark in here, and Marrow walked straight to this switch. None of us has been here before. So how did Marrow know?"},
      {Person::Marrow, "Every station has one there. Behind the pipe. It is always behind the pipe."},
    }};
    constexpr std::array<std::span<const Spoken>, THING_COUNT> CLUES{BEDS, FIRE, DUTY_LIST, LIGHT_SWITCH};
    return static_cast<std::size_t>(_thing) < THING_COUNT ? CLUES[static_cast<std::size_t>(_thing)] : std::span<const Spoken>{};
  }

  std::span<const Spoken> SceneOf(StoryStep _step) noexcept
  {
    static constexpr std::array<Spoken, 1> RED_LIGHT{
      {{Person::Ines, "Red lamps only. One breaker is burnt through, and there is no spare here. One of our ships lies wrecked out there. "
                      "It has the same breaker. Fetch it."}}};
    static constexpr std::array<Spoken, 1> WITH_BREAKER{{{Person::Ines, "That is the one. I hold the switchboard open. Put it in."}}};
    static constexpr std::array<Spoken, 1> LAMPS_ON{
      {{Person::Ines,
        "Now we can see. Four things in here can tell us what happened, one in the hangar and three in the quarters. Look at them."}}};
    static constexpr std::array<Spoken, 1> BEFORE_THE_RAIDER{
      {{Person::Renn, "That wreck has things we can use. But there are Raiders out there. They take ships and metal, and they shoot first. "
                      "Touch it, and one comes to look."}}};
    // First what it is, then why it matters, and only then who wants it.
    static constexpr std::array<Spoken, 6> WITH_CALLER{{
      {{}, "What the Raider left lies on the hangar floor. It is a small black box, and it whispers."},
      {Person::Ines, "It is a radio, and not one of ours. The Raiders talk to each other with it. Let us name it the caller."},
      {Person::Suri, "So they do talk. Then one of them may say what happened to our forty. This is the first thing that can tell us."},
      {Person::Ines, "We have only one, and two of us can use it. You decide who gets it, Commander."},
      {Person::Suri, "I would listen with it. I write down what they say to each other, until we understand them."},
      {Person::Renn, "I would speak with it. I call one Raider away from the others, and then we fight one and not three."},
    }};
    static constexpr std::array<Spoken, 1> HOME{{{{}, "Home. The hull is being looked after, and nobody can reach you here."}}};
    switch (_step)
    {
    case StoryStep::Arrive:
    case StoryStep::FindBreaker:
      return RED_LIGHT;
    case StoryStep::BringBreaker:
      return WITH_BREAKER;
    case StoryStep::LookAround:
      return LAMPS_ON;
    case StoryStep::FirstRaider:
      return BEFORE_THE_RAIDER;
    case StoryStep::GiveCaller:
      return WITH_CALLER;
    default:
      return HOME;
    }
  }

  std::span<const Spoken> RepairScene() noexcept
  {
    static constexpr std::array<Spoken, 1> SCENE{
      {{{}, "Ines counts to three. Lamp after lamp comes on, away from you, into the station. Nobody is there."}}};
    return SCENE;
  }

  std::span<const Spoken> ConclusionScene() noexcept
  {
    static constexpr std::array<Spoken, 3> SCENE{{
      {Person::Renn, "No fight, and no bodies. They did not die here."},
      {Person::Suri, "Then they left here alive. I want to know where to."},
      {Person::Ines, "There are three more rooms. Two doors want a card that we do not have, and one has no power. That has to wait."},
    }};
    return SCENE;
  }

  std::span<const Spoken> GivingScene(Person _receiver) noexcept
  {
    static constexpr Spoken FIRST_LINE{
      Person::Suri, "Quiet, all of you. That is a Raider, talking. Five words, always the same five. I cannot read them yet."};
    static constexpr std::array<Spoken, 3> TO_SURI{{
      FIRST_LINE,
      {Person::Suri, "I need to hear more of them, and they only talk while they feel alone. So it must not notice us."},
      {Person::Suri,
       "Take something from the wreck, and one comes to look. Fly a little away, stop, and let the ship get cold. Then I listen."},
    }};
    static constexpr std::array<Spoken, 2> TO_RENN{{
      FIRST_LINE,
      {Person::Renn,
       "My turn. Take something from the wreck, and one comes to look. Select it before it notices us, and press T. Then it comes alone."},
    }};
    return _receiver == Person::Suri ? std::span<const Spoken>(TO_SURI) : TO_RENN;
  }

  std::span<const Spoken> UnloadedScene() noexcept
  {
    static constexpr std::array<Spoken, 1> SCENE{
      {{Person::Ines, "And what you brought from the wreck is in storage. Nothing of it works there. Press H, and put it on the ship."}}};
    return SCENE;
  }

  std::string_view QuestionOf(const Story& _story) noexcept
  {
    switch (StepOf(_story))
    {
    case StoryStep::FirstRaider:
    case StoryStep::GiveCaller:
      return "They left here alive. Where to?";
    case StoryStep::Open:
      return "What do the Raiders keep saying?";
    default:
      return "Forty people lived here. Where are they?";
    }
  }

  std::string StationGoal(const BattleSnapshot& _state)
  {
    const Story& story = _state.story;
    switch (StepOf(story))
    {
    case StoryStep::Arrive:
    case StoryStep::FindBreaker:
      return "Fly to the wreck, and fetch its breaker";
    case StoryStep::BringBreaker:
      return "Put the breaker into the switchboard";
    case StoryStep::LookAround:
      return std::format("Look at what they left behind  {} of {}", ClueCount(story), THING_COUNT);
    case StoryStep::FirstRaider:
    {
      // Whoever got away from the Raider has the finds, and still needs what the Raider leaves.
      const bool isSomethingHome = HasOnlyStored(_state) || std::ranges::contains(_state.finds, FindState::Fitted, &Find::state);
      return isSomethingHome && IsRaiderAround(_state) ? "Destroy the Raider that waits outside" : "Fetch something useful from the wreck";
    }
    case StoryStep::GiveCaller:
      return "Give the caller to Suri or to Renn";
    default:
      break;
    }
    const bool isFirstEvening = story.lineCount == 1;
    if (isFirstEvening && HasOnlyStored(_state))
    {
      return "Press H, and put a find on the ship";
    }
    const auto hasHeardOfCoils = [&](std::size_t _person) { return story.HasAsked(static_cast<Person>(_person), Word::Coils); };
    if (story.Knows(Word::Coils) && std::ranges::none_of(std::views::iota(std::size_t{0}, PERSON_COUNT), hasHeardOfCoils))
    {
      return "Ask Ines and Marrow about the coils";
    }
    if (isFirstEvening && story.IsCalling() && !story.IsHeard())
    {
      return "Fly out, select a Raider and press T";
    }
    return story.IsHeard() && story.lineCount < LINE_COUNT ? "Lure a Raider to the wreck, and listen"
                                                           : "Fly out, and bring home what you find";
  }

  std::string_view NoteOf(Word _word) noexcept
  {
    constexpr std::array<std::string_view, WORD_COUNT> NOTES{"Forty beds, all made. No bodies.",
                                                             "Burned from the inside. Doors not forced.",
                                                             "Forty names. The next day was planned.",
                                                             "Marrow found the light in the dark. How?",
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
      return DistanceBetween(_state.ship.flight.position, PlaceFromShip(_state, DOCK_PLACE)) < NEAR_UNITS ? "Start the generator"
                                                                                                          : "Fly to the outpost";
    }
    if (story.caller == CallerState::Floating)
    {
      return "See what the Raider left behind";
    }
    const bool isRaiderAround = IsRaiderAround(_state);
    switch (step)
    {
    case StoryStep::FindBreaker:
      return "Find the wreck, and take its breaker";
    case StoryStep::BringBreaker:
      return "Bring the breaker home";
    case StoryStep::LookAround:
      if (story.caller == CallerState::Nowhere)
      {
        return std::format("Look around the station  {} of {}", ClueCount(story), THING_COUNT);
      }
      return "Bring home what the Raider left";
    case StoryStep::GiveCaller:
      return "Bring home what the Raider left";
    case StoryStep::FirstRaider:
      if (isRaiderAround)
      {
        return "Fight it off, or get home";
      }
      if (_state.ship.holdCount == 0 && std::ranges::any_of(_state.finds, [](const Find& _f) { return _f.state <= FindState::Floating; }))
      {
        return "Fetch something from the wreck";
      }
      break;
    default:
      if (IsFirstListening(story) && _state.outcome != Outcome::Won)
      {
        if (std::ranges::any_of(_state.contacts, HasNoticed))
        {
          return "It saw you. Fight it, or get away";
        }
        if (isRaiderAround)
        {
          return "Let Suri listen to the Raider";
        }
        // Nobody is out there before something is taken.
        const bool isBait = std::ranges::any_of(_state.finds, [](const Find& _f) { return _f.state <= FindState::Floating; });
        return isBait ? "Take something from the wreck, and a Raider comes" : "Find a Raider, and let Suri listen";
      }
      break;
    }
    return _state.outcome == Outcome::Won ? "It is quiet now. R: more Raiders" : "";
  }

  std::array<Condition, 4> ListeningConditions(const BattleSnapshot& _state) noexcept
  {
    const bool isClose = _state.hearing >= Hearing::Disturbed;
    const bool isStill = _state.ship.IsStill();
    const bool isCold = _state.ship.Heat() == HeatState::Cold;
    return {{{isClose ? "You are close enough" : "Fly closer, or let it come", isClose},
             {isStill ? "The ship lies still" : "Stop: let go of W", isStill},
             {isCold ? "The ship is cold" : "Do nothing until the ship is cold", isCold},
             {_state.isSeen ? "It sees you: get out of its sight" : "It does not see you", !_state.isSeen}}};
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
      const float distance = DistanceBetween(ship, PlaceFromShip(_state, DOCK_PLACE));
      return distance < DOCK_RADIUS_UNITS ? "Ines, your engineer: The generator is right here. Hold F"
             : distance < NEAR_UNITS      ? "Ines, your engineer: There is the generator. Stop in the ring of lamps. S flies back"
                                          : "Suri, at the scanner: No light, no voice, no answer";
    }
    if (story.caller == CallerState::Floating)
    {
      return "Suri: It left something behind, and that is still talking";
    }
    if (StepOf(story) == StoryStep::GiveCaller && !IsRaiderAround(_state))
    {
      return "Renn: We have what we came for. Home, before more of them come";
    }
    if (StepOf(story) == StoryStep::LookAround && DistanceBetween(ship, PlaceFromShip(_state, DOCK_PLACE)) < NEAR_UNITS)
    {
      return "Ines: The lamps are on, and nobody has looked around yet";
    }
    if (story.power == Power::Emergency)
    {
      return DistanceBetween(ship, PlaceFromShip(_state, BREAKER_PLACE)) < NEAR_UNITS
               ? "Ines: There, the breaker. Stop beside it, and hold F"
               : "Suri: A wreck, one of ours. Follow the yellow arrow";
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
