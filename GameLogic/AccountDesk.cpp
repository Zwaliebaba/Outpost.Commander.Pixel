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

    std::string NewCode()
    {
      const Digest random = RandomSecret();
      std::string code;
      for (std::size_t i = 0; i < CODE_LENGTH; ++i)
      {
        code += i > 0 && i % CODE_GROUP == 0 ? "-" : "";
        code += CODE_LETTERS[std::to_integer<std::size_t>(random[i]) % CODE_LETTERS.size()];
      }
      return code;
    }

    /// However somebody writes it: small letters, without the lines, and O for 0. Nothing when it can be no code.
    std::optional<Digest> HashOfCode(std::string_view _text)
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
      return letters.size() == CODE_LENGTH ? std::optional(HashOf(std::as_bytes(std::span(letters)))) : std::nullopt;
    }

  } // namespace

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
    account.name = account.name.empty() ? _request.text : account.name;
    account.passkeys.push_back(*passkey);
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
    const std::optional<Digest> hash = HashOfCode(_code);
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
    const std::string code = NewCode();
    Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    account.codeHash = HashOfCode(code);
    m_archive->KeepAccount(_commander, account);
    m_archive->SignIn(_commander, _visit.computer);
    return code;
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
    AccountReply reply;
    switch (_request.action)
    {
    case AccountAction::AskToCreate:
      reply = Ask(m_archive->Find(_commander).value_or(StoredCommander{}).account, _visit, PasskeyUse::Create, _tick);
      break;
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
      reply.news = AccountNews::CodeMade;
      reply.code = MakeCode(_commander, _visit);
      break;
    case AccountAction::SignOutOthers:
      SignOutOthers(_commander, _visit);
      reply.news = AccountNews::OthersSignedOut;
      break;
    default:
      reply.news = AccountNews::Status;
      break;
    }
    const Account account = m_archive->Find(_commander).value_or(StoredCommander{}).account;
    reply.name = account.name;
    reply.passkeyCount = static_cast<std::uint8_t>(account.passkeys.size());
    reply.computerCount = static_cast<std::uint8_t>(account.computers.size());
    reply.hasCode = account.codeHash.has_value();
    return reply;
  }

} // namespace Game
