#include "pch.h"

#include "AccountDesk.h"

#include "CombatShip.h"

#include <string>
#include <string_view>

using namespace Neuron;

namespace Game
{

  namespace
  {

    // 20 of 32 letters are 100 bits, so nobody finds a code by trying. The letters that look like a digit are left out.
    constexpr std::string_view CODE_LETTERS = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    constexpr std::size_t CODE_LENGTH = 20;
    constexpr std::size_t CODE_GROUP = 4;
    // An invitation is good for one player and not for ever, and somebody has to type it from a message. 60 bits are plenty for that.
    constexpr std::size_t INVITATION_LENGTH = 12;

    std::string NewCode(std::size_t _length)
    {
      const Digest random = RandomSecret();
      std::string code;
      for (std::size_t i = 0; i < _length; ++i)
      {
        code += i > 0 && i % CODE_GROUP == 0 ? "-" : "";
        code += CODE_LETTERS[std::to_integer<std::size_t>(random[i]) % CODE_LETTERS.size()];
      }
      return code;
    }

    /// However somebody writes it: small letters, without the lines, and O for 0. Nothing when it can be no code.
    std::optional<Digest> HashOfCode(std::string_view _text, std::size_t _length)
    {
      std::string letters;
      for (char letter : _text)
      {
        letter = letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
        letter = letter == 'O' ? '0' : letter;
        letter = letter == 'I' || letter == 'L' ? '1' : letter;
        if (CODE_LETTERS.contains(letter))
        {
          letters += letter;
        }
        else if (letter != '-' && letter != ' ')
        {
          return std::nullopt;
        }
      }
      return letters.size() == _length ? std::optional(HashOf(std::as_bytes(std::span(letters)))) : std::nullopt;
    }

  } // namespace

  bool AccountDesk::IsSignedIn(const Digest& _commander, const Digest& _computer) const
  {
    if (m_archive == nullptr)
    {
      return true;
    }
    const Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    return !account.passkeys.empty() && std::ranges::contains(account.computers, _computer);
  }

  AccountReply AccountDesk::Ask(const Account& _account, AccountVisit& _visit, PasskeyUse _use, std::uint32_t _tick) const
  {
    if (_use == PasskeyUse::Create && _account.passkeys.size() >= MAX_PASSKEYS)
    {
      return {.news = AccountNews::TooMany};
    }
    _visit.random = RandomSecret();
    _visit.use = _use;
    _visit.askedTick = _tick;
    AccountReply reply{.news = AccountNews::Challenge, .random = *_visit.random};
    if (_use == PasskeyUse::Create)
    {
      std::ranges::transform(_account.passkeys, std::back_inserter(reply.knownIds), &Passkey::id);
    }
    return reply;
  }

  AccountNews AccountDesk::Create(const Digest& _commander, const AccountVisit& _visit, const AccountRequest& _request) const
  {
    // There is no signature to check: whoever asks is this commander already, and adds a key to what is theirs.
    const std::optional<Passkey> passkey = ReadNewPasskey(_request.signature.authenticatorData, PASSKEY_DOMAIN);
    Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    if (!passkey.has_value() || m_archive->FindByPasskey(passkey->id).has_value() || account.passkeys.size() >= MAX_PASSKEYS ||
        (account.name.empty() && !IsAccountName(_request.text)))
    {
      return AccountNews::NotAccepted;
    }
    const bool isFirst = !m_archive->HasAccounts();
    if (NeedsInvitation(account) && (!_visit.invitation.has_value() || !m_archive->TakeInvitation(*_visit.invitation)))
    {
      return AccountNews::NoInvitation; // Somebody else was faster with the same one.
    }
    account.isOwner = account.isOwner || isFirst;
    account.name = account.name.empty() ? _request.text : account.name;
    account.passkeys.push_back(*passkey);
    if (!m_archive->Find(_commander).has_value())
    {
      m_archive->Keep(_commander, _visit.brought);
    }
    m_archive->KeepAccount(_commander, account);
    m_archive->SignIn(_commander, _visit.computer);
    return AccountNews::Created;
  }

  AccountNews AccountDesk::SignIn(const AccountVisit& _visit, const PasskeySignature& _signature, const Digest& _random) const
  {
    const std::optional<Digest> commander = m_archive->FindByPasskey(_signature.id);
    if (!commander.has_value())
    {
      return AccountNews::UnknownHere;
    }
    const Account account = m_archive->Find(*commander).value_or(StoredCommander{}).account;
    const std::string asked = PasskeyClientData(PasskeyUse::SignIn, PasskeyChallenge(_random, m_mark), PASSKEY_DOMAIN);
    if (std::ranges::none_of(account.passkeys,
                             [&](const Passkey& _passkey) { return Neuron::IsSignIn(_passkey, _signature, asked, PASSKEY_DOMAIN); }))
    {
      return AccountNews::NotAccepted;
    }
    m_archive->SignIn(*commander, _visit.computer);
    return AccountNews::SignedIn;
  }

