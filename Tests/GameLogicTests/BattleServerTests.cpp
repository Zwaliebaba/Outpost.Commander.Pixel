#include "pch.h"

#include "BattleServer.h"
#include "BattleWire.h"
#include "DelayedLink.h"
#include "LocalLink.h"
#include "Prediction.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameLogicTests
{

namespace
{

/// The bare minimum of a client: it sends commands and keeps the newest snapshot.
class TestClient
{
public:
  explicit TestClient(Game::BattleServer& _server, const Neuron::LinkTrouble& _trouble = {})
  {
    auto [here, there] = Neuron::LocalLink::CreatePair();
    m_link = std::make_unique<Neuron::DelayedLink>(std::move(here));
    m_link->SetTrouble(_trouble);
    _server.Add(std::move(there));
  }

  void Step(const Game::BattleCommand& _command)
  {
    m_link->Advance(Game::TICK_SECONDS);
    std::vector<std::byte> message;
    Game::SnapshotPacket packet;
    while (m_link->Receive(message))
    {
      Assert::IsTrue(Game::ReadSnapshot(message, packet));
      if (packet.tick > m_latest.tick)
      {
        m_latest = packet;
      }
    }
    ++m_number;
    m_commands.push_back(_command);
    if (m_number % Game::TICKS_PER_COMMAND_PACKET == 0)
    {
      const std::size_t count = std::min(m_commands.size(), Game::MAX_COMMANDS_PER_PACKET);
      Game::CommandPacket sent;
      sent.firstNumber = m_number - static_cast<std::uint32_t>(count) + 1;
      sent.commands.assign(m_commands.end() - static_cast<std::ptrdiff_t>(count), m_commands.end());
      m_link->Send(Game::WriteCommands(sent));
    }
  }
  [[nodiscard]] const Game::SnapshotPacket& Latest() const noexcept
  {
    return m_latest;
  }
  /// The latest snapshot, played on with everything the server had not heard.
  [[nodiscard]] Game::BattleSnapshot Predicted(std::span<const Game::Rock> _rocks) const
  {
    Game::BattleSnapshot state = m_latest.snapshot;
    Game::PlayOn(state, std::span(m_commands).subspan(m_latest.lastCommand), _rocks);
    return state;
  }

private:
  std::unique_ptr<Neuron::DelayedLink> m_link;
  std::uint32_t m_number = 0;
  std::vector<Game::BattleCommand> m_commands;
  Game::SnapshotPacket m_latest;
};

} // namespace

TEST_CLASS(BattleServerTests)
{
public:
  TEST_METHOD(TwoCommandersSeeEachOther)
  {
    Game::BattleServer server;
    TestClient first(server);
    TestClient second(server);
    Game::BattleCommand fly;
    fly.input.thrust = true;
    fly.aimPosition = {200.0F, -200.0F};
    for (int i = 0; i < 60; ++i)
    {
      first.Step(fly);
      second.Step({});
      server.Step();
    }
    const Game::BattleSnapshot here = first.Latest().snapshot;
    const Game::BattleSnapshot there = second.Latest().snapshot;
    Assert::IsTrue(here.friends.size() == 1 && there.friends.size() == 1);
    Assert::AreEqual(here.ship.flight.position.x, there.friends[0].position.x, 0.01F);
    Assert::IsTrue(here.ship.flight.position.x > 10.0F);
    Assert::IsTrue(there.outcome == Game::Outcome::Fighting); // One of them began, so it began for both.
  }

  TEST_METHOD(WhoLeavesMakesRoomAndAFifthIsRefused)
  {
    Game::BattleServer server;
    std::vector<std::unique_ptr<TestClient>> clients;
    for (std::size_t i = 0; i <= Game::MAX_COMMANDERS; ++i)
    {
      clients.push_back(std::make_unique<TestClient>(server));
    }
    Assert::AreEqual(Game::MAX_COMMANDERS, server.CommanderCount());
    clients.front().reset();
    server.Step();
    Assert::AreEqual(Game::MAX_COMMANDERS - 1, server.CommanderCount());
    clients.push_back(std::make_unique<TestClient>(server));
    Assert::AreEqual(Game::MAX_COMMANDERS, server.CommanderCount());
  }

  TEST_METHOD(ThePredictedShipIsWhereTheServerPutsIt)
  {
    // Half of what makes a slow connection bearable: what the client shows now is what the server decides later. With a bad connection.
    const std::vector<Game::Rock> rocks = Game::BuildRockField();
    Game::BattleServer server;
    TestClient client(server, {.roundTripSeconds = 0.15F, .lostFraction = 0.05F});
    Neuron::RandomSequence random(5);
    Game::BattleCommand command;
    std::vector<Game::ShipState> shown(1); // After which command the ship was shown where.
    float largestError = 0.0F;
    std::uint32_t checkCount = 0;
    std::uint32_t lastTick = 0;
    for (std::uint32_t i = 0; i < 6 * Game::TICKS_PER_SECOND; ++i)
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
      const Game::SnapshotPacket& latest = client.Latest();
      if (latest.tick > lastTick && latest.tick > Game::TICKS_PER_SECOND)
      {
        const Game::ShipState& then = shown[latest.lastCommand];
        const Game::ShipState& truth = latest.snapshot.ship.flight;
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
    constexpr std::uint32_t LIMIT_TICKS = 250 * Game::TICKS_PER_SECOND;
    constexpr std::uint32_t OUTSIDE_TICKS = Game::TICKS_PER_SECOND / 4;
    Game::BattleServer server(Game::Scenario::FightOnly, {.x = 12, .y = -7});
    TestClient client(server, {.roundTripSeconds = 0.2F});
    std::vector<Game::CombatShip> shown(1);
    std::uint32_t outsideCount = 0;
    for (std::uint32_t i = 0; i < LIMIT_TICKS && outsideCount < OUTSIDE_TICKS; ++i)
    {
      // Far from the edge only every tenth tick is looked at. From 300 units on all of them, and from 100 units on they are compared.
      const float untilEdgeUnits = Game::SECTOR_UNITS / 2.0F - std::abs(shown.back().flight.position.x);
      client.Step({.input = {.thrust = true}, .aimPosition = {shown.back().flight.position.x - 1000.0F, 0.0F}});
      server.Step();
      constexpr std::uint32_t TICKS_BETWEEN_LOOKS = 10;
      shown.push_back(untilEdgeUnits < 300.0F || i % TICKS_BETWEEN_LOOKS == 0 ? client.Predicted({}).ship : shown.back());
      const Game::SnapshotPacket& latest = client.Latest();
      if (untilEdgeUnits < 100.0F && latest.tick > 0)
      {
        const Game::CombatShip& truth = latest.snapshot.ship;
        const Game::CombatShip& then = shown[latest.lastCommand];
        const DirectX::XMFLOAT2 place = Game::PlaceSeenFrom(truth.sector, then.sector, then.flight.position);
        Assert::AreEqual(truth.flight.position.x, place.x, 20.0F); // As in the test above.
        outsideCount += Game::IsInRegion(latest.snapshot) ? 0U : 1U;
      }
    }
    Assert::AreEqual(OUTSIDE_TICKS, outsideCount);
    Assert::IsTrue(client.Latest().snapshot.ship.sector == Game::Sector{11, -7});
  }

  TEST_METHOD(ACommanderSaysOnceHowFarTheyHaveCome)
  {
    Game::Progress progress;
    progress.level = 4;
    progress.skills[1].points = 20;
    Game::Progress impossible = progress;
    impossible.skills[1].points = 26;
    const Game::Belongings belongings{.stored = Game::FindSet::FromBits(0b1001), .fitted = Game::FindSet::FromBits(0b10010)};
    const auto listen = [](Neuron::Link& _link, Game::BattleServer& _server)
    {
      Game::SnapshotPacket packet;
      std::vector<std::byte> message;
      for (std::uint32_t i = 0; i < Game::TICKS_PER_SNAPSHOT; ++i)
      {
        _server.Step();
      }
      while (_link.Receive(message))
      {
        Assert::IsTrue(Game::ReadSnapshot(message, packet));
      }
      return packet;
    };

    Game::BattleServer server;
    auto [here, there] = Neuron::LocalLink::CreatePair();
    server.Add(std::move(there));
    Assert::IsFalse(listen(*here, server).isIntroduced);
    here->Send(Game::WriteIntroduction(progress, belongings, {}));
    const Game::SnapshotPacket introduced = listen(*here, server);
    Assert::IsTrue(introduced.isIntroduced && introduced.snapshot.ship.progress == progress);
    Assert::IsTrue(Game::BelongingsIn(introduced.snapshot.finds) == belongings && introduced.snapshot.ship.fitted == belongings.fitted);
    Assert::AreEqual(115.0F, introduced.snapshot.ship.hull, 0.01F);
    here->Send(Game::WriteIntroduction({}, {}, {})); // Only once.
    Assert::IsTrue(listen(*here, server).snapshot.ship.progress == progress);

    auto [cheater, seat] = Neuron::LocalLink::CreatePair();
    server.Add(std::move(seat));
    cheater->Send(Game::WriteIntroduction(impossible, {}, {}));
    Assert::IsTrue(listen(*cheater, server).snapshot.ship.progress == Game::Progress{});

    // Two at one place, from somebody who has learned nothing impossible.
    auto [collector, collectorSeat] = Neuron::LocalLink::CreatePair();
    server.Add(std::move(collectorSeat));
    collector->Send(Game::WriteIntroduction(progress, {.stored = {}, .fitted = Game::FindSet::FromBits(0b11)}, {}));
    Assert::IsTrue(listen(*collector, server).snapshot.ship.fitted.IsEmpty());

    auto [late, lateSeat] = Neuron::LocalLink::CreatePair(); // Nobody grows stronger in the middle of a fight.
    server.Add(std::move(lateSeat));
    late->Send(Game::WriteCommands({.firstNumber = 1, .commands = {Game::BattleCommand{}}}));
    static_cast<void>(listen(*late, server));
    late->Send(Game::WriteIntroduction(progress, belongings, {}));
    Assert::IsTrue(listen(*late, server).snapshot.ship.progress == Game::Progress{});
  }

  TEST_METHOD(NonsenseFromAClientDoesNothing)
  {
    Game::BattleServer server;
    auto [here, there] = Neuron::LocalLink::CreatePair();
    server.Add(std::move(there));
    Neuron::RandomSequence random(9);
    for (int i = 0; i < 500; ++i)
    {
      std::vector<std::byte> message(random.Below(200));
      std::ranges::generate(message, [&] { return static_cast<std::byte>(random.Below(256)); });
      here->Send(message);
      server.Step();
    }
    std::vector<std::byte> message;
    Game::SnapshotPacket packet;
    while (here->Receive(message))
    {
      Assert::IsTrue(Game::ReadSnapshot(message, packet));
    }
    Assert::IsTrue(packet.snapshot.outcome == Game::Outcome::Waiting);
  }
};

} // namespace GameLogicTests
