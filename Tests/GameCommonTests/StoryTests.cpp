#include "pch.h"

#include "Story.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

TEST_CLASS(StoryTests)
{
public:
  TEST_METHOD(OnlyAStoryThatCanHaveHappenedIsPossible)
  {
    Story story;
    Assert::IsTrue(IsPossible(story));
    story.power = Power::Full;
    story.Learn(Word::MadeBeds);
    story.Ask(Person::Ines, Word::MadeBeds);
    Assert::IsTrue(IsPossible(story));
    story.caller = CallerState::Aboard;
    story.Learn(Word::Caller);
    Assert::IsTrue(IsPossible(story));
    story.caller = CallerState::WithSuri;
    story.Learn(Word::FirstLine);
    story.lineCount = 4;
    Assert::IsTrue(IsPossible(story));

    for (const Person person : {Person::Ines, Person::Marrow})
    {
      Story withCoils = story;
      withCoils.Learn(Word::Coils);
      withCoils.isCallerShared = person == Person::Ines;
      if (person == Person::Marrow)
      {
        withCoils.Learn(Word::Still);
      }
      Assert::IsFalse(IsPossible(withCoils)); // They never said that they want anything.
      withCoils.Ask(person, Word::Coils);
      Assert::IsTrue(IsPossible(withCoils));
    }

    const auto isRefused = [&](auto _change)
    {
      Story changed = story;
      _change(changed);
      return !IsPossible(changed);
    };
    Assert::IsTrue(isRefused([](Story& _s) { _s.power = Power::Dark; }));
    Assert::IsTrue(isRefused([](Story& _s) { _s.power = Power::Emergency; })); // Nobody has seen the beds without light.
    Assert::IsTrue(isRefused([](Story& _s) { _s.lineCount = LINE_COUNT + 1; }));
    Assert::IsTrue(isRefused([](Story& _s) { _s.lineCount = 0; }));
    Assert::IsTrue(isRefused([](Story& _s) { _s.words = 0xFF; }));
    Assert::IsTrue(isRefused([](Story& _s) { _s.caller = CallerState::WithRenn; })); // He hears nothing new.
    Assert::IsTrue(isRefused([](Story& _s) { _s.caller = CallerState::Floating; }));
    Assert::IsTrue(isRefused([](Story& _s) { _s.Ask(Person::Renn, Word::Fire); })); // An unknown word.
  }

  TEST_METHOD(OnlyNewLinesTeachSuriToUnderstandRaiders)
  {
    Story story;
    Assert::AreEqual(0, RaiderSpeech(story));
    story.lineCount = 1;
    Assert::AreEqual(0, RaiderSpeech(story));
    story.lineCount = LINE_COUNT;
    Assert::AreEqual(10, RaiderSpeech(story));
  }
};

} // namespace GameCommonTests