  AccountNews AccountDesk::UseCode(const AccountVisit& _visit, std::string_view _code) const
  {
    const std::optional<Digest> hash = HashOfCode(_code, CODE_LENGTH);
    const std::optional<Digest> commander = hash.has_value() ? m_archive->FindByCode(*hash) : std::nullopt;
    if (!commander.has_value())
    {
      return AccountNews::UnknownHere;
    }
    m_archive->SignIn(*commander, _visit.computer);
    return AccountNews::SignedIn;
  }

  std::string AccountDesk::MakeCode(const Digest& _commander, const AccountVisit& _visit) const
  {
    const std::string code = NewCode(CODE_LENGTH);
    Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    account.codeHash = HashOfCode(code, CODE_LENGTH);
    m_archive->KeepAccount(_commander, account);
    m_archive->SignIn(_commander, _visit.computer);
    return code;
  }

  bool AccountDesk::NeedsInvitation(const Account& _account) const
  {
    return !_account.Exists() && m_archive->HasAccounts();
  }

  std::string AccountDesk::Invite(const Digest& _commander) const
  {
    constexpr std::size_t MAX_INVITATIONS = 20;
    const std::string code = NewCode(INVITATION_LENGTH);
    Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    account.invitations.push_back(HashOfCode(code, INVITATION_LENGTH).value_or(Digest{}));
    if (account.invitations.size() > MAX_INVITATIONS)
    {
      account.invitations.erase(account.invitations.begin());
    }
    m_archive->KeepAccount(_commander, account);
    return code;
  }

  void AccountDesk::NoteArrival(const Digest& _commander) const
  {
    if (m_archive != nullptr && !m_archive->HasOwner())
    {
      Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
      account.isOwner = true;
      m_archive->KeepAccount(_commander, account);
    }
  }

  void AccountDesk::SignOutOthers(const Digest& _commander, const AccountVisit& _visit) const
  {
    Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    if (account.Exists())
    {
      account.computers = {_visit.computer};
      m_archive->KeepAccount(_commander, account);
    }
  }

  AccountReply AccountDesk::Answer(const Digest& _commander, AccountVisit& _visit, const AccountRequest& _request,
                                   std::uint32_t _tick) const
  {
    constexpr std::uint32_t LONGEST_TICKS = 300 * TICKS_PER_SECOND; // To find the phone, and the finger.
    if (m_archive == nullptr)
    {
      return {.news = AccountNews::NotKept};
    }
    // One question, one answer. Otherwise a signature that somebody overheard could be used again.
    const std::optional<Digest> random = std::exchange(_visit.random, std::nullopt);
    const bool isInTime = random.has_value() && _tick - _visit.askedTick <= LONGEST_TICKS;
    const bool isSignedIn = IsSignedIn(_commander, _visit.computer);
    AccountReply reply;
    switch (_request.action)
    {
    case AccountAction::AskToCreate:
    {
      const Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
      _visit.invitation = HashOfCode(_request.text, INVITATION_LENGTH);
      const bool isInvited = _visit.invitation.has_value() && m_archive->HasInvitation(*_visit.invitation);
      // Before Windows makes a passkey that nobody could use.
      reply = NeedsInvitation(account) && !isInvited ? AccountReply{.news = AccountNews::NoInvitation}
                                                     : Ask(account, _visit, PasskeyUse::Create, _tick);
      break;
    }
    case AccountAction::AskToSignIn:
      reply = Ask({}, _visit, PasskeyUse::SignIn, _tick);
      break;
    case AccountAction::Create:
      reply.news = isInTime && _visit.use == PasskeyUse::Create ? Create(_commander, _visit, _request) : AccountNews::NotAccepted;
      break;
    case AccountAction::SignIn:
      reply.news = isInTime && _visit.use == PasskeyUse::SignIn ? SignIn(_visit, _request.signature, *random) : AccountNews::NotAccepted;
      break;
    case AccountAction::UseCode:
      reply.news = UseCode(_visit, _request.text);
      break;
    case AccountAction::MakeCode:
      reply.news = isSignedIn ? AccountNews::CodeMade : AccountNews::NotAccepted; // An account begins with a passkey.
      reply.code = isSignedIn ? MakeCode(_commander, _visit) : std::string{};
      break;
    case AccountAction::SignOutOthers:
      reply.news = isSignedIn ? AccountNews::OthersSignedOut : AccountNews::NotAccepted;
      if (isSignedIn)
      {
        SignOutOthers(_commander, _visit);
      }
      break;
    case AccountAction::Invite:
    {
      const bool isAllowed = isSignedIn && m_archive->Find(_commander).value_or(StoredCommander{}).account.isOwner;
      reply.news = isAllowed ? AccountNews::InvitationMade : AccountNews::NotAccepted;
      reply.code = isAllowed ? Invite(_commander) : std::string{};
      break;
    }
    default:
      reply.news = AccountNews::Status;
      break;
    }
    const Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    reply.name = account.name;
    reply.passkeyCount = static_cast<std::uint8_t>(account.passkeys.size());
    reply.computerCount = static_cast<std::uint8_t>(account.computers.size());
    reply.hasCode = account.codeHash.has_value();
    reply.isOwner = account.isOwner;
    reply.needsInvitation = NeedsInvitation(account);
    reply.invitationCount = static_cast<std::uint8_t>(account.invitations.size());
    return reply;
  }

} // namespace Game
