#pragma once

#include "BattleClient.h"
#include "BattleServer.h"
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
#include <string>
#include <utility>
#include <vector>

/// One player and the server they play on: the one that the game starts for itself, or one on another computer.
class Session
{
public:
  /// For a commander who has come this far, and with the server program to play on.
  Session(std::filesystem::path _serverProgram, const Game::CommanderRecord& _record, const Game::Story& _story);

  /// On the own server, from the start of a round. It is started when it does not run yet. If that fails, the game goes on without it.
  void PlayAtHome();
  /// Only the fight, inside this program, to test it.
  void PlayFightOnly();
  /// At home, as somebody who has never played: no level, no skill, no find, no part and no story. The delay and the loss stay.
  void StartOver();
  /// On a server of somebody else. The own one goes on, because a friend can be there.
  void Join(const std::string& _address);

  void ChangeDelay(int _steps) noexcept;
  void ChangeLoss() noexcept;
  void SwitchPrediction() noexcept;

  /// Sends something about the account. Returns false when there is no server to hear it.
  [[nodiscard]] bool Ask(const Game::AccountRequest& _request);
  [[nodiscard]] std::vector<Game::AccountReply> TakeAccountReplies()
  {
    return m_client->TakeAccountReplies();
  }
  /// To the same server, which decides anew who this computer is.
  void ConnectAgain();
  /// Who the server is that answers. Nothing when there is none, or only the one inside the game.
  [[nodiscard]] std::optional<Neuron::Digest> ServerMark() const
  {
    return m_quic != nullptr ? m_quic->ServerMark() : std::nullopt;
  }
  /// Empty at home.
  [[nodiscard]] std::string GuestAddress() const
  {
    return m_place == Place::Guest ? m_guestAddress : std::string{};
  }

  /// Lets time pass, for the server as well. What was pressed is taken out of the command once a tick has heard it.
  void Advance(float _frameSeconds, Game::BattleCommand& _command, const Game::BattleCommand& _held);
  [[nodiscard]] Game::BattleSnapshot Picture(float _frameSeconds);
  /// False for the first moments of every game. Then Picture is not fit to be seen yet.
  [[nodiscard]] bool IsReady() const noexcept
  {
    return m_client->HasPicture();
  }
  /// How far the commander of this computer has come by now, and what they own. On a server of somebody else they are another one, and what
  /// they do there changes nothing here.
  [[nodiscard]] Game::CommanderRecord Record() const noexcept
  {
    return m_place == Place::Guest ? m_record : Game::CommanderRecord{.progress = m_client->Learned(), .belongings = m_client->Owned()};
  }
  /// Only the first game on this computer writes its commander to the files.
  [[nodiscard]] bool OwnsFiles() const noexcept
  {
    return m_keys.IsFirstGame();
  }
  /// How far that commander is in the story by now.
  [[nodiscard]] const Game::Story& Known() const noexcept
  {
    return m_place == Place::Guest ? m_story : m_client->Known();
  }
  /// What there is to tell about the connection. Empty when playing alone with nothing changed.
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
    Home,   // On the own server.
    Inside, // On a server in this program, without a network.
    Guest   // On a server of somebody else.
  };

  /// Ends the game that goes on, and begins one without a server yet.
  void Begin(Place _place);
  void Use(std::unique_ptr<Neuron::Link> _link);
  /// Connects to a server, and throws when that is impossible.
  void Connect(const std::string& _address, const std::optional<Neuron::Digest>& _mark);
  /// Says who the player is, once it is clear who the server is. Returns false as long as it is not.
  [[nodiscard]] bool IsIntroduced();
  void PlayInside(Game::Scenario _scenario);
  void StartAtHome();
  /// Goes to the own server as soon as it is ready, and starts it again when it is gone.
  void TendHome(float _frameSeconds);
  void GiveUpHome(const std::string& _reason);
  void ApplyTrouble() noexcept;
  /// How it stands with the server of somebody else.
  [[nodiscard]] Game::TextId GuestNote() const;

  Game::CommanderRecord m_record; // When the last game began.
  Game::Story m_story;            // This too.
  Place m_place = Place::Home;
  std::uint32_t m_homeTries = 0; // Since the last picture from there.
  bool m_isAtHome = false;       // The own server has sent a picture.
  float m_homeSeconds = 0.0F;    // Of waiting until the own server is ready.
  Neuron::TickClock m_clock;
  Neuron::LinkTrouble m_trouble;
  bool m_isPredicting = true;
  KeyFile m_keys;
  bool m_startsOver = false; // The next server has to forget this commander first.
  bool m_isIntroduced = false;
  std::string m_guestAddress;
  std::string m_problem;
  std::vector<std::string> m_news;
  std::filesystem::path m_serverProgram;
  std::unique_ptr<ServerProcess> m_process;     // Before the link, so that the game says goodbye before its server stops.
  std::unique_ptr<Game::BattleServer> m_server; // Only inside.
  Neuron::QuicLink* m_quic = nullptr;           // Inside the link, or null without a network.
  std::unique_ptr<Neuron::DelayedLink> m_link;  // Null as long as there is no server to talk to.
  std::unique_ptr<Game::BattleClient> m_client;
};
