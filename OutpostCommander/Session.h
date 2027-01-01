#pragma once

#include "BattleClient.h"
#include "BattleServer.h"
#include "DelayedLink.h"
#include "ProgressText.h"
#include "QuicLink.h"
#include "TickClock.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/// One player and the server they play on: in this program, or on another computer.
class Session
{
public:
  static constexpr std::uint16_t PORT = 27437; // Below 49152, where Windows hands ports out and sets whole blocks of them aside.

  /// For a commander who has come this far.
  explicit Session(const Game::CommanderRecord& _record, const Game::Story& _story = {});

  void PlayAlone(Game::Scenario _scenario);
  /// Alone, as somebody who has never played: no level, no skill, no find, no part and no story. The delay and the loss stay.
  void StartOver();
  /// Goes on alone, but others can join. Says why in the notes when that is impossible.
  void BeServer();
  void Join(const std::string& _address);

  void ChangeDelay(int _steps) noexcept;
  void ChangeLoss() noexcept;
  void SwitchPrediction() noexcept;

  /// Lets time pass, for the server as well. What was pressed is taken out of the command once a tick has heard it.
  void Advance(float _frameSeconds, Game::BattleCommand& _command, const Game::BattleCommand& _held);
  [[nodiscard]] Game::BattleSnapshot Picture(float _frameSeconds);
  /// False for the first moments of every game. Then Picture is not fit to be seen yet.
  [[nodiscard]] bool IsReady() const noexcept
  {
    return m_client->IsIntroduced();
  }
  /// How far the commander has come by now, and what they own.
  [[nodiscard]] Game::CommanderRecord Record() const noexcept
  {
    return {.progress = m_client->Learned(), .belongings = m_client->Owned()};
  }
  /// How far the commander is in the story by now.
  [[nodiscard]] const Game::Story& Known() const noexcept
  {
    return m_client->Known();
  }
  /// What there is to tell about the connection. Empty when playing alone with nothing changed.
  [[nodiscard]] std::vector<std::string> Notes() const;

private:
  enum class Place : std::uint8_t
  {
    Alone,
    Server,
    Guest
  };

  void Start(Place _place, std::unique_ptr<Neuron::Link> _link);
  void ApplyTrouble() noexcept;

  Game::CommanderRecord m_record; // When the last game began.
  Game::Story m_story;            // This too.
  Place m_place = Place::Alone;
  Game::Scenario m_scenario = Game::Scenario::Salvage;
  Neuron::TickClock m_clock;
  Neuron::LinkTrouble m_trouble;
  bool m_isPredicting = true;
  std::string m_problem;
  // In this order, because whoever listens has to stop before the server that is told about it.
  std::unique_ptr<Game::BattleServer> m_server; // Null for a guest.
  std::unique_ptr<Neuron::QuicListener> m_listener;
  std::unique_ptr<Neuron::DelayedLink> m_link;
  std::unique_ptr<Game::BattleClient> m_client;
};
