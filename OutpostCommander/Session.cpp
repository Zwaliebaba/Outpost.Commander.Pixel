#include "pch.h"

#include "Session.h"

#include "BattleWire.h"
#include "LocalLink.h"
#include "OwnAddress.h"

#include <format>
#include <utility>

using namespace Neuron;
using namespace Game;

Session::Session(std::filesystem::path _serverProgram, std::string _address, const CommanderRecord& _record, const Story& _story)
  : m_record(_record),
    m_story(_story),
    m_address(std::move(_address)),
    m_clock(TICKS_PER_SECOND),
    m_serverProgram(std::move(_serverProgram))
{
  for (const std::string& address : Neuron::OwnAddresses())
  {
    m_ownAddresses += m_ownAddresses.empty() ? address : ", " + address;
  }
  m_ownAddresses = m_ownAddresses.empty() ? "-" : m_ownAddresses; // No network.
  Connect();
}

void Session::Begin(Place _place)
{
  m_record = m_client != nullptr ? Record() : m_record; // It goes along to every other game.
  m_story = m_client != nullptr ? Known() : m_story;
  m_place = _place;
  m_refusal.reset();
  m_lookup.reset();
  m_triesAgain = true;
  m_pauseSeconds = 0.0F;
  m_startSeconds = 0.0F;
  m_isPlaying = false;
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

void Session::Connect()
{
  Begin(Place::Server);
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
  m_client->Introduce(m_keys.KeyFor(*mark, m_isHere ? std::string{} : m_address), m_startsOver);
  m_isIntroduced = true;
  return true;
}

void Session::PlayFightOnly()
{
  m_hasLostGame = false;
  Begin(Place::Inside);
  auto [clientEnd, serverEnd] = LocalLink::CreatePair();
  m_server = std::make_unique<BattleServer>(Scenario::FightOnly);
  m_server->Add(std::move(serverEnd));
  Use(std::move(clientEnd));
}

void Session::GiveUp(TextId _trouble, std::string _news, bool _triesAgain)
{
  const bool wasPlaying = m_client->HasPicture();
  m_hasLostGame = m_hasLostGame || wasPlaying;
  m_failureCount = wasPlaying ? 0 : m_failureCount + 1;
  Begin(Place::Server);
  m_refusal = _trouble;
  m_triesAgain = _triesAgain;
  m_pauseSeconds = CONNECTION_PAUSE_SECONDS;
  if (m_process != nullptr && m_process->Look() != ServerProcess::State::Ready)
  {
    m_process.reset(); // The next try starts a new one.
  }
  if (_news != m_lastNews)
  {
    m_lastNews = _news;
    m_news.push_back(std::move(_news));
  }
}

bool Session::IsServerFound()
{
  if (!m_lookup.has_value())
  {
    m_lookup.emplace(m_address);
  }
  const std::optional<std::vector<std::string>> found = m_lookup->Found();
  if (!found.has_value())
  {
    return false;
  }
  if (found->empty())
  {
    m_foundAddress.clear();
    m_isHere = false;
    GiveUp(TextId::LinkNoName, "Nobody knows the address of " + m_address, true);
    return false;
  }
  const auto own = std::ranges::find_if(*found, [](const std::string& _one) { return IsOwnAddress(_one); });
  m_isHere = own != found->end();
  m_foundAddress = m_isHere ? *own : found->front();
  return true;
}

bool Session::IsServerReady(float _frameSeconds)
{
  constexpr float LONGEST_START_SECONDS = 15.0F; // A virus scanner can look at a new program first.
  if (!m_isHere)
  {
    return true; // Nobody can tell from here.
  }
  if (m_process == nullptr)
  {
    m_process = std::make_unique<ServerProcess>(m_serverProgram);
  }
  m_startSeconds += _frameSeconds;
  const ServerProcess::State state = m_process->Look();
  if (state == ServerProcess::State::Failed || (state == ServerProcess::State::Starting && m_startSeconds > LONGEST_START_SECONDS))
  {
    GiveUp(TextId::LinkNotStarted, "The server on this computer does not start. " + m_process->LastWords(), true);
    return false;
  }
  return state != ServerProcess::State::Starting;
}

void Session::GoToServer(float _frameSeconds)
{
  m_pauseSeconds -= _frameSeconds;
  if (!m_triesAgain || m_pauseSeconds > 0.0F || !IsServerFound() || !IsServerReady(_frameSeconds))
  {
    return;
  }
  try
  {
    // On this computer nobody is in between, and no firewall or VPN should be either. So it does not go through the network card.
    auto link = QuicLink::Connect(m_isHere ? std::string("127.0.0.1") : m_foundAddress, SERVER_PORT,
                                  m_isHere ? std::nullopt : m_keys.Ring().MarkAt(m_address));
    m_quic = link.get();
    m_isIntroduced = false;
    Use(std::move(link));
  }
  catch (const std::exception& error)
  {
    GiveUp(TextId::LinkNoAnswer, error.what(), true);
  }
}

void Session::WatchServer()
{
  // A server that said no closes the connection soon after, and why is what the player has to know.
  switch (m_client->ServerAnswer())
  {
  case Answer::Full:
    GiveUp(TextId::LinkFull, "The server is full", true);
    return;
  case Answer::OtherVersion:
    GiveUp(TextId::LinkOtherVersion, "The server has another version of the game", true);
    return;
  case Answer::Elsewhere:
    // Coming back by itself would throw out the other computer, which would do the same.
    GiveUp(TextId::LinkElsewhere, "The commander plays on another computer now", false);
    return;
  case Answer::NeedsPasskey:
    if (constexpr std::string_view NEWS = "The server wants a passkey first"; m_lastNews != NEWS)
    {
      m_lastNews = NEWS;
      m_news.push_back(m_lastNews);
    }
    break;
  default:
    break;
  }
  if (m_quic->IsOtherServer())
  {
    GiveUp(TextId::LinkWrongServer, "Another server than before answers at " + m_address, false);
  }
  else if (!m_link->IsOpen())
  {
    const bool hasAnswered = m_quic->IsConnected();
    const std::string why = std::format("The server at {} ({}) {} (0x{:08X}). This computer has {}{}", m_address, m_foundAddress,
                                        hasAnswered ? "ended the connection" : "does not answer", m_quic->EndCode(), m_ownAddresses,
                                        m_isHere ? ", and is the one with the server" : "");
    GiveUp(hasAnswered ? TextId::LinkEnded : TextId::LinkNoAnswer, why, true);
  }
  else if (m_client->HasPicture() && !std::exchange(m_isPlaying, true))
  {
    m_startsOver = false;
    m_hasLostGame = false;
    m_failureCount = 0;
    m_lastNews = "The game plays on the server at " + m_address;
    m_news.push_back(m_lastNews);
    if (m_process != nullptr && m_process->Look() == ServerProcess::State::Ready)
    {
      m_news.emplace_back("It is the one that this game has started");
    }
  }
}

bool Session::NeedsPasskey() const noexcept
{
  return m_link != nullptr && m_client->ServerAnswer() == Answer::NeedsPasskey;
}

std::optional<TextId> Session::Trouble() const noexcept
{
  if (IsReady() || NeedsPasskey())
  {
    return std::nullopt;
  }
  return m_refusal.value_or(TextId::LinkConnecting);
}

ConnectionState Session::Connection() const
{
  return {.trouble = Trouble().value_or(TextId::LinkConnecting),
          .address = m_address,
          .foundAddress = m_foundAddress,
          .ownAddresses = m_ownAddresses,
          .isHere = m_isHere,
          .wasPlaying = m_hasLostGame,
          .tryNumber = m_failureCount + 1,
          .triesAgain = m_triesAgain,
          .pauseSeconds = std::max(m_pauseSeconds, 0.0F)};
}

float Session::SilentFraction() const noexcept
{
  constexpr float HICCUP_SECONDS = 1.0F; // Not worth a word.
  constexpr float GONE_SECONDS = static_cast<float>(Neuron::GONE_AFTER_MILLISECONDS) / 1000.0F;
  const float silentSeconds = m_place == Place::Server ? m_client->SilentSeconds() : 0.0F;
  return silentSeconds < HICCUP_SECONDS ? 0.0F : std::min(silentSeconds / GONE_SECONDS, 1.0F);
}

void Session::StartOver()
{
  m_hasLostGame = false;
  m_record = {};
  m_story = {};
  m_client.reset(); // Or what it knows would go along.
  m_startsOver = true;
  Connect();
}

bool Session::Ask(const AccountRequest& _request)
{
  if (m_link == nullptr || !m_link->IsOpen() || (!IsReady() && !NeedsPasskey()))
  {
    return false;
  }
  m_link->SendSurely(WriteAccountRequest(_request));
  return true;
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
  if (m_place == Place::Server && m_link == nullptr)
  {
    GoToServer(_frameSeconds);
  }
  else if (m_place == Place::Server)
  {
    WatchServer();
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

std::vector<std::string> Session::Notes() const
{
  std::vector<std::string> notes;
  const bool isTroubled = m_trouble.roundTripSeconds > 0.0F || m_trouble.lostFraction > 0.0F || !m_isPredicting;
  if ((m_place == Place::Server && !m_isHere) || isTroubled)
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
