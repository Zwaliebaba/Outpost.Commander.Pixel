#include "pch.h"

#include "BattleClient.h"
#include "BattleWire.h"
#include "GrowthLines.h"
#include "LocalLink.h"
#include "ProgressText.h"
#include "SkillTexts.h"
#include "Solids.h"

#include <format>
#include <optional>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    constexpr float FRAME_SECONDS = 1.0F / 60.0F;

    Progress Experienced()
    {
      Progress progress;
      progress.level = 3;
      progress.experience = 1234.5F;
      progress.skills = {{{20, 1.25F}, {7, 0.0F}, {0, 49.5F}, {3, 3.0F}, {19, 0.1F}, {12, 70.0F}}};
      return progress;
    }

    CommanderRecord Everything()
    {
      return {.progress = Experienced(),
              .belongings = {.stored = FindSet::FromBits(0b001001), .fitted = FindSet::FromBits(0b110010), .parts = {{4, 0, 200}}}};
    }

    bool HasLine(const GrowthLines& _growth, std::string_view _text)
    {
      return std::ranges::any_of(_growth.Lines(), [&](const GrowthLines::Line& _line) { return _line.text == _text; });
    }

  } // namespace

  TEST_CLASS(GrowthTests)
  {
  public:
    TEST_METHOD(WhatWasLearnedSurvivesTheFile)
    {
      const std::optional<CommanderRecord> read = ReadCommanderText(WriteCommanderText(Everything()));
      Assert::IsTrue(read.has_value() && *read == Everything());
    }

    TEST_METHOD(ABrokenFileIsNoCommander)
    {
      const std::string whole = WriteCommanderText(Everything());
      for (std::size_t length = 0; length + 2 < whole.size(); ++length) // Only the end of the last line may be missing.
      {
        Assert::IsFalse(ReadCommanderText(std::string_view(whole).substr(0, length)).has_value());
      }
      const auto readWith = [&whole](std::string_view _old, std::string_view _new)
      {
        std::string text = whole;
        text.replace(text.find(_old), _old.size(), _new);
        return ReadCommanderText(text);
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

    TEST_METHOD(TheNamesInTheFileStayWhatTheyAre)
    {
      // They were once the names on the screen. A file with them exists on real computers.
      const std::string text = WriteCommanderText(Everything());
      for (const std::string_view name : {"Cannon", "Lance", "Burner", "Vent", "Shields", "Jam", "coil", "servo", "lens"})
      {
        Assert::IsTrue(text.contains(std::format("\"{}\": ", name)));
      }
      constexpr std::array<std::string_view, FIND_COUNT> FINDS{"Focused scanner", "Prow plate",  "Short cannon", "Heat radiator",
                                                               "Deep shield",     "Afterburner", "Heat store"};
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        Assert::IsTrue(RecordNameOf(static_cast<FindKind>(i)) == FINDS[i]);
      }
    }

    TEST_METHOD(AFileFromBeforeTheFindsStillWorks)
    {
      std::string text = WriteCommanderText({.progress = Experienced(), .belongings = {}});
      const std::size_t first = text.rfind(",\n  \"finds\"");
      Assert::IsTrue(first != std::string::npos);
      text.replace(first, std::string::npos, "\n}\n");
      const std::optional<CommanderRecord> read = ReadCommanderText(text);
      Assert::IsTrue(read.has_value() && read->progress == Experienced() && read->belongings == Belongings{});
    }

    TEST_METHOD(AFileFromBeforeThePartsStillWorks)
    {
      std::string text = WriteCommanderText(Everything());
      const std::size_t first = text.rfind(",\n  \"parts\"");
      Assert::IsTrue(first != std::string::npos);
      text.replace(first, std::string::npos, "\n}\n");
      const std::optional<CommanderRecord> read = ReadCommanderText(text);
      Assert::IsTrue(read.has_value() && read->belongings.stored == Everything().belongings.stored && read->belongings.parts.IsEmpty());
    }

    TEST_METHOD(TheLinesSayWhatIsNewAndNothingElse)
    {
      GrowthLines growth;
      BattleSnapshot state;
      state.ship.progress = Experienced(); // What somebody comes with is not new.
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .level = 5};
      growth.Step(state, FRAME_SECONDS);
      growth.Step(state, FRAME_SECONDS);
      Assert::IsTrue(growth.Lines().empty() && growth.Headline().empty());

      state.contacts[0].state = ContactState::Destroyed;
      AddPractice(state.ship.progress, Skill::Lance, 64.0F);
      AddExperience(state.ship.progress, 120.0F);
      growth.Step(state, FRAME_SECONDS);
      growth.Step(state, FRAME_SECONDS);
      Assert::IsTrue(growth.Lines().size() == 3 && growth.Headline().empty());
      Assert::IsTrue(HasLine(growth, "The Ram of level 5 is destroyed") && HasLine(growth, "Better at Lance: 8"));
      Assert::IsTrue(HasLine(growth, "Experience: 120"));
      AddPractice(state.ship.progress, Skill::Lance, 66.0F);
      growth.Step(state, FRAME_SECONDS);
      Assert::IsTrue(growth.Lines().size() == 3 && HasLine(growth, "Better at Lance: 9")); // In the place of the 8.
      growth.Step(state, 30.0F);
      Assert::IsTrue(growth.Lines().empty());

      AddExperience(state.ship.progress, 200.0F); // Over the edge of a level.
      growth.Step(state, FRAME_SECONDS);
      Assert::IsTrue(HasLine(growth, "Experience: 200") && growth.Headline() == "Level 4. The crew can learn more now");
    }

    TEST_METHOD(TheWindowComparesTheLevels)
    {
      Assert::IsTrue(DescribeDifference(4, 4) == "Your level");
      Assert::IsTrue(DescribeDifference(7, 4) == "3 above you, teaches more");
      Assert::IsTrue(DescribeDifference(3, 4) == "1 below you, teaches less");
      Assert::IsTrue(DescribeDifference(1, 9) == "8 below you, teaches nearly nothing");
    }

    TEST_METHOD(TheClientSaysOnceWhoItIsAndWaitsForTheServer)
    {
      auto [here, server] = Neuron::LocalLink::CreatePair();
      BattleClient client(Experienced(), Everything().belongings);
      std::vector<std::byte> message;
      Hello hello;
      client.Step({.input = {.thrust = true}}, *here);
      client.Step({.input = {.thrust = true}}, *here);
      Assert::IsTrue(server->ReceiveSure(message) && ReadHello(message, hello) && hello.progress == Experienced() &&
                     hello.belongings == Everything().belongings);
      Assert::IsFalse(server->ReceiveSure(message) || server->Receive(message)); // And no command before the server answered.
      // What is not known yet must not be shown, and must never get into the file.
      Assert::IsTrue(client.Learned() == Experienced() && client.Owned() == Everything().belongings &&
                     client.Picture(0.0F).ship.progress == Experienced());

      server->SendSurely(WriteAnswer({.answer = Answer::Welcome, .rocks = MarkOf(BuildSolids(BuildRockField()))}));
      SnapshotPacket packet{.tick = 1, .lastCommand = 0, .recordNumber = 1, .snapshot = {}};
      packet.snapshot.ship.progress = Experienced();
      packet.snapshot.ship.progress.experience += 100.0F;
      server->Send(WriteSnapshot(packet));
      client.Listen(*here);
      Assert::IsTrue(client.ServerAnswer() == Answer::Welcome && !client.HasPicture()); // Without its record it is not whole.
      server->SendSurely(WriteRecord(RecordOf(packet.snapshot, 1)));
      client.Listen(*here);
      Assert::IsTrue(client.HasPicture() && client.Learned() == packet.snapshot.ship.progress);

      BattleCommand command;
      command.changedFind = 2;
      client.Step(command, *here);
      client.Step({}, *here);
      CommandPacket commands;
      Deed deed;
      Assert::IsTrue(server->Receive(message) && ReadCommands(message, commands) && commands.firstNumber == 1);
      Assert::IsTrue(server->ReceiveSure(message) && ReadDeed(message, deed) && deed.command == 1 && deed.changedFind == 2);

      // Two ticks without a picture. The next one ends the silence.
      Assert::AreEqual(2.0F * TICK_SECONDS, client.SilentSeconds(), 0.0001F);
      packet.tick = 2;
      server->Send(WriteSnapshot(packet));
      client.Listen(*here);
      Assert::AreEqual(0.0F, client.SilentSeconds());
    }

    TEST_METHOD(APictureIsShownWithItsOwnRecord)
    {
      auto [here, server] = Neuron::LocalLink::CreatePair();
      BattleClient client;
      server->SendSurely(WriteAnswer({.answer = Answer::Welcome, .rocks = MarkOf(BuildSolids(BuildRockField()))}));
      const auto send = [&](std::uint32_t _tick, std::uint32_t _number)
      { server->Send(WriteSnapshot({.tick = _tick, .lastCommand = 0, .recordNumber = _number, .snapshot = {}})); };
      const auto tell = [&](std::uint32_t _number)
      {
        RecordPacket record;
        record.number = _number;
        record.hangarVisits = static_cast<std::uint8_t>(_number);
        server->SendSurely(WriteRecord(record));
      };
      const auto visits = [&]
      {
        client.Listen(*here);
        return static_cast<int>(client.Picture(0.0F).hangarVisits);
      };
      tell(1);
      send(3, 1);
      Assert::AreEqual(1, visits());
      tell(2); // The news comes before the picture.
      Assert::AreEqual(1, visits());
      send(6, 1);
      Assert::AreEqual(1, visits());
      send(9, 2);
      Assert::AreEqual(2, visits());
      send(12, 3); // And now the pictures come first.
      send(15, 4);
      Assert::AreEqual(2, visits());
      tell(3);
      Assert::AreEqual(3, visits());
      tell(4);
      Assert::AreEqual(4, visits());
    }

    TEST_METHOD(AServerThatSaysNoIsHeard)
    {
      auto [here, server] = Neuron::LocalLink::CreatePair();
      BattleClient client;
      server->SendSurely(WriteAnswer({.answer = Answer::Welcome, .rocks = {.count = 1, .sum = {}}})); // Other rocks are another version.
      client.Listen(*here);
      Assert::IsTrue(client.ServerAnswer() == Answer::OtherVersion);
      server->SendSurely(WriteAnswer({.answer = Answer::Full, .rocks = {}}));
      client.Listen(*here);
      Assert::IsTrue(client.ServerAnswer() == Answer::Full && !client.HasPicture());
    }
  };

} // namespace GameAppTests
