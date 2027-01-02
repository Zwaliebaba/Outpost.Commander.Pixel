#include "pch.h"

#include "CombatShip.h"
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
      story.raiderCount = MOST_RAIDERS;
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
      Assert::IsTrue(isRefused([](Story& _s) { _s.raiderCount = 0; })); // Nobody can have left a caller yet.
      Assert::IsTrue(isRefused([](Story& _s) { ++_s.raiderCount; }));
      Assert::IsTrue(isRefused([](Story& _s) { _s.words = 0xFF; }));
      Assert::IsTrue(isRefused([](Story& _s) { _s.caller = CallerState::WithRenn; })); // He hears nothing new.
      Assert::IsTrue(isRefused([](Story& _s) { _s.caller = CallerState::Floating; }));
      Assert::IsTrue(isRefused([](Story& _s) { _s.Ask(Person::Renn, Word::Fire); })); // An unknown word.
    }

    TEST_METHOD(EachStepOfTheFirstEveningFollowsFromTheOneBefore)
    {
      Story story;
      for (const auto& [power, step] : {std::pair{Power::Dark, StoryStep::Arrive}, std::pair{Power::Emergency, StoryStep::FindBreaker},
                                        std::pair{Power::BreakerAboard, StoryStep::BringBreaker}})
      {
        story.power = power;
        Assert::IsTrue(StepOf(story) == step);
      }
      story.power = Power::Full;
      Assert::IsTrue(StepOf(story) == StoryStep::SeeBeds);
      story.Learn(Word::MadeBeds);
      Assert::IsTrue(StepOf(story) == StoryStep::FirstRaider);
      Story early = story;
      early.hasReadLog = true;
      Assert::IsFalse(IsPossible(early)); // The door opens after the fight.
      story.raiderCount = 1;
      Assert::IsTrue(StepOf(story) == StoryStep::ComeHome);
      story.hasReadLog = true;
      Assert::IsTrue(StepOf(story) == StoryStep::Open && IsPossible(story));
      story.caller = CallerState::Floating;
      Assert::IsTrue(StepOf(story) == StoryStep::Open);
      story.caller = CallerState::Aboard;
      Assert::IsTrue(StepOf(story) == StoryStep::GiveCaller);
      story.caller = CallerState::WithRenn;
      Assert::IsTrue(StepOf(story) == StoryStep::WithCaller);
    }

    TEST_METHOD(TheTrailGoesOnWhereTheEveningEnds)
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      story.raiderCount = 1;
      story.trail = Trail::RaiderGotAway;
      Assert::IsFalse(IsPossible(story)); // Nobody looks for the crew before the log is read.
      story.hasReadLog = true;
      for (const auto& [trail, step] :
           {std::pair{Trail::None, StoryStep::Open}, std::pair{Trail::RaiderGotAway, StoryStep::FindWarren},
            std::pair{Trail::WarrenSeen, StoryStep::FindWall}, std::pair{Trail::WallSeen, StoryStep::BreakWall},
            std::pair{Trail::WallBroken, StoryStep::TakeKey}, std::pair{Trail::KeyAboard, StoryStep::BringKey},
            std::pair{Trail::StoresOpen, StoryStep::ReadList}, std::pair{Trail::ListRead, StoryStep::FindCourier},
            std::pair{Trail::LetterFound, StoryStep::ReadLetter}, std::pair{Trail::CourierTowed, StoryStep::BringCourier},
            std::pair{Trail::CourierHome, StoryStep::SendCourier}, std::pair{Trail::CourierSent, StoryStep::FindForty}})
      {
        story.trail = trail;
        Assert::IsTrue(StepOf(story) == step && IsPossible(story));
        Assert::IsTrue(HasWall(story) == (trail < Trail::WallBroken));
        Assert::IsTrue(IsShut(Room::Stores, story) == (trail < Trail::StoresOpen) && IsShut(Room::CommandersRooms, story));
      }
      story.trail = static_cast<Trail>(static_cast<int>(Trail::CourierSent) + 1);
      Assert::IsFalse(IsPossible(story));
    }

    TEST_METHOD(TheSecondShipIsRepairedBeforeItFlies)
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      story.raiderCount = 1;
      story.hasReadLog = true;
      story.trail = Trail::CourierSent;
      SecondShip& ram = story.secondShip;
      Assert::IsTrue(HasWreckAtHome(story) && !CollectsParts(story) && !ram.NeedsIce() && IsPossible(story));
      ram.isDone[static_cast<std::size_t>(RamSection::Engine)] = true;
      Assert::IsFalse(IsPossible(story)); // Nobody repairs what they have not looked at.
      ram.isLookedAt = true;
      Assert::IsTrue(IsPossible(story) && ram.IsInWork() && CollectsParts(story) && NeedsLenses(story) && ram.NeedsIce());
      Assert::IsTrue(PartsMissing(ram) == Parts{{4, 0, 2}});
      ram.flown = OwnShip::RamWithShield;
      Assert::IsFalse(IsPossible(story));
      ram.isDone.fill(true);
      Assert::IsFalse(IsPossible(story)); // Nobody flies it before they have chosen what goes into it.
      ram.hasChosen = true;
      Assert::IsTrue(IsPossible(story) && ram.IsWhole() && !CollectsParts(story) && PartsMissing(ram).IsEmpty());
      ram.isIceAboard = true;
      Assert::IsFalse(IsPossible(story));
      ram.isIceAboard = false;
      for (const Trail trail : {Trail::WallSeen, Trail::WallBroken, Trail::ListRead, Trail::CourierHome})
      {
        story.trail = trail;
        Assert::IsTrue(IsPossible(story) && HasWreckAtHome(story));
      }
      story.trail = Trail::WarrenSeen;
      Assert::IsTrue(!IsPossible(story) && !HasWreckAtHome(story)); // The drone brings it for whoever stood before the wall.
      ram = {};
      story.trail = Trail::ListRead;
      Assert::IsTrue(IsPossible(story) && !HasWreckAtHome(story)); // Past the key before there was a wall. Then it waits for the courier.
    }

    TEST_METHOD(EachOfTheThreeShipsPaysForWhatItHas)
    {
      CombatShip wren;
      CombatShip ram;
      ram.kind = OwnShip::RamWithShield;
      CombatShip disguised;
      disguised.kind = OwnShip::RamWithCallSign;
      Assert::AreEqual(0.5F * wren.FullShield(), ram.FullShield(), 0.01F);
      Assert::AreEqual(0.0F, disguised.FullShield(), 0.0F);
      Assert::AreEqual(0.0F, disguised.ShieldFraction(), 0.0F);
      Assert::IsTrue(disguised.IsDisguised() && !ram.IsDisguised() && !wren.IsDisguised());
      disguised.isTowing = true;
      Assert::IsFalse(disguised.IsDisguised()); // No Raider brings anything to our station.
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
