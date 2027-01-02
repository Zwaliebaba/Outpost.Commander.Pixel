#include "pch.h"

#include "AccountFlow.h"

#include <format>
#include <optional>
#include <utility>

using namespace Neuron;
using namespace Game;

void AccountFlow::Ask(const AccountRequest& _request, AccountView& _view, Session& _session)
{
  m_silentSeconds = 0.0F;
  if (!_session.Ask(_request))
  {
    _view.Say(TextId::AccountNoAnswer);
  }
}

void AccountFlow::Start(const AccountWish& _wish, AccountView& _view, Session& _session)
{
  switch (_wish.kind)
  {
  case AccountWish::Kind::Look:
    Ask({.action = AccountAction::Look}, _view, _session);
    break;
  case AccountWish::Kind::Create:
  case AccountWish::Kind::SignIn:
    if (m_prompt.IsOpen())
    {
      break; // The one from before, when somebody closed the screen. The player has to answer that one first.
    }
    m_use = _wish.kind == AccountWish::Kind::Create ? PasskeyUse::Create : PasskeyUse::SignIn;
    m_name = _wish.text;
    Ask({.action = m_use == PasskeyUse::Create ? AccountAction::AskToCreate : AccountAction::AskToSignIn, .text = _wish.invitation}, _view,
        _session);
    break;
  case AccountWish::Kind::MakeCode:
    Ask({.action = AccountAction::MakeCode}, _view, _session);
    break;
  case AccountWish::Kind::UseCode:
    Ask({.action = AccountAction::UseCode, .text = _wish.text}, _view, _session);
    break;
  case AccountWish::Kind::SignOutOthers:
    Ask({.action = AccountAction::SignOutOthers}, _view, _session);
    break;
  case AccountWish::Kind::Invite:
    Ask({.action = AccountAction::Invite}, _view, _session);
    break;
  case AccountWish::Kind::Play:
    _session.Connect();
    break;
  default:
    break;
  }
}

void AccountFlow::AskWindows(const AccountReply& _challenge, AccountView& _view, const Session& _session, HWND _window)
{
  const std::optional<Digest> mark = _session.ServerMark();
  if (!mark.has_value() || m_prompt.IsOpen())
  {
    _view.Say(TextId::AccountNoAnswer);
    return;
  }
  // The mark is the one of the server that really answers here. So what Windows signs is of no use to anybody else.
  const std::string domain(PASSKEY_DOMAIN);
  std::string clientData = PasskeyClientData(m_use, PasskeyChallenge(_challenge.random, *mark), domain);
  if (m_use == PasskeyUse::SignIn)
  {
    m_prompt.SignIn(_window, domain, std::move(clientData));
    return;
  }
  m_prompt.Create(_window, {.domain = domain,
                            .application = "Outpost:Commander",
                            .user = m_name,
                            .clientData = std::move(clientData),
                            .knownIds = _challenge.knownIds});
}

void AccountFlow::AnswerServer(const PasskeyPrompt::Result& _result, AccountView& _view, Session& _session)
{
  switch (_result.outcome)
  {
  case PasskeyPrompt::Outcome::Done:
    Ask({.action = _result.use == PasskeyUse::Create ? AccountAction::Create : AccountAction::SignIn,
         .text = _result.use == PasskeyUse::Create ? m_name : std::string{},
         .signature = _result.signature},
        _view, _session);
    break;
  case PasskeyPrompt::Outcome::Canceled:
    _view.Say(TextId::AccountCanceled);
    break;
  case PasskeyPrompt::Outcome::AlreadyThere:
    _view.Say(TextId::AccountAlreadyThere);
    break;
  default:
    _view.Say(TextId::AccountFailed);
    break;
  }
  if (_result.outcome != PasskeyPrompt::Outcome::Done)
  {
    _session.AddNews("Windows made no passkey or signature: " + _result.problem);
  }
}

void AccountFlow::Hear(const AccountReply& _reply, AccountView& _view, Session& _session, HWND _window)
{
  if (_reply.news == AccountNews::Challenge)
  {
    AskWindows(_reply, _view, _session, _window);
    return;
  }
  _view.Hear(_reply);
  if (_reply.news == AccountNews::SignedIn)
  {
    _session.AddNews("This computer is signed in, and the game connects again");
    _session.Connect();
  }
  else if (_reply.news == AccountNews::Created && _session.NeedsPasskey() && !_reply.hasCode)
  {
    // The moment to write down a second way in is now. Later nobody does it.
    Ask({.action = AccountAction::MakeCode}, _view, _session);
  }
}

void AccountFlow::Step(AccountView& _view, Session& _session, HWND _window, float _frameSeconds)
{
  constexpr float LONGEST_SILENCE_SECONDS = 10.0F;
  for (const AccountReply& reply : _session.TakeAccountReplies())
  {
    Hear(reply, _view, _session, _window);
  }
  if (const std::optional<PasskeyPrompt::Result> result = m_prompt.Take())
  {
    AnswerServer(*result, _view, _session);
  }
  const bool isAtGate = _session.NeedsPasskey();
  _view.SetGate(isAtGate, _session.HasCommander());
  if (isAtGate && !std::exchange(m_wasAtGate, isAtGate))
  {
    Ask({.action = AccountAction::Look}, _view, _session);
  }
  m_wasAtGate = isAtGate;
  m_silentSeconds = _view.IsWaiting() && !m_prompt.IsOpen() ? m_silentSeconds + _frameSeconds : 0.0F;
  if (m_silentSeconds > LONGEST_SILENCE_SECONDS)
  {
    _view.Say(TextId::AccountNoAnswer);
  }
}
