#pragma once

#include "AddressLookup.h"
#include "BattleClient.h"
#include "BattleServer.h"
#include "ConnectionView.h"
#include "DelayedLink.h"
#include "GameTexts.h"
#include "KeyFile.h"
#include "ProgressText.h"
#include "QuicLink.h"
#include "ServerProcess.h"
#include "TickClock.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/// One player and the server they play on. There is one server, at one address, and the game goes there by itself. Only on the computer that
/// has this address, the game also starts the server when it does not run yet, and stops it again (Design/ADR/ADR-031-own-server.md).
class Session
{
public:
  /// For a commander who has come this far.
  Session(std::filesystem::path _serverProgram, std::string _address, const Game::CommanderRecord& _record, const Game::Story& _story);

  /// Goes to the server, also when the game is there already. The server decides anew who this computer is.
  void Connect();
  /// Only the fight, inside this program, to test it.
  void PlayFightOnly();
  /// As somebody who has never played: no level, no skill, no find, no part and no story. The account, the delay and the loss stay.
  void StartOver();

  void ChangeDelay(int _steps) noexcept;
  void ChangeLoss() noexcept;
  void SwitchPrediction() noexcept;

  /// Sends something about the account. Returns false when there is no server to hear it.
  [[nodiscard]] bool Ask(const Game::AccountRequest& _request);
  [[nodiscard]] std::vector<Game::AccountReply> TakeAccountReplies()
  {
    return m_client->TakeAccountReplies();
  }
  /// False when it plays inside this program.
  [[nodiscard]] bool IsOnServer() const noexcept
  {
    return m_place == Place::Server;
  }
  /// The server lets nobody play from here before they have made a passkey or signed in.
  [[nodiscard]] bool NeedsPasskey() const noexcept;
  /// Whether this computer knows a commander who has done anything yet.
  [[nodiscard]] bool HasCommander() const noexcept
  {
    return Record() != Game::CommanderRecord{} || Known() != Game::Story{};
  }
  /// How it stands as long as nobody can play. Nothing when somebody can, or has to sign in first.
  [[nodiscard]] std::optional<Game::TextId> Trouble() const noexcept;
  /// The same with all that helps to find out why. Connecting as long as there is no trouble.
  [[nodiscard]] Game::ConnectionState Connection() const;
  /// The server went away in the middle of the game, and the commander does not play again yet.
  [[nodiscard]] bool HasLostGame() const noexcept
  {
    return m_hasLostGame;
  }
  /// How much of the time has passed after which a server that says nothing is gone. 0 as long as it talks.
  [[nodiscard]] float SilentFraction() const noexcept;
  /// Who the server is that answers. Nothing when there is none, or only the one inside the game.
  [[nodiscard]] std::optional<Neuron::Digest> ServerMark() const
  {
    return m_quic != nullptr ? m_quic->ServerMark() : std::nullopt;
  }

  /// Lets time pass, for the server as well. What was pressed is taken out of the command once a tick has heard it.
  void Advance(float _frameSeconds, Game::BattleCommand& _command, const Game::BattleCommand& _held);
  [[nodiscard]] Game::BattleSnapshot Picture(float _frameSeconds);
  /// False for the first moments of every game. Then Picture is not fit to be seen yet.
  [[nodiscard]] bool IsReady() const noexcept
  {
    return m_client->HasPicture();
  }
  /// How far the commander has come by now, and what they own.
  [[nodiscard]] Game::CommanderRecord Record() const noexcept
  {
    return {.progress = m_client->Learned(), .belongings = m_client->Owned()};
  }
  /// Only the first game on this computer writes its commander to the files.
  [[nodiscard]] bool OwnsFiles() const noexcept
  {
    return m_keys.IsFirstGame();
  }
  /// How far that commander is in the story by now.
  [[nodiscard]] const Game::Story& Known() const noexcept
  {
    return m_client->Known();
  }
  /// What there is to tell about the connection while somebody plays.
  [[nodiscard]] std::vector<std::string> Notes() const;
  void AddNews(std::string _news)
  {
    m_news.push_back(std::move(_news));
  }
  /// What happened with the server since the last call, for the log.
  [[nodiscard]] std::vector<std::string> TakeNews()
  {
    return std::exchange(m_news, {});
  }

private:
  enum class Place : std::uint8_t
  {
    Server,
    Inside // On a server in this program, without a network.
  };

  /// Ends the game that goes on, and begins one without a server yet.
  void Begin(Place _place);
  void Use(std::unique_ptr<Neuron::Link> _link);
  /// Says who the player is, once it is clear who the server is. Returns false as long as it is not.
  [[nodiscard]] bool IsIntroduced();
  /// Whether it is known which computer the server is. Looks the name up when it is not.
  [[nodiscard]] bool IsServerFound();
  /// Connects as soon as it is time and the server is ready.
  void GoToServer(float _frameSeconds);
  /// Notices when the server answers, says no or is gone.
  void WatchServer();
  /// Whether the server on this computer runs. Starts it when it does not.
  [[nodiscard]] bool IsServerReady(float _frameSeconds);
  /// It did not work, for this reason. Tries again after a while, or only when the player wants it.
  void GiveUp(Game::TextId _trouble, std::string _news, bool _triesAgain);
  void ApplyTrouble() noexcept;

  Game::CommanderRecord m_record; // When the last game began.
  Game::Story m_story;            // This too.
  Place m_place = Place::Server;
  std::string m_address;      // Or a name.
  std::string m_foundAddress; // Behind it, as it was found the last time.
  std::string m_ownAddresses;
  bool m_isHere = false;                 // It is one of this computer.
  std::optional<Game::TextId> m_refusal; // Why it did not work the last time.
  bool m_triesAgain = true;
  float m_pauseSeconds = 0.0F;      // Until the next try.
  std::uint32_t m_failureCount = 0; // Tries since the last time that it worked.
  bool m_hasLostGame = false;
  float m_startSeconds = 0.0F; // Of waiting until the server on this computer is ready.
  bool m_isPlaying = false;    // The server has sent a picture.
  Neuron::TickClock m_clock;
  Neuron::LinkTrouble m_trouble;
  bool m_isPredicting = true;
  KeyFile m_keys;
  bool m_startsOver = false; // The next server has to forget this commander first.
  bool m_isIntroduced = false;
  std::string m_lastNews; // About the server. The same again is no news.
  std::vector<std::string> m_news;
  std::optional<Neuron::AddressLookup> m_lookup; // For this try. The next one asks again, because a name can move.
  std::filesystem::path m_serverProgram;
  std::unique_ptr<ServerProcess> m_process;     // Before the link, so that the game says goodbye before its server stops.
  std::unique_ptr<Game::BattleServer> m_server; // Only inside.
  Neuron::QuicLink* m_quic = nullptr;           // Inside the link, or null without a network.
  std::unique_ptr<Neuron::DelayedLink> m_link;  // Null as long as there is no server to talk to.
  std::unique_ptr<Game::BattleClient> m_client;
};
