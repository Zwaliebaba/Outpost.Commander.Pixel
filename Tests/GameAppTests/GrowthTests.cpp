#include "pch.h"

#include "BattleClient.h"
#include "BattleWire.h"
#include "GrowthLines.h"
#include "LocalLink.h"
#include "ProgressText.h"
#include "SkillTexts.h"

#include <optional>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

constexpr float FRAME_SECONDS = 1.0F / 60.0F;

Game::Progress Experienced()
{
  Game::Progress progress;
  progress.level = 3;
  progress.experience = 1234.5F;
  progress.skills = {{{20, 1.25F}, {7, 0.0F}, {0, 49.5F}, {3, 3.0F}, {19, 0.1F}, {12, 70.0F}}};
  return progress;
}

Game::CommanderRecord Everything()
{
  return {.progress = Experienced(),
          .belongings = {.stored = Game::FindSet::FromBits(0b001001), .fitted = Game::FindSet::FromBits(0b110010), .parts = {{4, 0, 200}}}};
}

bool HasLine(const Game::GrowthLines& _growth, std::string_view _text)
{
  return std::ranges::any_of(_growth.Lines(), [&](const Game::GrowthLines::Line& _line) { return _line.text == _text; });
}

} // namespace

TEST_CLASS(GrowthTests)
{
public:
  TEST_METHOD(WhatWasLearnedSurvivesTheFile)
  {
    const std::optional<Game::CommanderRecord> read = Game::ReadCommanderText(Game::WriteCommanderText(Everything()));
    Assert::IsTrue(read.has_value() && *read == Everything());
  }

  TEST_METHOD(ABrokenFileIsNoCommander)
  {
    const std::string whole = Game::WriteCommanderText(Everything());
    for (std::size_t length = 0; length + 2 < whole.size(); ++length) // Only the end of the last line may be missing.
    {
      Assert::IsFalse(Game::ReadCommanderText(std::string_view(whole).substr(0, length)).has_value());
    }
    const auto readWith = [&whole](std::string_view _old, std::string_view _new)
    {
      std::string text = whole;
      text.replace(text.find(_old), _old.size(), _new);
      return Game::ReadCommanderText(text);
    };
    Assert::IsTrue(readWith("\"points\": 7", "\"points\": 8").has_value());
    Assert::IsFalse(readWith("\"points\": 7", "\"points\": 21").has_value()); // Above the limit of level 3.
    Assert::IsFalse(readWith("\"points\": 7", "\"points\": 7.5").has_value());
    Assert::IsFalse(readWith("\"points\": 7", "\"points\": -1").has_value());
    Assert::IsFalse(readWith("\"level\": 3", "\"level\": 99").has_value());
    Assert::IsFalse(readWith("\"level\": 3", "\"level\": 259").has_value());
    Assert::IsFalse(readWith("\"level\": 3", "\"level\": \"3\"").has_value());
    Assert::IsFalse(readWith("\"version\": 1", "\"version\": 2").has_value());
    Assert::IsFalse(readWith("Lance", "Lanze").has_value());
    Assert::IsFalse(readWith("on the ship", "on the moon").has_value());
    Assert::IsFalse(readWith("in storage", "on the ship").has_value()); // Two at the nose.
  }

  TEST_METHOD(AFileFromBeforeTheFindsStillWorks)
  {
    std::string text = Game::WriteCommanderText({.progress = Experienced(), .belongings = {}});
    const std::size_t first = text.rfind(",\n  \"finds\"");
    Assert::IsTrue(first != std::string::npos);
    text.replace(first, std::string::npos, "\n}\n");
    const std::optional<Game::CommanderRecord> read = Game::ReadCommanderText(text);
    Assert::IsTrue(read.has_value() && read->progress == Experienced() && read->belongings == Game::Belongings{});
  }

  TEST_METHOD(AFileFromBeforeThePartsStillWorks)
  {
    std::string text = Game::WriteCommanderText(Everything());
    const std::size_t first = text.rfind(",\n  \"parts\"");
    Assert::IsTrue(first != std::string::npos);
    text.replace(first, std::string::npos, "\n}\n");
    const std::optional<Game::CommanderRecord> read = Game::ReadCommanderText(text);
    Assert::IsTrue(read.has_value() && read->belongings.stored == Everything().belongings.stored && read->belongings.parts.IsEmpty());
  }

  TEST_METHOD(TheLinesSayWhatIsNewAndNothingElse)
  {
    Game::GrowthLines growth;
    Game::BattleSnapshot state;
    state.ship.progress = Experienced(); // What somebody comes with is not new.
    state.contacts[0] = {.kind = Game::RaiderKind::Ram, .state = Game::ContactState::Seen, .level = 5};
    growth.Step(state, FRAME_SECONDS);
    growth.Step(state, FRAME_SECONDS);
    Assert::IsTrue(growth.Lines().empty() && growth.Headline().empty());

    state.contacts[0].state = Game::ContactState::Destroyed;
    Game::AddPractice(state.ship.progress, Game::Skill::Lance, 64.0F);
    Game::AddExperience(state.ship.progress, 120.0F);
    growth.Step(state, FRAME_SECONDS);
    growth.Step(state, FRAME_SECONDS);
    Assert::IsTrue(growth.Lines().size() == 3 && growth.Headline().empty());
    Assert::IsTrue(HasLine(growth, "The Ram of level 5 is destroyed") && HasLine(growth, "Better at Lance: 8"));
    Assert::IsTrue(HasLine(growth, "Experience: 120"));
    Game::AddPractice(state.ship.progress, Game::Skill::Lance, 66.0F);
    growth.Step(state, FRAME_SECONDS);
    Assert::IsTrue(growth.Lines().size() == 3 && HasLine(growth, "Better at Lance: 9")); // In the place of the 8.
    growth.Step(state, 30.0F);
    Assert::IsTrue(growth.Lines().empty());

    Game::AddExperience(state.ship.progress, 200.0F); // Over the edge of a level.
    growth.Step(state, FRAME_SECONDS);
    Assert::IsTrue(HasLine(growth, "Experience: 200") && growth.Headline() == "Level 4. The crew can learn more now");
  }

  TEST_METHOD(TheWindowComparesTheLevels)
  {
    Assert::IsTrue(Game::DescribeDifference(4, 4) == "Your level");
    Assert::IsTrue(Game::DescribeDifference(7, 4) == "3 above you, teaches more");
    Assert::IsTrue(Game::DescribeDifference(3, 4) == "1 below you, teaches less");
    Assert::IsTrue(Game::DescribeDifference(1, 9) == "8 below you, teaches nearly nothing");
  }

  TEST_METHOD(TheClientSaysWhoItIsUntilTheServerHeardIt)
  {
    auto [here, server] = Neuron::LocalLink::CreatePair();
    Game::BattleClient client(Experienced(), Everything().belongings);
    const auto step = [&] { client.Step({.input = {.thrust = true}}, *here); };
    std::vector<std::byte> message;
    Game::SnapshotPacket packet{.tick = 1, .lastCommand = 0, .isIntroduced = false, .snapshot = {}};
    server->Send(Game::WriteSnapshot(packet));
    client.Listen(*here);
    int introductionCount = 0;
    for (std::uint32_t i = 0; i < Game::TICKS_PER_SECOND; ++i)
    {
      step();
      while (server->Receive(message))
      {
        Game::Progress progress;
        Game::Belongings belongings;
        Game::Story story;
        Assert::IsTrue(Game::ReadIntroduction(message, progress, belongings, story) && progress == Experienced() &&
                       belongings == Everything().belongings); // And no command before it.
        ++introductionCount;
      }
    }
    Assert::IsTrue(introductionCount > 3);
    // The server still plays with a beginner. That must not be shown, and must never get into the file.
    Assert::IsTrue(client.Learned() == Experienced() && client.Owned() == Everything().belongings &&
                   client.Picture(0.0F).ship.progress == Experienced());

    packet.tick = 2;
    packet.isIntroduced = true;
    packet.snapshot.ship.progress = Experienced();
    packet.snapshot.ship.progress.experience += 100.0F;
    server->Send(Game::WriteSnapshot(packet));
    client.Listen(*here);
    Assert::IsTrue(client.Learned() == packet.snapshot.ship.progress);
    step();
    step();
    Game::CommandPacket commands;
    Assert::IsTrue(server->Receive(message) && Game::ReadCommands(message, commands) && commands.firstNumber == 1);
  }
};

} // namespace GameAppTests
