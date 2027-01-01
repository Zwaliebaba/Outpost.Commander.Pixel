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

namespace GameAppTests
{

namespace
{

/// All that can be known with the caller still on board.
Game::Story FullStory()
{
  Game::Story story;
  story.power = Game::Power::Full;
  story.caller = Game::CallerState::Aboard;
  story.words = static_cast<std::uint8_t>(~(1U << static_cast<unsigned>(Game::Word::FirstLine)));
  story.Ask(Game::Person::Marrow, Game::Word::Coils);
  return story;
}

} // namespace

TEST_CLASS(StationViewTests)
{
public:
  TEST_METHOD(EverybodyHasTheirOwnAnswerToEveryWordAndEveryTextFits)
  {
    const Game::GameTextures textures = LoadTextures();
    const Game::Alphabet large = Game::MeasureAlphabet(textures.images[0], Game::LARGE_GLYPH_FIRST, 3);
    constexpr std::int32_t BESIDE_A_PORTRAIT = 254;
    constexpr std::int32_t WHOLE_WIDTH = 308;
    constexpr std::size_t MOST_LINES = 4;
    const auto isDrawn = [&](std::string_view _text)
    { return std::ranges::all_of(_text, [&](char _c) { return _c == ' ' || large.widthPixels[static_cast<std::size_t>(_c - ' ')] > 0; }); };
    const auto fits = [&](std::string_view _text, std::int32_t _width)
    {
      const std::vector<std::string_view> lines = Game::WrapText(large, _text, _width);
      const bool isNarrow = std::ranges::all_of(lines, [&](std::string_view _line) { return Game::TextWidth(large, _line) <= _width; });
      Assert::IsTrue(!_text.empty() && lines.size() <= MOST_LINES && isNarrow && isDrawn(_text),
                     std::wstring(_text.begin(), _text.end()).c_str());
    };
    std::vector<std::string_view> answers;
    for (std::size_t person = 0; person < Game::PERSON_COUNT; ++person)
    {
      const auto who = static_cast<Game::Person>(person);
      fits(Game::GreetingOf(who, Game::Power::Full), BESIDE_A_PORTRAIT);
      fits(Game::GreetingOf(who, Game::Power::Emergency), BESIDE_A_PORTRAIT);
      fits(Game::ThanksOf(who), BESIDE_A_PORTRAIT);
      for (std::size_t word = 0; word < Game::WORD_COUNT; ++word)
      {
        answers.push_back(Game::AnswerOf(who, static_cast<Game::Word>(word)));
        fits(answers.back(), BESIDE_A_PORTRAIT);
      }
    }
    std::ranges::sort(answers);
    Assert::IsTrue(std::ranges::adjacent_find(answers) == answers.end());
    fits(Game::PaidText(Game::Person::Ines), BESIDE_A_PORTRAIT);
    fits(Game::PaidText(Game::Person::Marrow), BESIDE_A_PORTRAIT);
    fits(Game::RepairText(), WHOLE_WIDTH);
    Game::Story withoutBreaker;
    withoutBreaker.power = Game::Power::Emergency;
    Game::Story withBreaker;
    withBreaker.power = Game::Power::BreakerAboard;
    for (const Game::Story& story : {Game::Story{}, withoutBreaker, withBreaker, FullStory()})
    {
      fits(Game::WelcomeText(story), WHOLE_WIDTH);
      for (std::size_t room = 0; room < Game::ROOM_COUNT; ++room)
      {
        fits(Game::SightOf(static_cast<Game::Room>(room), story), WHOLE_WIDTH);
      }
    }
    for (std::size_t thing = 0; thing < Game::THING_COUNT; ++thing)
    {
      fits(Game::SightOf(static_cast<Game::Word>(thing)), WHOLE_WIDTH);
    }
    constexpr std::int32_t NOTEBOOK_COLUMN = 300;
    for (std::size_t i = 0; i < Game::WORD_COUNT; ++i)
    {
      Assert::IsTrue(Game::TextWidth(large, Game::NoteOf(static_cast<Game::Word>(i))) <= NOTEBOOK_COLUMN);
    }
    for (std::size_t i = 0; i < Game::LINE_COUNT; ++i)
    {
      Assert::IsTrue(isDrawn(Game::RaiderLine(i, 0)) && isDrawn(Game::RaiderLine(i, 100)));
      Assert::IsTrue(Game::TextWidth(large, Game::RaiderLine(i, 0)) <= NOTEBOOK_COLUMN);
    }
  }

  TEST_METHOD(EveryLineOfTheRaidersMakesOneMoreWordReadable)
  {
    Assert::AreEqual(std::string("~~~ ~~~~~~~~~ ~~~ ~~~~~ ~~~~."), Game::RaiderLine(0, 0));
    Assert::AreEqual(std::string("~~~ ~~~~~~~~~ are ~~~~~ ~~~~."), Game::RaiderLine(0, 10));
    Assert::AreEqual(std::string("The ~~~~~~~~~ are still ~~~~."), Game::RaiderLine(0, 20));
    Assert::AreEqual(std::string("The prisoners are still here."), Game::RaiderLine(0, 30));
    Game::Story story;
    const auto readable = [&]
    {
      std::ptrdiff_t letters = 0;
      for (std::size_t i = 0; i < story.lineCount; ++i)
      {
        letters += std::ranges::count_if(Game::RaiderLine(i, Game::RaiderSpeech(story)), [](char _c) { return _c >= 'A'; });
      }
      return letters;
    };
    story.lineCount = 1;
    std::ptrdiff_t before = readable();
    while (story.lineCount < Game::LINE_COUNT)
    {
      ++story.lineCount;
      Assert::IsTrue(readable() > before);
      before = readable();
    }
  }

  TEST_METHOD(EverythingCanBeFoundWithTheMouse)
  {
    const Game::GameTextures textures = LoadTextures();
    Game::StationView view(textures);
    Game::BattleSnapshot state;
    state.isDocked = true;
    state.story.power = Game::Power::Full;
    Assert::IsTrue(view.Step(state, {0, 0}, true).action == Game::StoryAction::None);
    Assert::IsFalse(view.Text().empty());
    const auto click = [&](const Game::ScreenArea& _area) { return view.Step(state, _area.Middle(), true); };
    Assert::IsFalse(view.WantsFitting());
    Assert::IsTrue(click(Game::StationView::AreaOfFitting()).action == Game::StoryAction::None && view.WantsFitting());
    static_cast<void>(click(Game::StationView::AreaOf(Game::Room::Quarters)));
    static_cast<void>(click(Game::StationView::AreaOfFitting())); // The ship does not stand in there.
    Assert::IsFalse(view.WantsFitting());

    for (std::size_t i = 0; i < Game::THING_COUNT; ++i)
    {
      const auto thing = static_cast<Game::Word>(i);
      Assert::IsTrue(click(Game::StationView::AreaOf(Game::RoomOf(thing))).action == Game::StoryAction::None);
      const Game::StoryCommand look = click(Game::StationView::AreaOfThing(thing));
      Assert::IsTrue(look.action == Game::StoryAction::Look && look.word == thing);
      Assert::IsTrue(view.Text() == Game::SightOf(thing));
    }
    state.story = FullStory();
    const Game::ScreenArea lastWord = Game::StationView::AreaOf(Game::Word::Still, state.story);
    static_cast<void>(click(Game::StationView::AreaOf(Game::Room::Stores)));
    Assert::IsTrue(click(lastWord).action == Game::StoryAction::None); // There is nobody to ask yet.
    static_cast<void>(click(Game::StationView::AreaOf(Game::Person::Marrow)));
    const Game::StoryCommand ask = click(lastWord);
    Assert::IsTrue(ask.action == Game::StoryAction::Ask && ask.person == Game::Person::Marrow && ask.word == Game::Word::Still);
    Assert::IsTrue(view.Text() == Game::AnswerOf(Game::Person::Marrow, Game::Word::Still));
    for (const Game::Person receiver : {Game::Person::Suri, Game::Person::Renn})
    {
      const Game::StoryCommand give = click(Game::StationView::AreaToGive(receiver));
      Assert::IsTrue(give.action == Game::StoryAction::Give && give.person == receiver);
    }
    state.story.caller = Game::CallerState::WithRenn; // It is gone, and so is what gives it away.
    Assert::IsTrue(click(Game::StationView::AreaToGive(Game::Person::Suri)).action == Game::StoryAction::None);
    Assert::IsTrue(lastWord.topLeft.y + lastWord.size.y < Game::StationView::AreaToGive(Game::Person::Suri).topLeft.y - 10);
    Assert::IsFalse(view.Build(state, {320, 180}).empty());

    state.isDocked = false; // Outside, the same place on the screen means something else.
    Assert::IsTrue(click(Game::StationView::AreaOf(Game::Person::Suri)).action == Game::StoryAction::None);
  }

  TEST_METHOD(WithoutTheBreakerOnlyTheHangarHasLight)
  {
    const Game::GameTextures textures = LoadTextures();
    Game::StationView view(textures);
    Game::BattleSnapshot state;
    state.isDocked = true;
    const auto click = [&](const Game::ScreenArea& _area) { return view.Step(state, _area.Middle(), true).action; };
    const Game::ScreenArea board = Game::StationView::AreaOfSwitchboard();
    for (const Game::Power power : {Game::Power::Emergency, Game::Power::BreakerAboard, Game::Power::Full})
    {
      state.story.power = power;
      static_cast<void>(click(Game::StationView::AreaOf(Game::Room::Quarters)));
      const bool isLit = power == Game::Power::Full;
      Assert::IsTrue(click(Game::StationView::AreaOfThing(Game::Word::MadeBeds)) ==
                     (isLit ? Game::StoryAction::Look : Game::StoryAction::None));
      Assert::IsTrue(click(board) != Game::StoryAction::Repair); // That is in another room.
      static_cast<void>(click(Game::StationView::AreaOf(Game::Room::Hangar)));
      Assert::IsTrue(click(Game::StationView::AreaOfThing(Game::Word::Fire)) == Game::StoryAction::Look);
      const bool canRepair = power == Game::Power::BreakerAboard;
      Assert::IsTrue(click(board) == (canRepair ? Game::StoryAction::Repair : Game::StoryAction::None));
      Assert::IsTrue((view.Text() == Game::RepairText()) == canRepair);
      Assert::IsFalse(view.Build(state, {320, 180}).empty());
    }
  }

  TEST_METHOD(WhoeverWantsPartsCanBeGivenThem)
  {
    const Game::GameTextures textures = LoadTextures();
    Game::StationView view(textures);
    Game::BattleSnapshot state;
    state.isDocked = true;
    state.story.power = Game::Power::Full;
    state.story.Learn(Game::Word::Coils);
    state.storedParts = {{2, 0, 0}};
    const auto click = [&](const Game::ScreenArea& _area) { return view.Step(state, _area.Middle(), true); };
    const auto pay = [&] { return click(Game::StationView::AreaToPay()); };
    static_cast<void>(click(Game::StationView::AreaOf(Game::Person::Marrow)));
    Assert::IsTrue(pay().action == Game::StoryAction::None); // Nobody knows yet what Marrow wants.
    state.story.Ask(Game::Person::Marrow, Game::Word::Coils);
    Assert::IsTrue(pay().action == Game::StoryAction::None); // A servo is missing.
    state.storedParts = {{2, 1, 0}};
    static_cast<void>(click(Game::StationView::AreaOf(Game::Person::Renn)));
    Assert::IsTrue(pay().action == Game::StoryAction::None);
    static_cast<void>(click(Game::StationView::AreaOf(Game::Person::Marrow)));
    Assert::IsFalse(view.Build(state, Game::StationView::AreaToPay().Middle()).empty());
    const Game::StoryCommand command = pay();
    Assert::IsTrue(command.action == Game::StoryAction::Pay && command.person == Game::Person::Marrow);
    Assert::IsTrue(view.Text() == Game::PaidText(Game::Person::Marrow));
  }

  TEST_METHOD(AStoryFromBeforeThePartsGoesOn)
  {
    const std::optional<Game::Story> story =
      Game::ReadStoryText("{\"version\": 2, \"power\": 3, \"caller\": 3, \"lineCount\": 2, \"words\": 48, \"askedInes\": 16, "
                          "\"askedRenn\": 0, \"askedSuri\": 32, \"askedMarrow\": 0}");
    Game::Story shared = story.value_or(Game::Story{});
    Assert::IsTrue(shared.caller == Game::CallerState::WithSuri && !shared.isCallerShared && shared.lineCount == 2);
    shared.Learn(Game::Word::Coils);
    shared.Ask(Game::Person::Ines, Game::Word::Coils);
    shared.isCallerShared = true;
    Assert::IsTrue(Game::ReadStoryText(Game::WriteStoryText(shared)) == shared);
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
    const std::optional<Game::Story> lit = Game::ReadStoryText(textOf(1, 5));
    Assert::IsTrue(lit.has_value() && lit->power == Game::Power::Full && lit->HasAsked(Game::Person::Ines, Game::Word::DutyList));
    const std::optional<Game::Story> dark = Game::ReadStoryText(textOf(0, 0));
    Assert::IsTrue(dark.has_value() && *dark == Game::Story{});
    for (const Game::Power power : {Game::Power::Emergency, Game::Power::BreakerAboard})
    {
      Game::Story story;
      story.power = power;
      Assert::IsTrue(Game::ReadStoryText(Game::WriteStoryText(story)) == story);
    }
  }

  TEST_METHOD(TheStorySurvivesTheFileAndABrokenOneBeginsAgain)
  {
    Game::Story story = FullStory();
    story.caller = Game::CallerState::WithSuri;
    story.Learn(Game::Word::FirstLine);
    story.lineCount = 3;
    story.Ask(Game::Person::Suri, Game::Word::Caller);
    const std::string text = Game::WriteStoryText(story);
    Assert::IsTrue(Game::ReadStoryText(text) == story);
    Assert::IsFalse(Game::ReadStoryText(text.substr(0, text.size() / 2)).has_value());
    Assert::IsFalse(Game::ReadStoryText("{}").has_value());
    story.lineCount = Game::LINE_COUNT + 1;
    Assert::IsFalse(Game::ReadStoryText(Game::WriteStoryText(story)).has_value());
  }

  TEST_METHOD(TheTaskFollowsTheStory)
  {
    Game::BattleSnapshot state;
    state.outcome = Game::Outcome::Fighting;
    Assert::IsTrue(Game::StoryQuest(state).contains("dark") && Game::StoryPrompt(state).contains("generator"));
    state.story.power = Game::Power::Emergency;
    Assert::IsTrue(Game::StoryQuest(state).contains("Find a breaker") && Game::StoryPrompt(state).contains("inside"));
    state.ship.flight.position = Game::BREAKER_PLACE;
    Assert::IsTrue(Game::StoryPrompt(state).contains("breaker") && Game::StoryCallout(state).contains("breaker"));
    state.story.power = Game::Power::BreakerAboard;
    Assert::IsTrue(Game::StoryQuest(state).contains("home") && Game::StoryPrompt(state).empty());
    state.ship.flight.position = {};
    state.story.power = Game::Power::Full;
    Assert::IsTrue(Game::StoryQuest(state).empty() && Game::StoryPrompt(state).contains("inside"));
    state.story.caller = Game::CallerState::Floating;
    state.callerPlace = {800.0F, 0.0F};
    Assert::IsTrue(Game::StoryQuest(state).contains("left behind"));
    state.ship.flight.position = {780.0F, 0.0F};
    Assert::IsTrue(Game::StoryPrompt(state).contains("take"));
    state.story.caller = Game::CallerState::Aboard;
    Assert::IsTrue(Game::StoryQuest(state).contains("home") && Game::StoryPrompt(state).empty());
    state.scenario = Game::Scenario::FightOnly;
    Assert::IsTrue(Game::StoryQuest(state).empty() && Game::StoryPrompt(state).empty() && Game::StoryCallout(state).empty());
  }
};

} // namespace GameAppTests
