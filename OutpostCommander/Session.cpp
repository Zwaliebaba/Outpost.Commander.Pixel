#include "pch.h"

#include "Session.h"

#include "LocalLink.h"

#include <format>
#include <utility>

Session::Session(const Game::CommanderRecord& _record, const Game::Story& _story)
  : m_record(_record),
    m_story(_story),
    m_clock(Game::TICKS_PER_SECOND)
{
  PlayAlone(m_scenario);
}

void Session::Start(Place _place, std::unique_ptr<Neuron::Link> _link)
{
  m_place = _place;
  m_problem.clear();
  m_link = std::make_unique<Neuron::DelayedLink>(std::move(_link));
  m_record = m_client != nullptr ? Record() : m_record; // It goes along to every other game.
  m_story = m_client != nullptr ? m_client->Known() : m_story;
  m_client = std::make_unique<Game::BattleClient>(m_record.progress, m_record.belongings, m_story);
  m_client->SetPrediction(m_isPredicting);
  ApplyTrouble();
}

void Session::PlayAlone(Game::Scenario _scenario)
{
  m_scenario = _scenario;
  m_listener.reset();
  auto [clientEnd, serverEnd] = Neuron::LocalLink::CreatePair();
  m_server = std::make_unique<Game::BattleServer>(_scenario);
  m_server->Add(std::move(serverEnd));
  Start(Place::Alone, std::move(clientEnd));
}

void Session::StartStoryOver()
{
  m_record = Record();
  m_story = {};
  m_client.reset(); // Or what it knows would go along.
  PlayAlone(Game::Scenario::Salvage);
}

void Session::BeServer()
{
  if (m_place == Place::Server)
  {
    return;
  }
  PlayAlone(m_scenario);
  try
  {
    m_listener = std::make_unique<Neuron::QuicListener>(PORT);
    m_place = Place::Server;
  }
  catch (const std::exception& error)
  {
    m_problem = error.what();
  }
}

void Session::Join(const std::string& _address)
{
  try
  {
    auto link = Neuron::QuicLink::Connect(_address, PORT);
    m_listener.reset();
    m_server.reset();
    Start(Place::Guest, std::move(link));
  }
  catch (const std::exception& error)
  {
    m_problem = error.what();
  }
}

void Session::ChangeDelay(int _steps) noexcept
{
  constexpr float STEP_SECONDS = 0.05F;
  constexpr float MAX_SECONDS = 0.5F;
  m_trouble.roundTripSeconds = std::clamp(m_trouble.roundTripSeconds + static_cast<float>(_steps) * STEP_SECONDS, 0.0F, MAX_SECONDS);
  ApplyTrouble();
}

void Session::ChangeLoss() noexcept
{
  constexpr float STEP = 0.05F;
  constexpr float MAX = 0.11F;
  const float lost = m_trouble.lostFraction + STEP;
  m_trouble.lostFraction = lost > MAX ? 0.0F : lost;
  ApplyTrouble();
}

void Session::ApplyTrouble() noexcept
{
  m_link->SetTrouble(m_trouble);
}

void Session::SwitchPrediction() noexcept
{
  m_isPredicting = !m_isPredicting;
  m_client->SetPrediction(m_isPredicting);
}

void Session::Advance(float _frameSeconds, Game::BattleCommand& _command, const Game::BattleCommand& _held)
{
  if (m_listener != nullptr)
  {
    while (std::unique_ptr<Neuron::QuicLink> link = m_listener->Accept())
    {
      m_server->Add(std::move(link));
    }
  }
  for (std::uint32_t ticks = m_clock.Advance(_frameSeconds); ticks > 0; --ticks)
  {
    m_link->Advance(Game::TICK_SECONDS);
    m_client->Listen(*m_link);
    m_client->Step(_command, *m_link);
    _command = _held;
    if (m_server != nullptr)
    {
      m_server->Step();
    }
  }
}

Game::BattleSnapshot Session::Picture(float _frameSeconds)
{
  return m_client->Picture(_frameSeconds);
}

std::vector<std::string> Session::Notes() const
{
  std::vector<std::string> notes;
  if (!m_problem.empty())
  {
    notes.push_back(m_problem);
  }
  if (m_place == Place::Server)
  {
    notes.push_back(std::format("Server on port {}, {} here", PORT, m_server->CommanderCount()));
  }
  if (m_place == Place::Guest)
  {
    const std::string_view online = m_client->HasPicture() ? "On another server" : "Connecting";
    notes.emplace_back(m_link->IsOpen() ? online : "No connection. F1 to play alone, F3 to join again");
  }
  const bool isTroubled = m_trouble.roundTripSeconds > 0.0F || m_trouble.lostFraction > 0.0F || !m_isPredicting;
  if (m_place != Place::Alone || isTroubled)
  {
    notes.push_back(std::format("Answer after {:.0f} ms", m_client->AnswerSeconds() * 1000.0F));
  }
  if (isTroubled)
  {
    notes.push_back(std::format("Added: {:.0f} ms, {:.0f} of 100 lost{}", m_trouble.roundTripSeconds * 1000.0F,
                                m_trouble.lostFraction * 100.0F, m_isPredicting ? "" : ", no prediction"));
  }
  return notes;
}
