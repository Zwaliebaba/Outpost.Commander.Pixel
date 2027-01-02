#include "pch.h"

#include "BattleServer.h"
#include "BattleWire.h"
#include "DelayedLink.h"
#include "EveningPlayer.h"
#include "LocalLink.h"
#include "Prediction.h"
#include "RegionHost.h"
#include "Solids.h"
#include "TestFolder.h"
#include "TrailPlayer.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    /// Who a client says it is.
    struct Introduction
    {
      Progress progress{};
      Belongings belongings{};
      Story story{};
      Digest key{};
      bool startsOver = false;
    };

    /// As if they had made a passkey here before. How that goes is in AccountTests.
    void Register(CommanderArchive& _archive, const Introduction& _who)
    {
      const Digest id = HashOf(_who.key);
      const std::vector<std::byte> passkeyId(id.begin(), id.end());
      _archive.Keep(id, {.record = {.progress = _who.progress, .belongings = _who.belongings}, .story = _who.story, .account = {}});
      _archive.KeepAccount(id,
                           {.name = "Test", .passkeys = {{.id = passkeyId, .publicKey = passkeyId}}, .computers = {id}, .codeHash = {}});
    }

    /// The bare minimum of a client: it says hello, sends commands and keeps the newest snapshot.
    class TestClient
    {
    public:
      explicit TestClient(BattleServer& _server, const LinkTrouble& _trouble = {}, const Introduction& _who = {})
      {
        auto [here, there] = LocalLink::CreatePair();
        m_link = std::make_unique<DelayedLink>(std::move(here));
        m_link->SetTrouble(_trouble);
        _server.Add(std::move(there));
        m_link->SendSurely(WriteHello({.isSameVersion = true,
                                       .key = _who.key,
                                       .startsOver = _who.startsOver,
                                       .progress = _who.progress,
                                       .belongings = _who.belongings,
                                       .story = _who.story}));
      }

      void Step(const BattleCommand& _command)
      {
        m_link->Advance(TICK_SECONDS);
        ListenSurely();
        std::vector<std::byte> message;
        SnapshotPacket packet;
        while (m_link->Receive(message))
        {
          Assert::IsTrue(ReadSnapshot(message, packet));
          m_waiting.push_back(packet);
        }
        for (SnapshotPacket& waiting : m_waiting)
        {
          const auto record = std::ranges::find(m_records, waiting.recordNumber, &RecordPacket::number);
          if (waiting.tick > m_latest.tick && record != m_records.end())
          {
            PutInto(waiting.snapshot, *record);
            m_latest = waiting;
          }
        }
        std::erase_if(m_waiting, [this](const SnapshotPacket& _packet) { return _packet.tick <= m_latest.tick; });
        ++m_number;
        if (HasDeed(_command))
        {
          m_link->SendSurely(WriteDeed({.command = m_number, .changedFind = _command.changedFind, .story = _command.story}));
        }
        m_commands.push_back(_command);
        if (m_number % TICKS_PER_COMMAND_PACKET == 0)
        {
          const std::size_t count = std::min(m_commands.size(), MAX_COMMANDS_PER_PACKET);
          CommandPacket sent;
          sent.firstNumber = m_number - static_cast<std::uint32_t>(count) + 1;
          sent.commands.assign(m_commands.end() - static_cast<std::ptrdiff_t>(count), m_commands.end());
          m_link->Send(WriteCommands(sent));
        }
      }
      [[nodiscard]] const SnapshotPacket& Latest() const noexcept
      {
        return m_latest;
      }
      /// The latest snapshot, played on with everything the server had not heard.
      [[nodiscard]] BattleSnapshot Predicted(std::span<const Rock> _solids) const
      {
        BattleSnapshot state = m_latest.snapshot;
        PlayOn(state, std::span(m_commands).subspan(m_latest.lastCommand), _solids, _solids);
        return state;
      }

      [[nodiscard]] Answer ServerAnswer() const noexcept
      {
        return m_answer;
      }
      [[nodiscard]] DelayedLink& Link() noexcept
      {
        return *m_link;
      }
      /// Where the first find was in every new record since the last time.
      [[nodiscard]] std::vector<FindState> TakeFirstFindStates()
      {
        return std::exchange(m_firstFindStates, {});
      }

    private:
      void ListenSurely()
      {
        std::vector<std::byte> message;
        while (m_link->ReceiveSure(message))
        {
          AnswerPacket answer;
          RecordPacket record;
          if (ReadAnswer(message, answer))
          {
            m_answer = answer.answer;
            continue;
          }
          Assert::IsTrue(ReadRecord(message, record));
          const bool isNewer = !m_records.empty() && m_records.back().number == record.number; // Only the practice.
          Assert::IsTrue(isNewer || record.number == m_records.size() + 1);
          (isNewer ? m_records.back() : m_records.emplace_back()) = record;
          m_firstFindStates.push_back(record.finds[0].state);
        }
      }

      std::unique_ptr<DelayedLink> m_link;
      Answer m_answer = Answer::None;
      std::vector<RecordPacket> m_records;
      std::vector<SnapshotPacket> m_waiting;
      std::vector<FindState> m_firstFindStates;
      std::uint32_t m_number = 0;
      std::vector<BattleCommand> m_commands;
      SnapshotPacket m_latest;
    };

    void PlayOneSecond(BattleServer& _server, const std::vector<TestClient*>& _clients, const BattleCommand& _command)
    {
      for (std::uint32_t i = 0; i < TICKS_PER_SECOND; ++i)
      {
        for (TestClient* client : _clients)
        {
          client->Step(_command);
        }
        _server.Step();
      }
    }

  } // namespace

  TEST_CLASS(BattleServerTests)
  {
  public:
    TEST_METHOD(TwoCommandersSeeEachOther)
    {
      BattleServer server;
      TestClient first(server);
      TestClient second(server);
      BattleCommand fly;
      fly.input.thrust = true;
      fly.aimPosition = {200.0F, -200.0F};
      for (int i = 0; i < 60; ++i)
      {
        first.Step(fly);
        second.Step({});
        server.Step();
      }
      const BattleSnapshot here = first.Latest().snapshot;
      const BattleSnapshot there = second.Latest().snapshot;
      Assert::IsTrue(here.friends.size() == 1 && there.friends.size() == 1);
      Assert::AreEqual(here.ship.flight.position.x, there.friends[0].position.x, 0.01F);
      Assert::IsTrue(here.ship.flight.position.x > 10.0F);
      Assert::IsTrue(there.outcome == Outcome::Fighting); // One of them began, so it began for both.
    }

    TEST_METHOD(WhoLeavesMakesRoomAndAFifthIsRefused)
    {
      BattleServer server;
      std::vector<std::unique_ptr<TestClient>> clients;
      for (std::size_t i = 0; i <= MAX_COMMANDERS; ++i)
      {
        Assert::IsTrue(server.HasRoom() == (i < MAX_COMMANDERS)); // Who stands at the door counts.
        clients.push_back(std::make_unique<TestClient>(server));
      }
      const auto everybodySteps = [&]
      {
        for (const std::unique_ptr<TestClient>& client : clients)
        {
          client->Step({});
        }
        server.Step();
        for (const std::unique_ptr<TestClient>& client : clients)
        {
          client->Step({});
        }
      };
      everybodySteps();
      Assert::AreEqual(MAX_COMMANDERS, server.CommanderCount());
      Assert::IsTrue(clients.front()->ServerAnswer() == Answer::Welcome && clients.back()->ServerAnswer() == Answer::Full);
      clients.erase(clients.begin());
      server.Step();
      Assert::AreEqual(MAX_COMMANDERS - 1, server.CommanderCount());
      clients.push_back(std::make_unique<TestClient>(server));
      everybodySteps();
      Assert::AreEqual(MAX_COMMANDERS, server.CommanderCount());
    }

    TEST_METHOD(WhoComesAfterTheLastOneLeftFindsANewRound)
    {
      BattleServer server(Scenario::FightOnly);
      auto first = std::make_unique<TestClient>(server);
      for (int i = 0; i < 60; ++i)
      {
        first->Step({.input = {}, .aimPosition = {}, .fire = true});
        server.Step();
      }
      Assert::IsTrue(first->Latest().snapshot.outcome == Outcome::Fighting);
      first.reset();
      server.Step();
      TestClient second(server);
      for (std::uint32_t i = 0; i < 2 * TICKS_PER_SNAPSHOT; ++i)
      {
        second.Step({});
        server.Step();
      }
      Assert::IsTrue(second.Latest().snapshot.outcome == Outcome::Waiting);
      Assert::AreEqual(0.0F, second.Latest().snapshot.elapsedSeconds);
    }

    TEST_METHOD(AHostFillsOneRegionAfterTheOther)
    {
      RegionHost host(2);
      std::vector<std::unique_ptr<LocalLink>> clients;
      const auto comesIn = [&]
      {
        auto [here, there] = LocalLink::CreatePair();
        here->SendSurely(WriteHello({.isSameVersion = true}));
        clients.push_back(std::move(here));
        const std::size_t refusedCount = host.RefusedCount();
        host.Add(std::move(there));
        host.Step();
        return host.RefusedCount() == refusedCount;
      };
      for (std::size_t i = 0; i < 2 * MAX_COMMANDERS; ++i)
      {
        Assert::IsTrue(comesIn());
      }
      Assert::IsFalse(comesIn());
      host.Step();
      std::vector<std::byte> message;
      AnswerPacket answer;
      Assert::IsTrue(clients.back()->ReceiveSure(message) && ReadAnswer(message, answer) && answer.answer == Answer::Full);
      Assert::AreEqual(2 * MAX_COMMANDERS, host.CommanderCount());
      clients.front().reset();
      host.Step();
      Assert::IsTrue(comesIn());
    }

    TEST_METHOD(ThePredictedShipIsWhereTheServerPutsIt)
    {
      // Half of what makes a slow connection bearable: what the client shows now is what the server decides later. With a bad connection.
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      BattleServer server;
      TestClient client(server, {.roundTripSeconds = 0.15F, .lostFraction = 0.05F});
      RandomSequence random(5);
      BattleCommand command;
      std::vector<ShipState> shown(1); // After which command the ship was shown where.
      float largestError = 0.0F;
      std::uint32_t checkCount = 0;
      std::uint32_t lastTick = 0;
      for (std::uint32_t i = 0; i < 6 * TICKS_PER_SECOND; ++i)
      {
        if (random.Below(40) == 0)
        {
          command.aimPosition = {random.Between(-150.0F, 150.0F), random.Between(-150.0F, 150.0F)};
          command.input.thrust = random.Below(2) == 0;
          command.input.slideLeft = random.Below(3) == 0;
        }
        command.burst = random.Below(90) == 0;
        client.Step(command);
        server.Step();
        shown.push_back(client.Predicted(rocks).ship.flight);
        const SnapshotPacket& latest = client.Latest();
        if (latest.tick > lastTick && latest.tick > TICKS_PER_SECOND)
        {
          const ShipState& then = shown[latest.lastCommand];
          const ShipState& truth = latest.snapshot.ship.flight;
          largestError = std::max(largestError, std::hypot(then.position.x - truth.position.x, then.position.y - truth.position.y));
          ++checkCount;
        }
        lastTick = latest.tick;
      }
      Assert::IsTrue(checkCount > 100);
      // A few ticks of flight. The server had to guess when a packet came late, and a burst covers 3.5 units in a tick.
      Assert::IsTrue(largestError < 20.0F);
    }

    TEST_METHOD(ThePredictedShipCrossesTheEdgeOfTheRegionLikeTheRealOne)
    {
      constexpr std::uint32_t LIMIT_TICKS = 250 * TICKS_PER_SECOND;
      constexpr std::uint32_t OUTSIDE_TICKS = TICKS_PER_SECOND / 4;
      BattleServer server(Scenario::FightOnly, {.x = 12, .y = -7});
      TestClient client(server, {.roundTripSeconds = 0.2F});
      std::vector<CombatShip> shown(1);
      std::uint32_t outsideCount = 0;
      for (std::uint32_t i = 0; i < LIMIT_TICKS && outsideCount < OUTSIDE_TICKS; ++i)
      {
        // Far from the edge only every tenth tick is looked at. From 300 units on all of them, and from 100 units on they are compared.
        const float untilEdgeUnits = SECTOR_UNITS / 2.0F - std::abs(shown.back().flight.position.x);
        client.Step({.input = {.thrust = true}, .aimPosition = {shown.back().flight.position.x - 1000.0F, 0.0F}});
        server.Step();
        constexpr std::uint32_t TICKS_BETWEEN_LOOKS = 10;
        shown.push_back(untilEdgeUnits < 300.0F || i % TICKS_BETWEEN_LOOKS == 0 ? client.Predicted({}).ship : shown.back());
        const SnapshotPacket& latest = client.Latest();
        if (untilEdgeUnits < 100.0F && latest.tick > 0)
        {
          const CombatShip& truth = latest.snapshot.ship;
          const CombatShip& then = shown[latest.lastCommand];
          const DirectX::XMFLOAT2 place = PlaceSeenFrom(truth.sector, then.sector, then.flight.position);
          Assert::AreEqual(truth.flight.position.x, place.x, 20.0F); // As in the test above.
          outsideCount += IsInRegion(latest.snapshot) ? 0U : 1U;
        }
      }
      Assert::AreEqual(OUTSIDE_TICKS, outsideCount);
      Assert::IsTrue(client.Latest().snapshot.ship.sector == Sector{11, -7});
    }

    TEST_METHOD(ACommanderSaysOnceHowFarTheyHaveCome)
    {
      Progress progress;
      progress.level = 4;
      progress.skills[1].points = 20;
      const Belongings belongings{.stored = FindSet::FromBits(0b1001), .fitted = FindSet::FromBits(0b10010)};
      BattleServer server;
      TestClient client(server, {}, {.progress = progress, .belongings = belongings});
      PlayOneSecond(server, {&client}, {});
      const BattleSnapshot introduced = client.Latest().snapshot;
      Assert::IsTrue(client.ServerAnswer() == Answer::Welcome);
      Assert::IsTrue(introduced.ship.progress == progress);
      Assert::IsTrue(BelongingsIn(introduced.finds) == belongings && introduced.ship.fitted == belongings.fitted);
      Assert::AreEqual(115.0F, introduced.ship.hull, 0.01F);
      client.Link().SendSurely(WriteHello({.isSameVersion = true})); // Nobody becomes somebody else in the middle of a fight.
      PlayOneSecond(server, {&client}, {});
      Assert::IsTrue(client.Latest().snapshot.ship.progress == progress);

      Progress impossible = progress;
      impossible.skills[1].points = 26;
      TestClient cheater(server, {}, {.progress = impossible});
      // Two at one place, from somebody who has learned nothing impossible.
      TestClient collector(server, {}, {.progress = progress, .belongings = {.stored = {}, .fitted = FindSet::FromBits(0b11)}});
      PlayOneSecond(server, {&cheater, &collector}, {});
      Assert::IsTrue(cheater.Latest().snapshot.ship.progress == Progress{});
      Assert::IsTrue(collector.Latest().snapshot.ship.fitted.IsEmpty());
    }

    TEST_METHOD(AServerBelievesItselfAndNotTheClient)
    {
      const TestFolder folder("BelievesOnce");
      const Digest key = RandomSecret();
      Progress brought;
      brought.level = 4;
      const Belongings find{.stored = FindSet::FromBits(0b1), .fitted = {}};
      {
        CommanderArchive archive(folder.Path());
        BattleServer server(Scenario::Salvage, {}, &archive);
        Register(archive, {.progress = brought, .belongings = find, .key = key});
        TestClient client(server, {}, {.key = key});
        PlayOneSecond(server, {&client}, {});
        Assert::IsTrue(client.Latest().snapshot.ship.progress == brought);
        TestClient nobody(server); // Without a key.
        PlayOneSecond(server, {&client, &nobody}, {});
        Assert::IsTrue(nobody.ServerAnswer() == Answer::None && !nobody.Link().IsOpen());
      } // Nobody said goodbye. This is a server that is switched off.
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::Salvage, {}, &archive);
      Progress invented = brought;
      invented.level = 5;
      TestClient client(server, {}, {.progress = invented, .belongings = {.stored = FindSet::FromBits(0b111), .fitted = {}}, .key = key});
      const Introduction other{.key = RandomSecret()};
      Register(archive, other);
      TestClient stranger(server, {}, other);
      PlayOneSecond(server, {&client, &stranger}, {});
      Assert::IsTrue(client.Latest().snapshot.ship.progress == brought && BelongingsIn(client.Latest().snapshot.finds) == find);
      Assert::IsTrue(stranger.Latest().snapshot.ship.progress == Progress{});

      // Starting over while the old game is still there: that one is out, and nothing of it is left.
      TestClient again(server, {}, {.key = key, .startsOver = true});
      PlayOneSecond(server, {&client, &again, &stranger}, {});
      Assert::IsTrue(again.Latest().snapshot.ship.progress == Progress{} && !client.Link().IsOpen());
      Assert::AreEqual(std::size_t{2}, server.CommanderCount());
      const StoredCommander stored = archive.Find(HashOf(key)).value_or(StoredCommander{});
      Assert::IsTrue(stored.record == CommanderRecord{} && stored.story == Story{} && stored.account.name == "Test");
    }

    TEST_METHOD(WhoLeavesInAFightStaysInIt)
    {
      const TestFolder folder("LeavesInAFight");
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::FightOnly, {}, &archive);
      const Introduction who{.belongings = {.stored = {}, .fitted = FindSet::FromBits(0b1)}, .key = RandomSecret()};
      Register(archive, who);
      auto client = std::make_unique<TestClient>(server, LinkTrouble{}, who);
      PlayOneSecond(server, {client.get()}, {});
      client.reset(); // Nobody is after them yet.
      server.Step();
      Assert::AreEqual(std::size_t{0}, server.CommanderCount());

      client = std::make_unique<TestClient>(server, LinkTrouble{}, who);
      const auto isHurt = [&] { return client->Latest().snapshot.ship.shield < client->Latest().snapshot.ship.FullShield(); };
      BattleCommand fly{.input = {.thrust = true}, .aimPosition = {}};
      for (int seconds = 0; seconds < 120 && (client->Latest().tick == 0 || !isHurt()); ++seconds)
      {
        fly.aimPosition = client->Latest().snapshot.contacts[0].position;
        PlayOneSecond(server, {client.get()}, fly);
      }
      Assert::IsTrue(isHurt());
      const float elapsedSeconds = client->Latest().snapshot.elapsedSeconds;
      client.reset();
      for (std::uint32_t i = 0; i < TICKS_PER_SECOND; ++i)
      {
        server.Step();
      }
      Assert::AreEqual(std::size_t{1}, server.CommanderCount()); // The ship is still there.

      // Whoever comes back in time goes on with it, and a connection that only seems to be alive gives way.
      client = std::make_unique<TestClient>(server, LinkTrouble{}, who);
      PlayOneSecond(server, {client.get()}, {});
      Assert::AreEqual(std::size_t{1}, server.CommanderCount());
      Assert::IsTrue(client->Latest().snapshot.elapsedSeconds > elapsedSeconds);
      auto second = std::make_unique<TestClient>(server, LinkTrouble{}, who);
      PlayOneSecond(server, {client.get(), second.get()}, {});
      Assert::IsTrue(!client->Link().IsOpen() && second->Latest().tick > 0);
      Assert::AreEqual(std::size_t{1}, server.CommanderCount());

      second.reset();
      for (std::uint32_t i = 0; i < 11 * TICKS_PER_SECOND; ++i)
      {
        server.Step();
      }
      Assert::AreEqual(std::size_t{0}, server.CommanderCount()); // Not for ever.
    }

    TEST_METHOD(WhoIsTurnedAwayHearsWhy)
    {
      BattleServer server;
      auto [stranger, seat] = LocalLink::CreatePair();
      server.Add(std::move(seat));
      std::vector<std::byte> hello = WriteHello({.isSameVersion = true});
      hello[0] = std::byte{99};
      stranger->SendSurely(hello);
      server.Step();
      std::vector<std::byte> message;
      AnswerPacket answer;
      Assert::IsTrue(stranger->ReceiveSure(message) && ReadAnswer(message, answer) && answer.answer == Answer::OtherVersion);
      Assert::AreEqual(std::size_t{0}, server.CommanderCount());
      Assert::IsTrue(stranger->IsOpen()); // Closing at once would throw the answer away.

      auto [silent, silentSeat] = LocalLink::CreatePair(); // Takes no place for long.
      server.Add(std::move(silentSeat));
      for (std::uint32_t i = 0; i < 11 * TICKS_PER_SECOND; ++i)
      {
        server.Step();
      }
      Assert::IsFalse(stranger->IsOpen() || silent->IsOpen());
    }

    TEST_METHOD(WhatIsDoneInTheStationHappensOnceOnABadConnection)
    {
      // Each press takes the find from the ship or puts it there. One that is lost or comes twice would be seen at once.
      constexpr int PRESS_COUNT = 51;
      constexpr std::uint32_t TICKS_BETWEEN = 12;
      Story story;
      story.power = Power::Full;
      BattleServer server;
      TestClient client(server, {.roundTripSeconds = 0.2F, .lostFraction = 0.1F},
                        {.belongings = {.stored = FindSet::FromBits(0b1), .fitted = {}}, .story = story});
      const BattleCommand work{.input = {}, .aimPosition = {}, .work = true};
      for (std::uint32_t i = 0; i < 10 * TICKS_PER_SECOND && !client.Latest().snapshot.isDocked; ++i)
      {
        client.Step(work);
        server.Step();
      }
      Assert::IsTrue(client.Latest().snapshot.isDocked);
      int changeCount = 0;
      bool isFitted = false;
      const BattleCommand press{.input = {}, .aimPosition = {}, .changedFind = static_cast<std::uint8_t>(FindKind::Scanner)};
      for (std::uint32_t i = 0; i < PRESS_COUNT * TICKS_BETWEEN + 5 * TICKS_PER_SECOND; ++i)
      {
        client.Step(i % TICKS_BETWEEN == 0 && i < PRESS_COUNT * TICKS_BETWEEN ? press : BattleCommand{});
        server.Step();
        const BattleSnapshot& state = client.Latest().snapshot;
        Assert::IsTrue((state.finds[0].state == FindState::Fitted) == state.ship.fitted.Has(FindKind::Scanner)); // Never in two places.
        for (const FindState seen : client.TakeFirstFindStates())
        {
          changeCount += (seen == FindState::Fitted) != isFitted ? 1 : 0;
          isFitted = seen == FindState::Fitted;
        }
      }
      // Two that were held up together come so soon after each other that no record falls in between. So fewer changes are seen, by twos.
      Assert::IsTrue(changeCount > PRESS_COUNT / 2 && changeCount <= PRESS_COUNT);
      Assert::IsTrue(isFitted);
    }

    TEST_METHOD(TheStoryIsPlayedToItsEndOnABadConnection)
    {
      constexpr std::uint32_t LIMIT_TICKS = 900 * TICKS_PER_SECOND;
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      const TestFolder folder("WholeStory");
      const Digest key = RandomSecret();
      auto archive = std::make_unique<CommanderArchive>(folder.Path());
      BattleServer server(Scenario::Salvage, {}, archive.get());
      Register(*archive, {.key = key});
      TestClient client(server, {.roundTripSeconds = 0.1F, .lostFraction = 0.1F}, {.key = key});
      EveningPlayer player(4);
      StoryStep last = StoryStep::Arrive;
      std::uint32_t ticks = 0;
      for (; ticks < LIMIT_TICKS && last != StoryStep::Open; ++ticks)
      {
        client.Step(client.Latest().tick > 0 ? player.Decide(client.Latest().snapshot, rocks) : BattleCommand{});
        server.Step();
        const StoryStep step = StepOf(client.Latest().snapshot.story);
        Assert::IsTrue(step == last || static_cast<int>(step) == static_cast<int>(last) + 1); // None is skipped, and none comes back.
        last = step;
      }
      Logger::WriteMessage(std::to_wstring(ticks / TICKS_PER_SECOND).c_str());
      Assert::IsTrue(last == StoryStep::Open);
      // The server remembers the same, also after it was switched off.
      archive.reset();
      const std::optional<StoredCommander> stored = CommanderArchive(folder.Path()).Find(HashOf(key));
      Assert::IsTrue(stored.has_value() && stored->story == client.Latest().snapshot.story &&
                     stored->record.belongings == OwnedIn(client.Latest().snapshot));
    }

    TEST_METHOD(TheWallIsFoundOnABadConnection)
    {
      constexpr std::uint32_t LIMIT_TICKS = 200 * TICKS_PER_SECOND;
      constexpr std::uint32_t TICKS_PER_LOOK = 6; // Nobody looks more often, and playing ahead for every tick is slow.
      const std::vector<Rock> rocks = BuildSolidsWithWall(BuildRockField());
      Story story = StoryAfterTheEvening();
      story.raiderCount = 1;
      BattleServer server;
      TestClient client(server, {.roundTripSeconds = 0.1F, .lostFraction = 0.1F},
                        {.belongings = {.stored = {}, .fitted = FindSet::FromBits(0b1)}, .story = story});
      TrailPlayer player(3, WarrenWay::Right, TrailPlayer::Habit::Slips); // The narrow way is the hard one.
      BattleSnapshot seen;
      Trail last = Trail::None;
      for (std::uint32_t i = 0; i < LIMIT_TICKS && last != Trail::WallSeen; ++i)
      {
        if (i % TICKS_PER_LOOK == 0 && client.Latest().tick > 0)
        {
          seen = client.Predicted(rocks);
        }
        client.Step(client.Latest().tick > 0 ? player.Decide(seen, rocks) : BattleCommand{});
        server.Step();
        Assert::IsTrue(client.Latest().snapshot.story.trail >= last);
        last = client.Latest().snapshot.story.trail;
      }
      Assert::IsTrue(last == Trail::WallSeen);
    }

    TEST_METHOD(TheKeyComesHomeOnABadConnection)
    {
      // In the heavy ship, and back at the wall.
      constexpr std::uint32_t LIMIT_TICKS = 200 * TICKS_PER_SECOND;
      constexpr std::uint32_t TICKS_PER_LOOK = 6; // Nobody looks more often, and playing ahead for every tick is slow.
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      Story story = StoryAfterTheEvening();
      story.trail = Trail::WallSeen;
      story.secondShip = {.isLookedAt = true, .isDone = {true, true, true, true}, .hasChosen = true, .flown = OwnShip::RamWithShield};
      const TestFolder folder("WholeTrail");
      const Digest key = RandomSecret();
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::Salvage, {}, &archive);
      const Introduction who{.belongings = {.stored = {}, .fitted = FindSet::FromBits(0b1)}, .story = story, .key = key};
      Register(archive, who);
      TestClient client(server, {.roundTripSeconds = 0.1F, .lostFraction = 0.1F}, who);
      TrailPlayer player(3, WarrenWay::Right, TrailPlayer::Habit::Slips); // The narrow way is the hard one.
      BattleSnapshot seen;
      Trail last = Trail::WallSeen;
      bool hasHeatStore = false;
      for (std::uint32_t i = 0; i < LIMIT_TICKS && last != Trail::ListRead; ++i)
      {
        if (i % TICKS_PER_LOOK == 0 && client.Latest().tick > 0)
        {
          seen = client.Predicted(rocks); // Between rocks it matters that commanders see their own ship where it is, and not where it was.
        }
        client.Step(client.Latest().tick > 0 ? player.Decide(seen, rocks) : BattleCommand{});
        server.Step();
        const BattleSnapshot& state = client.Latest().snapshot;
        if (client.Latest().tick == 0)
        {
          continue;
        }
        Assert::IsTrue(state.story.trail >= last); // What was done stays done.
        last = state.story.trail;
        hasHeatStore = state.finds[static_cast<std::size_t>(FindKind::HeatStore)].state == FindState::Stored;
        Assert::IsTrue(hasHeatStore == (last == Trail::ListRead)); // The box comes with the list, in the same record.
      }
      Assert::IsTrue(hasHeatStore);
      archive.Finish();
      const std::optional<StoredCommander> stored = CommanderArchive(folder.Path()).Find(HashOf(key));
      Assert::IsTrue(stored.has_value() && stored->story.trail == last && stored->record.belongings.stored.Has(FindKind::HeatStore));
    }

    TEST_METHOD(TheCourierIsSentOnABadConnection)
    {
      constexpr std::uint32_t LIMIT_TICKS = 200 * TICKS_PER_SECOND;
      constexpr std::uint32_t TICKS_PER_LOOK = 6;
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      Story story = StoryAfterTheEvening();
      story.trail = Trail::ListRead;
      const TestFolder folder("WholeCourier");
      const Digest key = RandomSecret();
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::Salvage, {}, &archive);
      const Introduction who{.belongings = {.stored = {}, .fitted = FindSet::FromBits(0b1)}, .story = story, .key = key};
      Register(archive, who);
      TestClient client(server, {.roundTripSeconds = 0.1F, .lostFraction = 0.1F}, who);
      TrailPlayer player(3, WarrenWay::Left, TrailPlayer::Habit::Fights, TrailPlayer::WhenStopped::PullsOn);
      BattleSnapshot seen;
      Trail last = Trail::ListRead;
      for (std::uint32_t i = 0; i < LIMIT_TICKS && last != Trail::CourierSent; ++i)
      {
        if (i % TICKS_PER_LOOK == 0 && client.Latest().tick > 0)
        {
          seen = client.Predicted(rocks);
        }
        client.Step(client.Latest().tick > 0 ? player.Decide(seen, rocks) : BattleCommand{});
        server.Step();
        if (client.Latest().tick > 0)
        {
          Assert::IsTrue(client.Latest().snapshot.story.trail >= last); // What was done stays done.
          last = client.Latest().snapshot.story.trail;
        }
      }
      Assert::IsTrue(last == Trail::CourierSent);
      archive.Finish();
      const std::optional<StoredCommander> stored = CommanderArchive(folder.Path()).Find(HashOf(key));
      Assert::IsTrue(stored.has_value() && stored->story.trail == last);
    }

    TEST_METHOD(PartsArePaidOnceOnABadConnection)
    {
      // From the lamps to the two things that people want: looking, asking, giving, bringing and paying.
      constexpr std::uint32_t LIMIT_TICKS = 1500 * TICKS_PER_SECOND;
      const std::vector<Rock> rocks = BuildSolids(BuildRockField());
      Story story;
      story.power = Power::Full;
      story.caller = CallerState::WithSuri;
      story.raiderCount = MOST_RAIDERS;
      story.lineCount = 1;
      for (const Word word : {Word::MadeBeds, Word::Fire, Word::DutyList, Word::LightSwitch, Word::Caller, Word::FirstLine})
      {
        story.Learn(word);
      }
      BattleServer server;
      TestClient client(server, {.roundTripSeconds = 0.1F, .lostFraction = 0.1F}, {.story = story});
      EveningPlayer player(2);
      bool isDone = false;
      Parts before;
      Story known = story;
      for (std::uint32_t i = 0; i < LIMIT_TICKS && !isDone; ++i)
      {
        client.Step(client.Latest().tick > 0 ? player.Decide(client.Latest().snapshot, rocks) : BattleCommand{});
        server.Step();
        const BattleSnapshot& state = client.Latest().snapshot;
        if (client.Latest().tick == 0)
        {
          continue;
        }
        Assert::IsTrue((state.story.words & known.words) == known.words); // What is known stays known.
        const bool hasPaid = !known.Knows(Word::Still) && state.story.Knows(Word::Still);
        if (hasPaid)
        {
          Parts paid = state.storedParts;
          paid.Add(WantOf(known, Person::Marrow));
          Assert::IsTrue(paid == before); // Exactly what he asked for, and only once.
        }
        before = state.storedParts;
        known = state.story;
        isDone = state.story.Knows(Word::Still) && state.story.isCallerShared;
      }
      Assert::IsTrue(isDone);
    }

    TEST_METHOD(NonsenseFromAClientDoesNothing)
    {
      BattleServer server;
      auto [here, there] = LocalLink::CreatePair();
      server.Add(std::move(there));
      here->SendSurely(WriteHello({.isSameVersion = true}));
      RandomSequence random(9);
      for (int i = 0; i < 500; ++i)
      {
        std::vector<std::byte> message(random.Below(200));
        std::ranges::generate(message, [&] { return static_cast<std::byte>(random.Below(256)); });
        here->Send(message);
        here->SendSurely(message);
        server.Step();
      }
      std::vector<std::byte> message;
      SnapshotPacket packet;
      while (here->Receive(message))
      {
        Assert::IsTrue(ReadSnapshot(message, packet));
      }
      Assert::IsTrue(packet.snapshot.outcome == Outcome::Waiting);
    }
  };

} // namespace GameLogicTests
