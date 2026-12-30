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
