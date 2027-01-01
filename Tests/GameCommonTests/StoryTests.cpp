#include "pch.h"

#include "Story.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameCommonTests
{

TEST_CLASS(StoryTests)
{
public:
  TEST_METHOD(OnlyAStoryThatCanHaveHappenedIsPossible)
  {
    Game::Story story;
    Assert::IsTrue(Game::IsPossible(story));
    story.power = Game::Power::Full;
    story.Learn(Game::Word::MadeBeds);
    story.Ask(Game::Person::Ines, Game::Word::MadeBeds);
    Assert::IsTrue(Game::IsPossible(story));
    story.caller = Game::CallerState::Aboard;
    story.Learn(Game::Word::Caller);
    Assert::IsTrue(Game::IsPossible(story));
    story.caller = Game::CallerState::WithSuri;
    story.Learn(Game::Word::FirstLine);
    story.lineCount = 4;
    Assert::IsTrue(Game::IsPossible(story));

    for (const Game::Person person : {Game::Person::Ines, Game::Person::Marrow})
    {
      Game::Story withCoils = story;
      withCoils.Learn(Game::Word::Coils);
      withCoils.isCallerShared = person == Game::Person::Ines;
      if (person == Game::Person::Marrow)
      {
        withCoils.Learn(Game::Word::Still);
      }
      Assert::IsFalse(Game::IsPossible(withCoils)); // They never said that they want anything.
      withCoils.Ask(person, Game::Word::Coils);
      Assert::IsTrue(Game::IsPossible(withCoils));
    }

    const auto isRefused = [&](auto _change)
    {
      Game::Story changed = story;
      _change(changed);
      return !Game::IsPossible(changed);
    };
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.power = Game::Power::Dark; }));
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.power = Game::Power::Emergency; })); // Nobody has seen the beds without light.
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.lineCount = Game::LINE_COUNT + 1; }));
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.lineCount = 0; }));
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.words = 0xFF; }));
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.caller = Game::CallerState::WithRenn; })); // He hears nothing new.
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.caller = Game::CallerState::Floating; }));
    Assert::IsTrue(isRefused([](Game::Story& _s) { _s.Ask(Game::Person::Renn, Game::Word::Fire); })); // An unknown word.
  }

  TEST_METHOD(OnlyNewLinesTeachSuriToUnderstandRaiders)
  {
    Game::Story story;
    Assert::AreEqual(0, Game::RaiderSpeech(story));
    story.lineCount = 1;
    Assert::AreEqual(0, Game::RaiderSpeech(story));
    story.lineCount = Game::LINE_COUNT;
    Assert::AreEqual(10, Game::RaiderSpeech(story));
  }
};

} // namespace GameCommonTests
