#include "pch.h"

#include "FirstEvening.h"
#include "GameTextures.h"
#include "StationView.h"
#include "StoryRecord.h"
#include "StoryTexts.h"
#include "Warren.h"
#include "WorkshopView.h"
#include "TestTexts.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace Neuron;

namespace GameAppTests
{

  namespace
  {

    /// All that can be known with the caller still on board.
    Story FullStory()
    {
      Story story;
      story.power = Power::Full;
      story.hasReadLog = true;
      story.raiderCount = MOST_RAIDERS;
      story.caller = CallerState::Aboard;
      story.words = static_cast<std::uint8_t>(~(1U << static_cast<unsigned>(Word::FirstLine)));
      story.Ask(Person::Marrow, Word::Coils);
      return story;
    }

    /// The first evening is over, and nobody has found a caller yet.
    Story StoryAfterTheEvening()
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      story.raiderCount = 1;
      story.hasReadLog = true;
      return story;
    }

  } // namespace

  TEST_CLASS(StationViewTests)
  {
  public:
    TEST_METHOD(EverybodyHasTheirOwnAnswerToEveryWordAndEveryTextFits)
    {
      const GameTextures textures = LoadTextures();
      const Alphabet large = MeasureAlphabet(textures.images[0], LARGE_GLYPHS, 3);
      constexpr std::int32_t BESIDE_A_PORTRAIT = 254;
      constexpr std::int32_t WHOLE_WIDTH = 308;
      constexpr std::size_t MOST_LINES = 4;
      const auto isDrawn = [&](std::string_view _text) { return CanWrite(large, _text); };
      const auto fits = [&](std::string_view _text, std::int32_t _width)
      {
        const std::vector<std::string_view> lines = WrapText(large, _text, _width);
        const bool isNarrow = std::ranges::all_of(lines, [&](std::string_view _line) { return TextWidth(large, _line) <= _width; });
        Assert::IsTrue(!_text.empty() && lines.size() <= MOST_LINES && isNarrow && isDrawn(_text),
                       std::wstring(_text.begin(), _text.end()).c_str());
      };
      InEveryLanguage(
        [&]
        {
          std::vector<std::string_view> answers;
          for (std::size_t person = 0; person < PERSON_COUNT; ++person)
          {
            const auto who = static_cast<Person>(person);
            fits(GreetingOf(who), BESIDE_A_PORTRAIT);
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
          const auto sceneFits = [&](std::span<const Spoken> _scene)
          {
            Assert::IsFalse(_scene.empty());
            for (const Spoken& spoken : _scene)
            {
              fits(spoken.text, spoken.speaker.has_value() ? BESIDE_A_PORTRAIT : WHOLE_WIDTH);
            }
          };
          sceneFits(UnloadedScene());
          sceneFits(GivingScene(Person::Suri));
          sceneFits(GivingScene(Person::Renn));
          for (std::size_t step = 0; step <= static_cast<std::size_t>(StoryStep::WithCaller); ++step)
          {
            sceneFits(SceneOf(static_cast<StoryStep>(step)));
          }
          for (const Story& story : {Story{}, FullStory()})
          {
            for (std::size_t room = 0; room < ROOM_COUNT; ++room)
            {
              fits(SightOf(static_cast<Room>(room), story), WHOLE_WIDTH);
            }
          }
          for (std::size_t thing = 0; thing < THING_COUNT; ++thing)
          {
            sceneFits(ClueOf(static_cast<Word>(thing)));
          }
          constexpr std::int32_t NOTEBOOK_COLUMN = 224;
          for (std::size_t i = 0; i < WORD_COUNT; ++i)
          {
            Assert::IsTrue(TextWidth(large, NoteOf(static_cast<Word>(i))) <= NOTEBOOK_COLUMN);
          }
          for (std::size_t i = 0; i < LINE_COUNT; ++i)
          {
            Assert::IsTrue(isDrawn(RaiderLine(i, 0)) && isDrawn(RaiderLine(i, 100)));
            Assert::IsTrue(TextWidth(large, RaiderLine(i, 0)) <= NOTEBOOK_COLUMN);
          }
        });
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
      state.story = FullStory();
      state.story.caller = CallerState::WithSuri;
      Assert::IsTrue(view.Step(state, {0, 0}, true).action == StoryAction::None);
      Assert::IsFalse(view.Text().empty());
      const auto click = [&](const ScreenArea& _area) { return view.Step(state, _area.Middle(), true); };

      for (std::size_t i = 0; i < THING_COUNT; ++i)
      {
        const auto thing = static_cast<Word>(i);
        Assert::IsTrue(click(StationView::AreaOf(RoomOf(thing))).action == StoryAction::None);
        const StoryCommand look = click(StationView::AreaOfThing(thing));
        Assert::IsTrue(look.action == StoryAction::Look && look.word == thing);
        Assert::IsTrue(view.Text() == ClueOf(thing).front().text);
        while (view.HasMoreToSay())
        {
          static_cast<void>(click(StationView::AreaOf(Room::Stores)));
        }
      }
      state.story = FullStory();
      static_cast<void>(click(StationView::AreaOf(Room::Hangar)));
      Assert::IsFalse(view.WantsFitting());
      state.story.caller = CallerState::WithSuri;
      Assert::IsTrue(click(StationView::AreaOfFitting(state.story)).action == StoryAction::None && view.WantsFitting());
      static_cast<void>(click(StationView::AreaOf(Room::Quarters)));
      static_cast<void>(click(StationView::AreaOfFitting(state.story))); // The ship does not stand in there.
      Assert::IsFalse(view.WantsFitting());
      state.story.caller = CallerState::Aboard;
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
        for (std::size_t i = 1; i < GivingScene(receiver).size(); ++i)
        {
          Assert::IsTrue(view.HasMoreToSay());
          static_cast<void>(click(StationView::AreaOf(Room::Stores)));
        }
        Assert::IsFalse(view.HasMoreToSay());
      }
      state.story.caller = CallerState::WithRenn; // It is gone, and so is what gives it away.
      Assert::IsTrue(click(StationView::AreaToGive(Person::Suri)).action == StoryAction::None);
      Assert::IsTrue(lastWord.topLeft.y + lastWord.size.y < StationView::AreaToGive(Person::Suri).topLeft.y - 10);
      Assert::IsFalse(view.Build(state, {320, 180}).empty());

      state.isDocked = false; // Outside, the same place on the screen means something else.
      Assert::IsTrue(click(StationView::AreaOf(Person::Suri)).action == StoryAction::None);
    }

    TEST_METHOD(EachStepShowsOnlyWhatCanBeUsed)
    {
      Story story;
      for (const Power power : {Power::Dark, Power::Emergency, Power::BreakerAboard, Power::Full})
      {
        story.power = power;
        Assert::IsTrue(StationView::IsScene(story) && !StationView::IsCrewShown(story) && !StationView::CanFit(story));
      }
      story = StoryAfterTheEvening();
      Assert::IsTrue(!StationView::IsScene(story) && !StationView::IsCrewShown(story) && StationView::CanFit(story));
      story.caller = CallerState::Aboard;
      Assert::IsTrue(StationView::IsCrewShown(story) && !StationView::CanFit(story));
      story.caller = CallerState::WithRenn;
      Assert::IsTrue(StationView::IsCrewShown(story) && StationView::CanFit(story));
    }

    TEST_METHOD(OnTheFirstEveningEveryClickGoesOn)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      const auto clickOn = [&](const DirectX::XMINT2& _pixel)
      {
        Assert::IsFalse(view.Build(state, _pixel).empty());
        return view.Step(state, _pixel, true).action;
      };
      const auto click = [&] { return clickOn({320, 180}); };
      const auto read = [&]
      {
        for (int i = 0; i < 3; ++i)
        {
          Assert::IsTrue(click() == StoryAction::None); // Beside the paper nothing happens.
        }
        Assert::IsTrue(clickOn(AreaToRead(state.story).Middle()) == StoryAction::None); // Now it can be read.
        Assert::IsTrue(click() == StoryAction::None);                                   // And now Ines speaks.
        Assert::IsTrue(click() == StoryAction::GoOn);
      };
      state.isDocked = true;
      state.story.power = Power::Full;
      Assert::IsTrue(click() == StoryAction::None); // The click that came in with the ship.
      read();
      state.isDocked = false;
      static_cast<void>(click());
      state.isDocked = true;
      state.story.Learn(Word::MadeBeds);
      state.story.raiderCount = 1;
      Assert::IsTrue(click() == StoryAction::None);
      read();
    }

    TEST_METHOD(TheBedsAreQuietForAMomentAndAKeyAlsoGoesOn)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.isDocked = true;
      state.story.power = Power::Full;
      const auto wait = [&](float _seconds)
      {
        state.elapsedSeconds += _seconds;
        static_cast<void>(view.Step(state, {}, false));
        return view.Build(state, {320, 180}).size();
      };
      const std::size_t quiet = wait(0.0F);
      Assert::AreEqual(quiet, wait(1.0F));
      Assert::IsTrue(wait(5.0F) > quiet + 20); // Ines calls out.
      int keys = 0;
      while (view.Step(state, {}, false, true).action != StoryAction::GoOn)
      {
        Assert::IsTrue(++keys < 5);
      }
      Assert::AreEqual(2, keys);
    }

    TEST_METHOD(WhatWasBroughtHomeIsShownBeforeTheHangar)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.story = StoryAfterTheEvening();
      state.finds[2].state = FindState::Carried;
      state.finds[4].state = FindState::Carried;
      const auto step = [&](bool _isClicked)
      {
        Assert::IsTrue(view.Step(state, {320, 180}, _isClicked).action == StoryAction::None);
        return view.Build(state, {320, 180}).size();
      };
      static_cast<void>(step(false));
      Assert::IsFalse(view.IsHaulShown());
      state.isDocked = true;
      state.hangarVisits = 1;
      state.finds[2].state = FindState::Stored;
      state.finds[4].state = FindState::Stored;
      const std::size_t first = step(false);
      Assert::IsTrue(view.IsHaulShown() && !view.WantsFitting());
      state.elapsedSeconds += 10.0F;
      Assert::IsTrue(step(false) > first); // One thing after the other.
      static_cast<void>(step(true));
      Assert::IsTrue(!view.IsHaulShown() && view.WantsFitting());
      static_cast<void>(step(false));
      Assert::IsTrue(!view.Brought().has_value());                                         // That was the last click.
      Assert::IsTrue(!view.IsHaulShown() && !view.WantsFitting() && !view.HasMoreToSay()); // Nobody tells to press H any more.
    }

    TEST_METHOD(AfterTheFirstEveningThereIsOnlyTheShipToFit)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.isDocked = true;
      state.story = StoryAfterTheEvening();
      state.finds[0].state = FindState::Stored;
      const auto click = [&](const ScreenArea& _area) { return view.Step(state, _area.Middle(), true).action; };
      static_cast<void>(click(StationView::AreaOfFitting(state.story)));
      Assert::IsTrue(view.Text() == SceneOf(StoryStep::Open).front().text && view.HasMoreToSay());
      static_cast<void>(click(StationView::AreaOfFitting(state.story))); // Somebody speaks, so that only goes on.
      Assert::IsTrue(view.Text() == UnloadedScene().front().text && !view.WantsFitting());
      for (const ScreenArea& nothing : {StationView::AreaOf(Room::Quarters), StationView::AreaOf(Person::Suri),
                                        StationView::AreaOfThing(Word::Fire), StationView::AreaOf(Word::MadeBeds, state.story)})
      {
        Assert::IsTrue(click(nothing) == StoryAction::None && view.Text() == UnloadedScene().front().text);
        Assert::IsTrue(view.ShownRoom() == Room::Hangar);
      }
      Assert::IsTrue(click(StationView::AreaOfFitting(state.story)) == StoryAction::None && view.WantsFitting());
      Assert::IsFalse(view.Build(state, {320, 180}).empty());
    }

    TEST_METHOD(TheStationAlwaysSaysWhatComesNext)
    {
      const GameTextures textures = LoadTextures();
      const Alphabet large = MeasureAlphabet(textures.images[0], LARGE_GLYPHS, 3);
      constexpr std::int32_t BEHIND_THE_LABEL = 262;
      BattleSnapshot state;
      const auto says = [&](std::string_view _part)
      {
        const std::string goal = StationGoal(state);
        Assert::IsTrue(goal.contains(_part) && TextWidth(large, goal) <= BEHIND_THE_LABEL, std::wstring(goal.begin(), goal.end()).c_str());
      };
      state.story = StoryAfterTheEvening();
      says("bring home");
      state.finds[0].state = FindState::Stored;
      says("Press H");
      state.finds[0].state = FindState::Fitted;
      says("show you the way");
      state.story.trail = Trail::KeyAboard; // The ship was lost, for example, and the key was not.
      says("where the Raiders hide");
      const std::string_view before = QuestionOf(state);
      state.story.trail = Trail::CourierSent;
      says("bring home");
      Assert::IsTrue(QuestionOf(state) != before); // There is no more story yet, and it says so.
      state.finds.fill({.state = FindState::Fitted});
      state.finds[static_cast<std::size_t>(FindKind::HeatStore)] = {}; // That one was never outside.
      says("All finds are home");
      state.finds = {};
      state.finds[0].state = FindState::Fitted;
      state.story.caller = CallerState::Aboard;
      says("Give the caller");
      state.story.caller = CallerState::WithSuri;
      state.story.lineCount = 1;
      state.finds[0].state = FindState::Stored;
      says("Press H");
      state.finds[0].state = FindState::Fitted;
      says("Lure a Raider");
      state.story.Learn(Word::Coils);
      says("Ask Ines and Marrow");
      state.story.Ask(Person::Ines, Word::Coils);
      says("Lure a Raider");
      state.story.lineCount = LINE_COUNT;
      says("bring home");
    }

    TEST_METHOD(WhoeverWantsPartsCanBeGivenThem)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.isDocked = true;
      state.story = StoryAfterTheEvening();
      state.story.caller = CallerState::WithSuri;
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

    TEST_METHOD(AStoryFromBeforeTheCountKeepsItsCaller)
    {
      // Then the first Raider left the caller.
      const auto countOf = [](int _caller, int _words)
      {
        const std::optional<Story> story = ReadStoryText(
          std::format("{{\"version\": 3, \"power\": 3, \"caller\": {}, \"lineCount\": 0, \"words\": {}, \"isCallerShared\": 0, "
                      "\"askedInes\": 0, \"askedRenn\": 0, \"askedSuri\": 0, \"askedMarrow\": 0}}",
                      _caller, _words));
        Assert::IsTrue(story.has_value());
        return story->raiderCount;
      };
      Assert::IsTrue(countOf(2, 31) == MOST_RAIDERS && countOf(0, 15) == 0);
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

    TEST_METHOD(AStoryFromBeforeTheWallIsPastItWhenItHadTheKey)
    {
      Story story = FullStory();
      const auto readAsBefore = [&](int _trail)
      {
        std::string text = WriteStoryText(story);
        const auto put = [&](std::string_view _name, std::string_view _before, int _number)
        {
          const std::string old = std::format("\"{}\": {}", _name, _before);
          Assert::IsTrue(text.contains(old));
          text.replace(text.find(old), old.size(), std::format("\"{}\": {}", _name, _number));
        };
        put("version", "9", 8);
        put("trail", std::to_string(static_cast<int>(story.trail)), _trail);
        const std::optional<Story> read = ReadStoryText(text);
        Assert::IsTrue(read.has_value());
        return read->trail;
      };
      Assert::IsTrue(readAsBefore(0) == Trail::None && readAsBefore(2) == Trail::WarrenSeen);
      Assert::IsTrue(readAsBefore(3) == Trail::KeyAboard && readAsBefore(9) == Trail::CourierSent);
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

    TEST_METHOD(TheBoxAlwaysSaysTheOneThingToDo)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      const auto asks = [&](std::string_view _action, std::string_view _arrow)
      {
        const EveningText text = EveningOutside(state, {});
        Assert::IsTrue(IsLedByTheHand(state) && !text.line.empty() && text.action.contains(_action),
                       std::wstring(text.action.begin(), text.action.end()).c_str());
        const std::optional<EveningGoal> goal = EveningGoalOf(state);
        Assert::IsTrue((goal.has_value() ? goal->name : std::string_view{}) == _arrow);
      };
      state.ship.flight.position = {330.0F, 330.0F};
      asks("W: fly", "Outpost");
      Assert::IsFalse(EveningOutside(state, {}).face.has_value()); // An order from far away.
      state.ship.flight.position = {100.0F, 100.0F};
      asks("Let go of W", "Outpost");
      Assert::IsTrue(EveningOutside(state, {}).face == Person::Ines);
      state.ship.flight.position = DOCK_PLACE;
      asks("Hold F: start the generator", "Outpost");
      state.story.power = Power::Emergency;
      asks("to the wreck", "Wreck");
      state.ship.flight.position = {BREAKER_PLACE.x + 100.0F, BREAKER_PLACE.y};
      asks("Stop beside it", "Breaker");
      state.ship.flight.position = BREAKER_PLACE;
      asks("Hold F: take the breaker", "Breaker");
      state.story.power = Power::BreakerAboard;
      asks("home", "Outpost");
      state.ship.flight.position = DOCK_PLACE;
      asks("Hold F: put the breaker in", "Outpost");
      state.story.power = Power::Full;
      asks("Hold F: go inside", "Outpost");
      state.story.Learn(Word::MadeBeds);
      asks("Stay", "");
      state.contacts[0].state = ContactState::Seen;
      asks("1: attack it", "");
      EveningFight fight{.isAttacking = true, .targetIndex = 0, .advice = {}};
      Assert::IsTrue(EveningOutside(state, fight).action.contains("nose"));
      fight.advice = "A: turn left to it";
      Assert::IsTrue(EveningOutside(state, fight).action == fight.advice);
      state.contacts[0].castFraction = 0.5F;
      Assert::IsTrue(EveningOutside(state, fight).action.contains("E: jam")); // That cannot wait.
      state.ship.abilities.jamSeconds = 5.0F;
      Assert::IsTrue(EveningOutside(state, fight).action == fight.advice); // Nobody is told to press what does nothing.
      state.ship.abilities.jamSeconds = 0.0F;
      state.contacts[0].castFraction = 0.0F;
      state.contacts[0].isOpen = true;
      Assert::IsTrue(EveningOutside(state, fight).line.contains("open"));
      state.marks.push_back({});
      Assert::IsTrue(EveningOutside(state, fight).action.contains("Space"));
      state.marks.clear();
      state.contacts[0].state = ContactState::Destroyed;
      state.story.raiderCount = 1;
      asks("Hold F: go inside", "Outpost");
      state.story.hasReadLog = true;
      asks("to the wreck", "Wreck");
      for (std::size_t i = 0; i < WRECK_FIND_COUNT; ++i)
      {
        state.finds[i] = {.state = FindState::Floating, .position = FIND_PLACES[i]};
      }
      state.ship.flight.position = {WRECK_PLACE.x - 150.0F, WRECK_PLACE.y};
      asks("Stop beside one", "Wreck");
      state.ship.flight.position = FIND_PLACES[0];
      asks("Hold F: take it", TextOf(FindKind::Scanner).name);
      Assert::IsTrue(EveningOutside(state, {}).line.contains("slower we fly")); // Before it is taken.
      state.ship.flight.velocity.x = WORK_SPEED_UNITS_PER_SECOND;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::PromptStop));
      state.ship.flight.velocity = {};
      state.ship.sinceHurtSeconds = 0.1F;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::PromptRecover));
      state.ship.sinceHurtSeconds = 1.0F;
      state.finds[0].state = FindState::Carried;
      state.ship.holdCount = 1;
      asks("home", "Outpost");
      state.ship.flight.position = FIND_PLACES[1];
      asks("take it, or fly home", "Outpost");
      Assert::IsTrue(EveningOutside(state, {}).line.contains("make us slower"));
      state.contacts[1].state = ContactState::LastKnown;
      state.ship.flight.position = {600.0F, -500.0F};
      Assert::IsTrue(EveningOutside(state, {}).line.contains("heard"));
      state.contacts[1].state = ContactState::Seen;
      asks("1: attack it, or fly home", "Outpost");
      state.contacts[1].level = 5;
      asks("yellow arrow home", "Outpost"); // Nobody is sent into a fight that cannot be won.
      state.contacts[1] = {};
      state.ship.flight.position = DOCK_PLACE;
      asks("Hold F: unload", "Outpost");
      state.ship.holdCount = 0;
      state.finds[0] = {.state = FindState::Floating, .position = {500.0F, 0.0F}};
      asks("to it", "Left behind");
      state.finds[0].state = FindState::Stored;
      asks("", "Raiders");
      state.story.trail = Trail::CourierSent;
      asks("go inside", "Outpost");
      state.story.secondShip = {.isLookedAt = true, .isDone = {true, true, true, true}, .hasChosen = true};
      Assert::IsFalse(IsLedByTheHand(state)); // From here the commander decides.
      state.story = {};
      state.scenario = Scenario::FightOnly;
      Assert::IsFalse(IsLedByTheHand(state));
    }

    TEST_METHOD(TheBoxShowsTheWayToTheRaidersAndBack)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.finds[0].state = FindState::Stored;
      EveningFight fight;
      const auto asks = [&](std::string_view _action, std::string_view _arrow)
      {
        const EveningText text = EveningOutside(state, fight);
        const std::optional<EveningGoal> goal = EveningGoalOf(state);
        Assert::IsTrue(IsLedByTheHand(state) && text.face == Person::Ines && text.action.contains(_action),
                       std::wstring(text.action.begin(), text.action.end()).c_str());
        Assert::IsTrue((goal.has_value() ? goal->name : std::string_view{}) == _arrow);
      };
      asks("Fly to the Raiders", "Raiders");
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen};
      asks("1: attack one", "");
      state.contacts[0].isRunningHome = true;
      fight = {.isAttacking = true, .targetIndex = 0, .advice = {}};
      asks("1: stop shooting", "");
      state.marks.push_back({});
      asks("1: stop shooting", ""); // This matters more than the other one.
      state.marks.clear();
      fight = {};
      asks("Follow it", "");
      state.contacts[0].state = ContactState::LastKnown;
      asks("yellow arrow", "Raiders");
      // The commander was too slow.
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Destroyed};
      asks("Fly to the Raiders", "Raiders");
      state.contacts[1].state = ContactState::Destroyed;
      asks("Wait here", "");
      state.contacts = {};

      state.story.trail = Trail::RaiderGotAway;
      asks("yellow arrow", "Raiders");
      state.ship.holdCount = 1;
      asks("unload", "Outpost"); // First that goes home.
      state.ship.holdCount = 0;
      state.story.trail = Trail::WarrenSeen;
      asks("yellow arrow", "Raiders");
      Assert::IsTrue(WaysToChoose(state).empty());
      state.ship.flight.position = WarrenPlace(0.0F, -400.0F);
      asks("left or right", "");
      Assert::AreEqual(WARREN_WAY_COUNT, WaysToChoose(state).size());
      state.ship.flight.position = WARREN_WAYS[0][1];
      asks("wait until it has passed", "Key");
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Destroyed};
      asks("wait until it has passed", "Key"); // That one was destroyed somewhere else.
      state.contacts[0].position = WARREN_WAYS[0][2];
      asks("yellow arrow", "Key");
      state.ship.flight.position = WARREN_WAYS[1][1];
      asks("strike first", "Key");
      state.ship.flight.position = KEY_PLACE;
      asks("Hold F: take the key", "Key");
      state.story.trail = Trail::KeyAboard;
      asks("the way we came", "Outpost");
      state.ship.flight.position = {300.0F, -300.0F};
      asks("home", "Outpost");
      state.ship.flight.position = DOCK_PLACE;
      asks("Hold F: go inside", "Outpost");
    }

    TEST_METHOD(TheBoxLeadsToTheCourierAndHomeWithIt)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::ListRead;
      state.finds[0].state = FindState::Stored;
      EveningFight fight;
      const auto asks = [&](std::string_view _line, std::string_view _action, std::string_view _arrow)
      {
        const EveningText text = EveningOutside(state, fight);
        const std::optional<EveningGoal> goal = EveningGoalOf(state, fight.fetchesHeatStore);
        Assert::IsTrue(IsLedByTheHand(state) && text.face == Person::Ines && text.line.contains(_line) && text.action.contains(_action),
                       std::wstring(text.action.begin(), text.action.end()).c_str());
        Assert::IsTrue((goal.has_value() ? goal->name : std::string_view{}) == _arrow);
      };
      Assert::IsTrue(EveningOutside(state, fight).action.contains("open the map") && EarthToShow(state, false).has_value());
      Assert::IsTrue(EveningOnMap(state).has_value() && CourierOnMap(state).has_value());
      fight.hasSeenMap = true;
      Assert::IsFalse(EarthToShow(state, true).has_value());
      asks("dark", "yellow arrow", "Courier, 03:52");
      // Any of the three can be it, so no arrow says which one.
      state.ship.flight.position = {WRECKS_PLACE.x, WRECKS_PLACE.y + 165.0F};
      asks("Three wrecks", "Tab", "");
      fight.wrecksLookedAt = 0b111;
      asks("Three wrecks", "stop beside", "");
      state.ship.flight.position = DRIFTING_WRECK_PLACES[1];
      asks("Not this one", "Tab", "");
      state.ship.flight.position = DRIFTING_WRECK_PLACES[0];
      asks("There you are", "Hold F: look inside", "");
      Assert::IsFalse(IsLetterShown(state));
      state.story.trail = Trail::LetterFound;
      Assert::IsTrue(IsLetterShown(state));
      asks("The pilot", "F: put the letter away", "");
      fight.hasReadLetter = true;
      constexpr auto HEAT_STORE = static_cast<std::size_t>(FindKind::HeatStore);
      state.courier = {.state = CourierState::Adrift, .position = DRIFTING_WRECK_PLACES[0]};
      Assert::IsFalse(IsHeatStoreAtHome(state)); // It is not found yet, so there is nothing to fetch.
      asks("will glow", "Hold F: tow", "");
      state.finds[HEAT_STORE].state = FindState::Stored;
      Assert::IsTrue(IsHeatStoreAtHome(state) && IsBesideCourier(state));
      fight.fetchesHeatStore = true;
      asks("will glow", "Or hold F", "Outpost");
      state.ship.flight.position = {200.0F, -700.0F};
      asks("at home", "home", "Outpost");
      fight.fetchesHeatStore = false; // They were at home, with or without it.
      asks("We have the letter", "yellow arrow", "Courier, 03:52");
      state.ship.flight.position = DRIFTING_WRECK_PLACES[0];
      state.finds[HEAT_STORE].state = FindState::Fitted;
      state.ship.fitted.Add(FindKind::HeatStore);
      Assert::IsFalse(IsHeatStoreAtHome(state));
      asks("Good thing", "Hold F: tow", "");
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen};
      Assert::IsFalse(IsLetterShown(state)); // Nobody reads a letter now.
      state.contacts = {};

      state.story.trail = Trail::CourierTowed;
      state.courier.state = CourierState::Towed;
      state.ship.flight.position = {200.0F, -700.0F};
      asks("The ring", "home", "Outpost");
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {50.0F, -700.0F}};
      state.ship.heat = 50.0F;
      asks("see nothing", "outside the ring", "Outpost");
      state.contacts[0].noticeFraction = 1.0F;
      asks("Too close", "F: let go", "Outpost");
      state.ship.fitted = {};
      asks("Company", "F: let go", "Outpost");
      state.contacts[0].noticeFraction = 0.0F; // They are about to see it.
      asks("Company", "F: let go", "Outpost");
      state.courier = {.state = CourierState::Adrift, .position = {220.0F, -800.0F}};
      asks("still floating", "1: attack one", "Courier, 03:52"); // Nobody is sent out of the middle of a fight.
      state.contacts = {};
      asks("still floating", "yellow arrow", "Courier, 03:52");
      state.ship.flight.position = state.courier.position;
      asks("Right where", "Hold F: tow", "");
      state.courier.state = CourierState::Towed;
      state.ship.flight.position = DOCK_PLACE;
      asks("The ring", "Hold F: go inside", "Outpost");

      state.story.trail = Trail::CourierSent;
      state.courier.state = CourierState::Leaving;
      asks("ten months ago", "find our forty", "");
      Assert::IsTrue(EarthToShow(state, true).has_value());
      state.courier.state = CourierState::Nowhere;
      Assert::IsFalse(EarthToShow(state, true).has_value());
      asks("isn't alone", "go inside", "Outpost"); // The drone brought something while nobody looked.
    }

    TEST_METHOD(AClickOnTheCourierSendsItOff)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::CourierTowed;
      static_cast<void>(view.Step(state, {1, 1}, false));
      state.isDocked = true;
      state.hangarVisits = 1;
      state.story.trail = Trail::CourierHome;
      static_cast<void>(view.Step(state, {1, 1}, false));
      Assert::IsTrue(StationView::IsScene(state.story) && !view.Build(state, {320, 180}).empty());
      Assert::IsTrue(view.Step(state, {1, 1}, true).action == StoryAction::None); // Beside it.
      Assert::IsTrue(view.Step(state, {320, 186}, true).action == StoryAction::GoOn);
    }

    TEST_METHOD(TheBoxFollowsWhatTheRamNeeds)
    {
      BattleSnapshot state;
      state.scenario = Scenario::Salvage;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::CourierSent;
      SecondShip& ram = state.story.secondShip;
      const auto asks = [&](std::string_view _line, std::string_view _action)
      {
        const EveningText text = EveningOutside(state, {});
        Assert::IsTrue(IsLedByTheHand(state) && text.face == Person::Ines && text.line.contains(_line) && text.action.contains(_action),
                       std::wstring(text.action.begin(), text.action.end()).c_str());
      };
      const auto leadsTo = [&](const std::vector<std::string_view>& _names)
      {
        Assert::IsTrue(std::ranges::equal(RepairGoalsOf(state), _names, {}, &EveningGoal::name));
        // Never two things at once: either what to find, or the way home.
        Assert::IsTrue(EveningGoalOf(state).has_value() == _names.empty());
      };
      state.ship.flight.position = {300.0F, -200.0F};
      asks("isn't alone", "yellow arrow");
      leadsTo({});

      ram.isLookedAt = true;
      asks("Start anywhere", "yellow arrows");
      leadsTo({"Ice", "Raiders", "Guards of the Warren"});
      state.ship.flight.position = {ICE_PLACE.x - 200.0F, ICE_PLACE.y};
      asks("The pale one is ice", "Stop beside");
      state.ship.flight.position.x = ICE_PLACE.x - ICE_REACH_UNITS + 5.0F;
      asks("The pale one is ice", "Hold F: cut");

      ram.isIceAboard = true;
      state.ship.flight.position = {300.0F, -200.0F};
      state.contacts[0] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .cargo = PartsCarriedBy(RaiderKind::Lurker, false)};
      asks("The quick one", "Tab");
      state.contacts[1] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .cargo = PartsCarriedBy(RaiderKind::Ram, false)};
      asks("The quick one needs coils to stay cold. The heavy one", "Tab");
      state.contacts = {};
      state.ship.flight.position = {0.0F, 0.0F};
      ram.isIceAboard = false;
      ram.isDone = {false, true, true, true};
      asks("more of a ship", "Next: ice"); // And not that it needs all of it.
      ram.isIceAboard = true;
      ram.isDone = {};
      state.ship.flight.position = {300.0F, -200.0F};
      state.piles = {{.position = {320.0F, -200.0F}, .parts = PartsCarriedBy(RaiderKind::Lurker, false)}};
      asks("Pick it up", "Hold F: take it");
      leadsTo({"Parts"});
      state.piles = {{.position = {320.0F, -200.0F}, .parts = PartsFor(RamSection::Cooling)}};
      ram.isDone[static_cast<std::size_t>(RamSection::Cooling)] = true; // Nobody is sent for what nobody needs.
      asks("goes straight in", "yellow arrow");
      state.piles.clear();

      ram = {.isLookedAt = true, .isDone = {true, true, true, true}};
      asks("one thing is left to choose", "yellow arrow");
      ram.hasChosen = true;
      Assert::IsFalse(IsLedByTheHand(state));
      ram.flown = state.ship.kind = OwnShip::RamWithCallSign;
      asks("one of theirs", "wherever you want");
      state.contacts[0] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .isFooled = true};
      asks("Nobody even looks", "then they all know");
      Assert::IsTrue(EveningOutside(state, {.isAttacking = true, .advice = {}}).action.contains("hold your fire"));
      state.contacts[0].isFooled = false;
      asks("Now they know", "attack");
    }

    TEST_METHOD(TheWorkshopShowsWhatIsMissingAndThenTheShips)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::CourierSent;
      SecondShip& ram = state.story.secondShip;
      static_cast<void>(view.Step(state, {1, 1}, false));
      state.isDocked = true;
      state.hangarVisits = 1;
      const auto click = [&](const DirectX::XMINT2& _place)
      {
        const StoryCommand wish = view.Step(state, _place, true);
        Assert::IsFalse(view.Build(state, _place).empty());
        return wish;
      };
      Assert::IsTrue(StationView::IsScene(state.story) && click({1, 1}).action == StoryAction::None);
      Assert::IsTrue(click({320, 186}).action == StoryAction::GoOn);

      ram.isLookedAt = true;
      Assert::IsFalse(StationView::IsScene(state.story)); // From here W flies out again.
      Assert::IsTrue(click({470, 186}).action == StoryAction::None);
      state.storedParts.counts[static_cast<std::size_t>(PartKind::Coil)] = 2;
      const auto rows = RepairRows(state);
      Assert::IsTrue(rows[0].count == "0 of 1" && rows[1].count == "0 of 4" && rows[2].count == "2 of 4" && rows[3].count == "0 of 2");

      ram.isDone = {true, true, true, true};
      const auto middleOf = [&](OwnShip _ship) { return WorkshopView::AreaOf(_ship, ram).Middle(); };
      Assert::IsTrue(WorkshopView::AreaOf(OwnShip::Wren, ram).size.x == 0); // First the question, and only then three ships.
      Assert::IsTrue(click(middleOf(OwnShip::RamWithCallSign)).ship == OwnShip::RamWithCallSign);
      ram.hasChosen = true;
      for (const OwnShip ship : {OwnShip::Wren, OwnShip::RamWithShield, OwnShip::RamWithCallSign})
      {
        ram.flown = ship;
        const StoryCommand wish = click(middleOf(ship));
        Assert::IsTrue(wish.action == StoryAction::Fly && wish.ship == ship);
      }
    }

    TEST_METHOD(AStoryFromBeforeTheCourierGoesOn)
    {
      Story story = StoryAfterTheEvening();
      story.trail = Trail::WarrenSeen;
      std::string text = WriteStoryText(story);
      const std::string_view version = "\"version\": 9";
      Assert::IsTrue(text.contains(version));
      text.replace(text.find(version), version.size(), "\"version\": 6");
      Assert::IsTrue(ReadStoryText(text) == story);
    }

    TEST_METHOD(TheKeyOpensTheStoresAndTheListIsRead)
    {
      const GameTextures textures = LoadTextures();
      StationView view(textures);
      BattleSnapshot state;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::KeyAboard;
      const auto click = [&](const DirectX::XMINT2& _place)
      {
        const StoryAction action = view.Step(state, _place, true).action;
        Assert::IsFalse(view.Build(state, _place).empty());
        return action;
      };
      static_cast<void>(click({1, 1}));
      state.isDocked = true;
      state.hangarVisits = 1;
      state.story.trail = Trail::StoresOpen;
      static_cast<void>(click({1, 1}));
      Assert::IsTrue(StationView::IsScene(state.story) && !StationView::CanFit(state.story));
      Assert::IsTrue(click({1, 1}) == StoryAction::None); // Beside the list.
      Assert::IsTrue(click(AreaToRead(state.story).Middle()) == StoryAction::None);
      Assert::IsTrue(click({1, 1}) == StoryAction::None); // That puts it away, and Ines says what it means.
      Assert::IsTrue(click({1, 1}) == StoryAction::GoOn);
      state.story.trail = Trail::ListRead; // The find itself comes one message later.
      static_cast<void>(view.Step(state, {1, 1}, false));
      state.finds[static_cast<std::size_t>(FindKind::HeatStore)].state = FindState::Stored;
      ++state.hangarVisits;
      static_cast<void>(view.Step(state, {1, 1}, false));
      Assert::IsTrue(view.IsHaulShown() && !StationView::IsScene(state.story) && StationView::CanFit(state.story));
      static_cast<void>(view.Step(state, {1, 1}, false));
      static_cast<void>(click({1, 1}));
      Assert::IsTrue(!view.IsHaulShown() && view.WantsFitting());
      Assert::IsTrue(view.Brought() == FindKind::HeatStore);
    }

    TEST_METHOD(WhatIsInTheBoxFits)
    {
      const GameTextures textures = LoadTextures();
      const Alphabet large = MeasureAlphabet(textures.images[0], LARGE_GLYPHS, 3);
      InEveryLanguage(
        [&]
        {
          for (auto id = static_cast<std::size_t>(TextId::EveningOrder); id <= static_cast<std::size_t>(TextId::TrailNext); ++id)
          {
            if (id > static_cast<std::size_t>(TextId::EveningNext) && id < static_cast<std::size_t>(TextId::TrailShowUs))
            {
              continue; // What stands on paper.
            }
            constexpr std::size_t MOST_LINES = 2;
            const std::string text = FillText(TextOf(static_cast<TextId>(id)), {{"now", "100"}, {"then", "100"}});
            Assert::IsTrue(CanWrite(large, text) && WrapText(large, text, EVENING_TEXT_WIDTH).size() <= MOST_LINES,
                           std::wstring(text.begin(), text.end()).c_str());
          }
          Assert::IsTrue(CanWrite(large, TextOf(TextId::EveningHalden)) && CanWrite(large, TextOf(TextId::EveningListNames)));
          Assert::AreEqual(std::ptrdiff_t{39}, std::ranges::count(TextOf(TextId::EveningListNames), '/')); // Forty people.
        });
    }

    TEST_METHOD(TheTaskFollowsTheStory)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      Assert::IsTrue(StoryQuest(state).empty() && StoryPrompt(state).contains("inside")); // What to fetch is for the finds to say.
      state.contacts[0].state = ContactState::Seen;
      Assert::IsTrue(StoryQuest(state) == "Fight it off, or get home");
      state.contacts[0].state = ContactState::Destroyed;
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

    TEST_METHOD(ListeningSaysWhatIsMissing)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.story.caller = CallerState::WithSuri;
      state.story.lineCount = 1;
      Assert::IsTrue(StoryQuest(state).contains("Take something") && !ShowsListening(state));
      state.contacts[0].state = ContactState::Seen;
      state.ship.flight.velocity = {60.0F, 0.0F};
      state.ship.heat = 40.0F;
      state.isSeen = true;
      Assert::IsTrue(StoryQuest(state) == "Let Suri listen to the Raider" && ShowsListening(state));
      const auto countMet = [&state] { return std::ranges::count_if(ListeningConditions(state), &Condition::isMet); };
      Assert::IsTrue(countMet() == 0);
      state.hearing = Hearing::Disturbed;
      Assert::IsTrue(countMet() == 1 && ListeningConditions(state)[1].text.contains("let go of W"));
      state.ship.flight.velocity = {};
      state.ship.heat = 0.0F;
      state.isSeen = false;
      Assert::IsTrue(countMet() == 4);
      // In a fight it is in the way.
      state.contacts[0].noticeFraction = 1.0F;
      Assert::IsTrue(!ShowsListening(state) && StoryQuest(state).contains("Fight it"));
      // Later only where there is something to hear.
      state.contacts[0].noticeFraction = 0.0F;
      state.story.lineCount = 2;
      Assert::IsTrue(ShowsListening(state));
      state.hearing = Hearing::Far;
      Assert::IsFalse(ShowsListening(state));
    }
  };

} // namespace GameAppTests
