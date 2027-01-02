#pragma once

#include "AccountMessages.h"
#include "AccountView.h"
#include "PasskeyPrompt.h"
#include "Session.h"

#include <string>
#include <vector>

/// Carries what the player wants on the account screen to the server and to Windows, and the answers back.
class AccountFlow
{
public:
  /// Call once per frame, after the session. Opens the screen when the server wants an account first. The screen may be closed while Windows still asks.
  void Step(Game::AccountView& _view, Session& _session, HWND _window, float _frameSeconds);
  /// What was chosen on the screen in this frame.
  void Start(const Game::AccountWish& _wish, Game::AccountView& _view, Session& _session);

private:
  void Hear(const Game::AccountReply& _reply, Game::AccountView& _view, Session& _session, HWND _window);
  void AskWindows(const Game::AccountReply& _challenge, Game::AccountView& _view, const Session& _session, HWND _window);
  void AnswerServer(const Neuron::PasskeyPrompt::Result& _result, Game::AccountView& _view, Session& _session);
  void Ask(const Game::AccountRequest& _request, Game::AccountView& _view, Session& _session);

  Neuron::PasskeyPrompt m_prompt;
  Neuron::PasskeyUse m_use = Neuron::PasskeyUse::SignIn;
  std::string m_name; // For the new passkey.
  bool m_wasAtGate = false;
  float m_silentSeconds = 0.0F; // Since the server was asked.
};
