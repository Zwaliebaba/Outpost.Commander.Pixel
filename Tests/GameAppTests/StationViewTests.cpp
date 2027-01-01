#include "pch.h"

#include "GameTextures.h"
#include "StationView.h"
#include "StoryRecord.h"
#include "StoryTexts.h"
#include "TestTextures.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

namespace
{

/// All that can be known with the caller still on board.
Story FullStory()
{
  Story story;
  story.power = Power::Full;
  story.caller = CallerState::Aboard;
  story.words = static_cast<std::uint8_t>(~(1U << static_cast<unsigned>(Word::FirstLine)));
  story.Ask(Person::Marrow, Word::Coils);
  return story;
}

} // namespace

TEST_CLASS(StationViewTests)
{
public:
  TEST_METHOD(EverybodyHasTheirOwnAnswerToEveryWordAndEveryTextFits)
  {
    const GameTextures textures = LoadTextures();
    const Alphabet large = MeasureAlphabet(textures.images[0], LARGE_GLYPH_FIRST, 3);
    constexpr std::int32_t BESIDE_A_PORTRAIT = 254;
    constexpr std::int32_t WHOLE_WIDTH = 308;
    constexpr std::size_t MOST_LINES = 4;
    const auto isDrawn = [&](std::string_view _text)
    { return std::ranges::all_of(_text, [&](char _c) { return _c == ' ' || large.widthPixels[static_cast<std::size_t>(_c - ' ')] > 0; }); };
    const auto fits = [&](std::string_view _text, std::int32_t _width)
    {
      const std::vector<std::string_view> lines = WrapText(large, _text, _width);
      const bool isNarrow = std::ranges::all_of(lines, [&](std::string_view _line) { return TextWidth(large, _line) <= _width; });
      Assert::IsTrue(!_text.empty() && lines.size() <= MOST_LINES && isNarrow && isDrawn(_text),
                     std::wstring(_text.begin(), _text.end()).c_str());
    };
    std::vector<std::string_view> answers;
    for (std::size_t person = 0; person < PERSON_COUNT; ++person)
    {
      const auto who = static_cast<Person>(person);
      fits(GreetingOf(who, Power::Full), BESIDE_A_PORTRAIT);
      fits(GreetingOf(who, Power::Emergency), BESIDE_A_PORTRAIT);
      fits(ThanksOf(who), BESIDE_A_PORTRAIT);
      for (std::size_t word = 0; word < WORD_COUNT; ++word)
      {
        answers.push_back(AnswerOf(who, static_cast<Word>(word)));
        fits(answers.back(), BESIDE_A_PORTRAIT);
      }
    }
    std::ranges::sort(answers);
    Assert::IsTrue(std::ranges::adjacent_find(answers) == answers.end());
    fits(PaidText(Person::Ines), BESIDE_A_PORTRAIT);
    fits(PaidText(Person::Marrow), BESIDE_A_PORTRAIT);
    fits(RepairText(), WHOLE_WIDTH);
    Story withoutBreaker;
    withoutBreaker.power = Power::Emergency;
    Story withBreaker;
    withBreaker.power = Power::BreakerAboard;
    for (const Story& story : {Story{}, withoutBreaker, withBreaker, FullStory()})
    {
      fits(WelcomeText(story), WHOLE_WIDTH);
      for (std::size_t room = 0; room < ROOM_COUNT; ++room)
      {
        fits(SightOf(static_cast<Room>(room), story), WHOLE_WIDTH);
      }
    }
    for (std::size_t thing = 0; thing < THING_COUNT; ++thing)
    {
      fits(SightOf(static_cast<Word>(thing)), WHOLE_WIDTH);
    }
    constexpr std::int32_t NOTEBOOK_COLUMN = 300;
    for (std::size_t i = 0; i < WORD_COUNT; ++i)
    {
      Assert::IsTrue(TextWidth(large, NoteOf(static_cast<Word>(i))) <= NOTEBOOK_COLUMN);
    }
    for (std::size_t i = 0; i < LINE_COUNT; ++i)
    {
      Assert::IsTrue(isDrawn(RaiderLine(i, 0)) && isDrawn(RaiderLine(i, 100)));
      Assert::IsTrue(TextWidth(large, RaiderLine(i, 0)) <= NOTEBOOK_COLUMN);
    }
  }

  TEST_METHOD(EveryLineOfTheRaidersMakesOneMoreWordReadable)
  {
    Assert::AreEqual(std::string("~~~ ~~~~~~~~~ ~~~ ~~~~~ ~~~~."), RaiderLine(0, 0));
    Assert::AreEqual(std::string("~~~ ~~~~~~~~~ are ~~~~~ ~~~~."), RaiderLine(0, 10));
    Assert::AreEqual(std::string("The ~~~~~~~~~ are still ~~~~."), RaiderLine(0, 20));
    Assert::AreEqual(std::string("The prisoners are still here."), RaiderLine(0, 30));
    Story story;
    const auto readable = [&]
    {
      std::ptrdiff_t letters = 0;
      for (std::size_t i = 0; i < story.lineCount; ++i)
      {
        letters += std::ranges::count_if(RaiderLine(i, RaiderSpeech(story)), [](char _c) { return _c >= 'A'; });
      }
      return letters;
    };
    story.lineCount = 1;
    std::ptrdiff_t before = readable();
    while (story.lineCount < LINE_COUNT)
    {
      ++story.lineCount;
      Assert::IsTrue(readable() > before);
      before = readable();
    }
  }

  TEST_METHOD(EverythingCanBeFoundWithTheMouse)
  {
    const GameTextures textures = LoadTextures();
    StationView view(textures);
    BattleSnapshot state;
    state.isDocked = true;
    state.story.power = Power::Full;
    Assert::IsTrue(view.Step(state, {0, 0}, true).action == StoryAction::None);
    Assert::IsFalse(view.Text().empty());
    const auto click = [&](const ScreenArea& _area) { return view.Step(state, _area.Middle(), true); };
    Assert::IsFalse(view.WantsFitting());
    Assert::IsTrue(click(StationView::AreaOfFitting()).action == StoryAction::None && view.WantsFitting());
    static_cast<void>(click(StationView::AreaOf(Room::Quarters)));
    static_cast<void>(click(StationView::AreaOfFitting())); // The ship does not stand in there.
    Assert::IsFalse(view.WantsFitting());

    for (std::size_t i = 0; i < THING_COUNT; ++i)
    {
      const auto thing = static_cast<Word>(i);
      Assert::IsTrue(click(StationView::AreaOf(RoomOf(thing))).action == StoryAction::None);
      const StoryCommand look = click(StationView::AreaOfThing(thing));
      Assert::IsTrue(look.action == StoryAction::Look && look.word == thing);
      Assert::IsTrue(view.Text() == SightOf(thing));
    }
    state.story = FullStory();
    const ScreenArea lastWord = StationView::AreaOf(Word::Still, state.story);
    static_cast<void>(click(StationView::AreaOf(Room::Stores)));
    Assert::IsTrue(click(lastWord).action == StoryAction::None); // There is nobody to ask yet.
    static_cast<void>(click(StationView::AreaOf(Person::Marrow)));
    const StoryCommand ask = click(lastWord);
    Assert::IsTrue(ask.action == StoryAction::Ask && ask.person == Person::Marrow && ask.word == Word::Still);
    Assert::IsTrue(view.Text() == AnswerOf(Person::Marrow, Word::Still));
    for (const Person receiver : {Person::Suri, Person::Renn})
    {
      const StoryCommand give = click(StationView::AreaToGive(receiver));
      Assert::IsTrue(give.action == StoryAction::Give && give.person == receiver);
    }
    state.story.caller = CallerState::WithRenn; // It is gone, and so is what gives it away.
    Assert::IsTrue(click(StationView::AreaToGive(Person::Suri)).action == StoryAction::None);
    Assert::IsTrue(lastWord.topLeft.y + lastWord.size.y < StationView::AreaToGive(Person::Suri).topLeft.y - 10);
    Assert::IsFalse(view.Build(state, {320, 180}).empty());

    state.isDocked = false; // Outside, the same place on the screen means something else.
    Assert::IsTrue(click(StationView::AreaOf(Person::Suri)).action == StoryAction::None);
  }

  TEST_METHOD(WithoutTheBreakerOnlyTheHangarHasLight)
  {
    const GameTextures textures = LoadTextures();
    StationView view(textures);
    BattleSnapshot state;
    state.isDocked = true;
    const auto click = [&](const ScreenArea& _area) { return view.Step(state, _area.Middle(), true).action; };
    const ScreenArea board = StationView::AreaOfSwitchboard();
    for (const Power power : {Power::Emergency, Power::BreakerAboard, Power::Full})
    {
      state.story.power = power;
      static_cast<void>(click(StationView::AreaOf(Room::Quarters)));
      const bool isLit = power == Power::Full;
      Assert::IsTrue(click(StationView::AreaOfThing(Word::MadeBeds)) == (isLit ? StoryAction::Look : StoryAction::None));
      Assert::IsTrue(click(board) != StoryAction::Repair); // That is in another room.
      static_cast<void>(click(StationView::AreaOf(Room::Hangar)));
      Assert::IsTrue(click(StationView::AreaOfThing(Word::Fire)) == StoryAction::Look);
      const bool canRepair = power == Power::BreakerAboard;
      Assert::IsTrue(click(board) == (canRepair ? StoryAction::Repair : StoryAction::None));
      Assert::IsTrue((view.Text() == RepairText()) == canRepair);
      Assert::IsFalse(view.Build(state, {320, 180}).empty());
    }
  }

  TEST_METHOD(WhoeverWantsPartsCanBeGivenThem)
  {
    const GameTextures textures = LoadTextures();
    StationView view(textures);
    BattleSnapshot state;
    state.isDocked = true;
    state.story.power = Power::Full;
    state.story.Learn(Word::Coils);
    state.storedParts = {{2, 0, 0}};
    const auto click = [&](const ScreenArea& _area) { return view.Step(state, _area.Middle(), true); };
    const auto pay = [&] { return click(StationView::AreaToPay()); };
    static_cast<void>(click(StationView::AreaOf(Person::Marrow)));
    Assert::IsTrue(pay().action == StoryAction::None); // Nobody knows yet what Marrow wants.
    state.story.Ask(Person::Marrow, Word::Coils);
    Assert::IsTrue(pay().action == StoryAction::None); // A servo is missing.
    state.storedParts = {{2, 1, 0}};
    static_cast<void>(click(StationView::AreaOf(Person::Renn)));
    Assert::IsTrue(pay().action == StoryAction::None);
    static_cast<void>(click(StationView::AreaOf(Person::Marrow)));
    Assert::IsFalse(view.Build(state, StationView::AreaToPay().Middle()).empty());
    const StoryCommand command = pay();
    Assert::IsTrue(command.action == StoryAction::Pay && command.person == Person::Marrow);
    Assert::IsTrue(view.Text() == PaidText(Person::Marrow));
  }

  TEST_METHOD(AStoryFromBeforeThePartsGoesOn)
  {
    const std::optional<Story> story =
      ReadStoryText("{\"version\": 2, \"power\": 3, \"caller\": 3, \"lineCount\": 2, \"words\": 48, \"askedInes\": 16, "
                    "\"askedRenn\": 0, \"askedSuri\": 32, \"askedMarrow\": 0}");
    Story shared = story.value_or(Story{});
    Assert::IsTrue(shared.caller == CallerState::WithSuri && !shared.isCallerShared && shared.lineCount == 2);
    shared.Learn(Word::Coils);
    shared.Ask(Person::Ines, Word::Coils);
    shared.isCallerShared = true;
    Assert::IsTrue(ReadStoryText(WriteStoryText(shared)) == shared);
  }

  TEST_METHOD(AStoryFromBeforeTheBreakerKeepsItsLight)
  {
    // As the first version wrote it.
    const auto textOf = [](int _isPowered, int _words)
    {
      return std::format("{{\"version\": 1, \"isPowered\": {}, \"caller\": 0, \"lineCount\": 0, \"words\": {}, \"askedInes\": {}, "
                         "\"askedRenn\": 0, \"askedSuri\": 0, \"askedMarrow\": 0}}",
                         _isPowered, _words, _words);
    };
    const std::optional<Story> lit = ReadStoryText(textOf(1, 5));
    Assert::IsTrue(lit.has_value() && lit->power == Power::Full && lit->HasAsked(Person::Ines, Word::DutyList));
    const std::optional<Story> dark = ReadStoryText(textOf(0, 0));
    Assert::IsTrue(dark.has_value() && *dark == Story{});
    for (const Power power : {Power::Emergency, Power::BreakerAboard})
    {
      Story story;
      story.power = power;
      Assert::IsTrue(ReadStoryText(WriteStoryText(story)) == story);
    }
  }

  TEST_METHOD(TheStorySurvivesTheFileAndABrokenOneBeginsAgain)
  {
    Story story = FullStory();
    story.caller = CallerState::WithSuri;
    story.Learn(Word::FirstLine);
    story.lineCount = 3;
    story.Ask(Person::Suri, Word::Caller);
    const std::string text = WriteStoryText(story);
    Assert::IsTrue(ReadStoryText(text) == story);
    Assert::IsFalse(ReadStoryText(text.substr(0, text.size() / 2)).has_value());
    Assert::IsFalse(ReadStoryText("{}").has_value());
    story.lineCount = LINE_COUNT + 1;
    Assert::IsFalse(ReadStoryText(WriteStoryText(story)).has_value());
  }

  TEST_METHOD(TheTaskFollowsTheStory)
  {
    BattleSnapshot state;
    state.outcome = Outcome::Fighting;
    Assert::IsTrue(StoryQuest(state).contains("dark") && StoryPrompt(state).contains("generator"));
    state.story.power = Power::Emergency;
    Assert::IsTrue(StoryQuest(state).contains("Find a breaker") && StoryPrompt(state).contains("inside"));
    state.ship.flight.position = BREAKER_PLACE;
    Assert::IsTrue(StoryPrompt(state).contains("breaker") && StoryCallout(state).contains("breaker"));
    state.story.power = Power::BreakerAboard;
    Assert::IsTrue(StoryQuest(state).contains("home") && StoryPrompt(state).empty());
    state.ship.flight.position = {};
    state.story.power = Power::Full;
    Assert::IsTrue(StoryQuest(state).empty() && StoryPrompt(state).contains("inside"));
    state.story.caller = CallerState::Floating;
    state.callerPlace = {800.0F, 0.0F};
    Assert::IsTrue(StoryQuest(state).contains("left behind"));
    state.ship.flight.position = {780.0F, 0.0F};
    Assert::IsTrue(StoryPrompt(state).contains("take"));
    state.story.caller = CallerState::Aboard;
    Assert::IsTrue(StoryQuest(state).contains("home") && StoryPrompt(state).empty());
    state.scenario = Scenario::FightOnly;
    Assert::IsTrue(StoryQuest(state).empty() && StoryPrompt(state).empty() && StoryCallout(state).empty());
  }
};

} // namespace GameAppTests
