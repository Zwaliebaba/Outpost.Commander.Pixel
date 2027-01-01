#include "pch.h"

#include "Session.h"

#include "BattleWire.h"
#include "LocalLink.h"

#include <format>
#include <utility>

using namespace Neuron;
using namespace Game;

Session::Session(const CommanderRecord& _record, const Story& _story)
  : m_record(_record),
    m_story(_story),
    m_clock(TICKS_PER_SECOND)
{
  PlayAlone(m_scenario);
}

void Session::Start(Place _place, std::unique_ptr<Link> _link)
{
  m_place = _place;
  m_problem.clear();
  m_link = std::make_unique<DelayedLink>(std::move(_link));
  m_record = m_client != nullptr ? Record() : m_record; // It goes along to every other game.
  m_story = m_client != nullptr ? m_client->Known() : m_story;
  m_client = std::make_unique<BattleClient>(m_record.progress, m_record.belongings, m_story);
  m_client->SetPrediction(m_isPredicting);
  ApplyTrouble();
}

void Session::PlayAlone(Scenario _scenario)
{
  m_scenario = _scenario;
  m_listener.reset();
  auto [clientEnd, serverEnd] = LocalLink::CreatePair();
  m_server = std::make_unique<BattleServer>(_scenario);
  m_server->Add(std::move(serverEnd));
  Start(Place::Alone, std::move(clientEnd));
}

void Session::StartOver()
{
  m_record = {};
  m_story = {};
  m_client.reset(); // Or what it knows would go along.
  PlayAlone(Scenario::Salvage);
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
    m_listener = std::make_unique<QuicListener>(SERVER_PORT);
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
    auto link = QuicLink::Connect(_address, SERVER_PORT);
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

void Session::Advance(float _frameSeconds, BattleCommand& _command, const BattleCommand& _held)
{
  if (m_listener != nullptr)
  {
    while (std::unique_ptr<QuicLink> link = m_listener->Accept())
    {
      m_server->Add(std::move(link));
    }
  }
  for (std::uint32_t ticks = m_clock.Advance(_frameSeconds); ticks > 0; --ticks)
  {
    m_link->Advance(TICK_SECONDS);
    m_client->Listen(*m_link);
    m_client->Step(_command, *m_link);
    _command = _held;
    if (m_server != nullptr)
    {
      m_server->Step();
    }
  }
}

BattleSnapshot Session::Picture(float _frameSeconds)
{
  return m_client->Picture(_frameSeconds);
}

TextId Session::GuestNote() const
{
  // A server that said no closes the connection soon after, and why is what the player has to know.
  switch (m_client->ServerAnswer())
  {
  case Answer::Full:
    return TextId::NoteFull;
  case Answer::OtherVersion:
    return TextId::NoteOtherVersion;
  default:
    break;
  }
  if (!m_link->IsOpen())
  {
    return TextId::NoteNoConnection;
  }
  return m_client->HasPicture() ? TextId::NoteOtherServer : TextId::NoteConnecting;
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
    notes.push_back(
      FillText(TextOf(TextId::NoteServer), {{"port", std::to_string(SERVER_PORT)}, {"count", std::to_string(m_server->CommanderCount())}}));
  }
  if (m_place == Place::Guest)
  {
    notes.emplace_back(TextOf(GuestNote()));
  }
  const bool isTroubled = m_trouble.roundTripSeconds > 0.0F || m_trouble.lostFraction > 0.0F || !m_isPredicting;
  if (m_place != Place::Alone || isTroubled)
  {
    notes.push_back(FillText(TextOf(TextId::NoteAnswer), {{"milliseconds", std::format("{:.0f}", m_client->AnswerSeconds() * 1000.0F)}}));
  }
  if (isTroubled)
  {
    notes.push_back(FillText(TextOf(m_isPredicting ? TextId::NoteAdded : TextId::NoteAddedNoPrediction),
                             {{"milliseconds", std::format("{:.0f}", m_trouble.roundTripSeconds * 1000.0F)},
                              {"percent", std::format("{:.0f}", m_trouble.lostFraction * 100.0F)}}));
  }
  return notes;
}
