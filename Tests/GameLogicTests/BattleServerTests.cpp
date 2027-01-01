#include "pch.h"

#include "BattleServer.h"
#include "BattleWire.h"
#include "DelayedLink.h"
#include "LocalLink.h"
#include "Prediction.h"
#include "RegionHost.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    /// The bare minimum of a client: it sends commands and keeps the newest snapshot.
    class TestClient
    {
    public:
      explicit TestClient(BattleServer& _server, const LinkTrouble& _trouble = {})
      {
        auto [here, there] = LocalLink::CreatePair();
        m_link = std::make_unique<DelayedLink>(std::move(here));
        m_link->SetTrouble(_trouble);
        _server.Add(std::move(there));
      }

      void Step(const BattleCommand& _command)
      {
        m_link->Advance(TICK_SECONDS);
        std::vector<std::byte> message;
        SnapshotPacket packet;
        while (m_link->Receive(message))
        {
          Assert::IsTrue(ReadSnapshot(message, packet));
          if (packet.tick > m_latest.tick)
          {
            m_latest = packet;
          }
        }
        ++m_number;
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
      [[nodiscard]] BattleSnapshot Predicted(std::span<const Rock> _rocks) const
      {
        BattleSnapshot state = m_latest.snapshot;
        PlayOn(state, std::span(m_commands).subspan(m_latest.lastCommand), _rocks);
        return state;
      }

    private:
      std::unique_ptr<DelayedLink> m_link;
      std::uint32_t m_number = 0;
      std::vector<BattleCommand> m_commands;
      SnapshotPacket m_latest;
    };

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
        clients.push_back(std::make_unique<TestClient>(server));
      }
      Assert::AreEqual(MAX_COMMANDERS, server.CommanderCount());
      clients.front().reset();
      server.Step();
      Assert::AreEqual(MAX_COMMANDERS - 1, server.CommanderCount());
      clients.push_back(std::make_unique<TestClient>(server));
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
        clients.push_back(std::move(here));
        return host.Add(std::move(there));
      };
      for (std::size_t i = 0; i < 2 * MAX_COMMANDERS; ++i)
      {
        Assert::IsTrue(comesIn());
      }
      Assert::IsFalse(comesIn());
      Assert::IsFalse(clients.back()->IsOpen());
      Assert::AreEqual(2 * MAX_COMMANDERS, host.CommanderCount());
      clients.front().reset();
      host.Step();
      Assert::IsTrue(comesIn());
    }

    TEST_METHOD(ThePredictedShipIsWhereTheServerPutsIt)
    {
      // Half of what makes a slow connection bearable: what the client shows now is what the server decides later. With a bad connection.
      const std::vector<Rock> rocks = BuildRockField();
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
      Progress impossible = progress;
      impossible.skills[1].points = 26;
      const Belongings belongings{.stored = FindSet::FromBits(0b1001), .fitted = FindSet::FromBits(0b10010)};
      const auto listen = [](Link& _link, BattleServer& _server)
      {
        SnapshotPacket packet;
        std::vector<std::byte> message;
        for (std::uint32_t i = 0; i < TICKS_PER_SNAPSHOT; ++i)
        {
          _server.Step();
        }
        while (_link.Receive(message))
        {
          Assert::IsTrue(ReadSnapshot(message, packet));
        }
        return packet;
      };

      BattleServer server;
      auto [here, there] = LocalLink::CreatePair();
      server.Add(std::move(there));
      Assert::IsFalse(listen(*here, server).isIntroduced);
      here->Send(WriteIntroduction(progress, belongings, {}));
      const SnapshotPacket introduced = listen(*here, server);
      Assert::IsTrue(introduced.isIntroduced && introduced.snapshot.ship.progress == progress);
      Assert::IsTrue(BelongingsIn(introduced.snapshot.finds) == belongings && introduced.snapshot.ship.fitted == belongings.fitted);
      Assert::AreEqual(115.0F, introduced.snapshot.ship.hull, 0.01F);
      here->Send(WriteIntroduction({}, {}, {})); // Only once.
      Assert::IsTrue(listen(*here, server).snapshot.ship.progress == progress);

      auto [cheater, seat] = LocalLink::CreatePair();
      server.Add(std::move(seat));
      cheater->Send(WriteIntroduction(impossible, {}, {}));
      Assert::IsTrue(listen(*cheater, server).snapshot.ship.progress == Progress{});

      // Two at one place, from somebody who has learned nothing impossible.
      auto [collector, collectorSeat] = LocalLink::CreatePair();
      server.Add(std::move(collectorSeat));
      collector->Send(WriteIntroduction(progress, {.stored = {}, .fitted = FindSet::FromBits(0b11)}, {}));
      Assert::IsTrue(listen(*collector, server).snapshot.ship.fitted.IsEmpty());

      auto [late, lateSeat] = LocalLink::CreatePair(); // Nobody grows stronger in the middle of a fight.
      server.Add(std::move(lateSeat));
      late->Send(WriteCommands({.firstNumber = 1, .commands = {BattleCommand{}}}));
      static_cast<void>(listen(*late, server));
      late->Send(WriteIntroduction(progress, belongings, {}));
      Assert::IsTrue(listen(*late, server).snapshot.ship.progress == Progress{});
    }

    TEST_METHOD(NonsenseFromAClientDoesNothing)
    {
      BattleServer server;
      auto [here, there] = LocalLink::CreatePair();
      server.Add(std::move(there));
      RandomSequence random(9);
      for (int i = 0; i < 500; ++i)
      {
        std::vector<std::byte> message(random.Below(200));
        std::ranges::generate(message, [&] { return static_cast<std::byte>(random.Below(256)); });
        here->Send(message);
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
