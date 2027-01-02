#include "pch.h"

#include "Session.h"

#include "BattleWire.h"
#include "LocalLink.h"

#include <format>
#include <utility>

using namespace Neuron;
using namespace Game;

namespace
{

  constexpr const char* THIS_COMPUTER = "127.0.0.1";

} // namespace

Session::Session(std::filesystem::path _serverProgram, const CommanderRecord& _record, const Story& _story)
  : m_record(_record),
    m_story(_story),
    m_clock(TICKS_PER_SECOND),
    m_serverProgram(std::move(_serverProgram))
{
  PlayAtHome();
}

void Session::Begin(Place _place)
{
  m_record = m_client != nullptr ? Record() : m_record; // It goes along to every other game.
  m_story = m_client != nullptr ? Known() : m_story;
  m_place = _place;
  m_problem.clear();
  m_client = std::make_unique<BattleClient>(m_record.progress, m_record.belongings, m_story);
  m_client->SetPrediction(m_isPredicting);
  m_quic = nullptr;
  m_link.reset(); // The old server hears it now, and begins anew when nobody else is there.
  m_server.reset();
}

void Session::Use(std::unique_ptr<Link> _link)
{
  m_link = std::make_unique<DelayedLink>(std::move(_link));
  ApplyTrouble();
}

void Session::Connect(const std::string& _address, const std::optional<Digest>& _mark)
{
  auto link = QuicLink::Connect(_address, SERVER_PORT, _mark);
  m_quic = link.get();
  m_isIntroduced = false;
  Use(std::move(link));
}

bool Session::IsIntroduced()
{
  if (m_quic == nullptr || m_isIntroduced)
  {
    return true;
  }
  const std::optional<Digest> mark = m_quic->IsConnected() ? m_quic->ServerMark() : std::nullopt;
  if (!mark.has_value())
  {
    return false;
  }
  m_client->Introduce(m_keys.KeyFor(*mark, m_place == Place::Guest ? m_guestAddress : std::string{}), m_startsOver);
  m_isIntroduced = true;
  return true;
}

void Session::PlayInside(Scenario _scenario)
{
  Begin(Place::Inside);
  auto [clientEnd, serverEnd] = LocalLink::CreatePair();
  m_server = std::make_unique<BattleServer>(_scenario);
  m_server->Add(std::move(serverEnd));
  Use(std::move(clientEnd));
}

void Session::PlayFightOnly()
{
  PlayInside(Scenario::FightOnly);
}

void Session::PlayAtHome()
{
  m_homeTries = 0;
  StartAtHome();
}

void Session::StartAtHome()
{
  Begin(Place::Home);
  m_isAtHome = false;
  m_homeSeconds = 0.0F;
  if (m_process == nullptr || m_process->Look() != ServerProcess::State::Ready)
  {
    m_process.reset(); // The old one has to be gone first.
    m_process = std::make_unique<ServerProcess>(m_serverProgram);
  }
}

void Session::GiveUpHome(const std::string& _reason)
{
  PlayInside(Scenario::Salvage);
  m_problem = TextOf(TextId::NoteInside);
  m_news.push_back("The game goes on without its own server. " + _reason);
}

void Session::TendHome(float _frameSeconds)
{
  constexpr float LONGEST_START_SECONDS = 15.0F; // A virus scanner can look at a new program first.
  constexpr std::uint32_t MOST_TRIES = 3;
  const ServerProcess::State state = m_process->Look();
  if (m_link == nullptr)
  {
    m_homeSeconds += _frameSeconds;
    if (state == ServerProcess::State::Failed || m_homeSeconds > LONGEST_START_SECONDS)
    {
      GiveUpHome(m_process->LastWords());
    }
    else if (state != ServerProcess::State::Starting)
    {
      try
      {
        Connect(THIS_COMPUTER, std::nullopt); // Nobody is in between.
        m_news.emplace_back(state == ServerProcess::State::Ready ? "The game has started its own server"
                                                                 : "This computer has a server already, and the game joins that one");
      }
      catch (const std::exception& error)
      {
        GiveUpHome(error.what());
      }
    }
    return;
  }
  const Answer answer = m_client->ServerAnswer();
  if (answer == Answer::Elsewhere)
  {
    // Coming back by itself would throw out the other computer, which would do the same.
    PlayInside(Scenario::Salvage);
    m_problem = TextOf(TextId::NoteElsewhere);
    m_news.emplace_back("The commander plays on another computer now");
    return;
  }
  if (answer == Answer::Full || answer == Answer::OtherVersion)
  {
    GiveUpHome(std::string(TextOf(answer == Answer::Full ? TextId::NoteFull : TextId::NoteOtherVersion)));
  }
  else if (!m_link->IsOpen())
  {
    ++m_homeTries;
    m_news.emplace_back("The own server is gone");
    if (m_homeTries < MOST_TRIES)
    {
      StartAtHome();
    }
    else
    {
      GiveUpHome(std::string(TextOf(TextId::NoteNoConnection)));
    }
  }
  else if (m_client->HasPicture())
  {
    if (!std::exchange(m_isAtHome, true))
    {
      m_news.emplace_back("The game plays on the own server");
    }
    m_homeTries = 0;
    m_startsOver = false;
  }
}

void Session::StartOver()
{
  m_record = {};
  m_story = {};
  m_client.reset(); // Or what it knows would go along.
  m_startsOver = true;
  PlayAtHome();
}

void Session::Join(const std::string& _address)
{
  if (_address == THIS_COMPUTER)
  {
    PlayAtHome();
    return;
  }
  try
  {
    Begin(Place::Guest);
    m_guestAddress = _address;
    Connect(_address, m_keys.Ring().MarkAt(_address));
  }
  catch (const std::exception& error)
  {
    m_problem = error.what();
  }
}

bool Session::Ask(const AccountRequest& _request)
{
  if (m_link == nullptr || !m_link->IsOpen() || !IsReady())
  {
    return false;
  }
  m_link->SendSurely(WriteAccountRequest(_request));
  return true;
}

void Session::ConnectAgain()
{
  if (m_place == Place::Home)
  {
    StartAtHome();
  }
  else if (m_place == Place::Guest)
  {
    Join(std::string(m_guestAddress));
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
  if (m_link != nullptr)
  {
    m_link->SetTrouble(m_trouble);
  }
}

void Session::SwitchPrediction() noexcept
{
  m_isPredicting = !m_isPredicting;
  m_client->SetPrediction(m_isPredicting);
}

void Session::Advance(float _frameSeconds, BattleCommand& _command, const BattleCommand& _held)
{
  if (m_place == Place::Home)
  {
    TendHome(_frameSeconds);
  }
  for (std::uint32_t ticks = m_clock.Advance(_frameSeconds); ticks > 0 && m_link != nullptr; --ticks)
  {
    m_link->Advance(TICK_SECONDS);
    if (IsIntroduced())
    {
      m_client->Listen(*m_link);
      m_client->Step(_command, *m_link);
    }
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
  case Answer::Elsewhere:
    return TextId::NoteElsewhereGuest;
  default:
    break;
  }
  if (m_quic != nullptr && m_quic->IsOtherServer())
  {
    return TextId::NoteWrongServer;
  }
  if (m_link == nullptr || !m_link->IsOpen())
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
  if (m_place == Place::Guest)
  {
    notes.emplace_back(TextOf(GuestNote()));
  }
  const bool isTroubled = m_trouble.roundTripSeconds > 0.0F || m_trouble.lostFraction > 0.0F || !m_isPredicting;
  if (m_place == Place::Guest || isTroubled)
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
