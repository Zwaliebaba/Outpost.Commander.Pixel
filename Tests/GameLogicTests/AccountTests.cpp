#include "pch.h"

#include "AccountMessages.h"
#include "BattleServer.h"
#include "BattleWire.h"
#include "LocalLink.h"
#include "TestAuthenticator.h"
#include "TestFolder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    using NeuronCoreTests::TestAuthenticator;

    Progress AtLevel(int _level)
    {
      Progress progress;
      progress.level = static_cast<std::uint8_t>(_level);
      return progress;
    }

    /// A computer with the game on it. Its secret stays the same, however often it connects.
    class Computer
    {
    public:
      Computer(BattleServer& _server, const Digest& _mark)
        : m_server(&_server),
          m_mark(_mark)
      {
      }

      /// What is brought counts only for a server that does not know this computer.
      void Connect(int _level, bool _startsOver = false)
      {
        auto [here, there] = LocalLink::CreatePair();
        m_link = std::move(here);
        m_answer = Answer::None;
        m_link->SendSurely(WriteHello(
          {.isSameVersion = true, .key = m_key, .startsOver = _startsOver, .progress = AtLevel(_level), .belongings = {}, .story = {}}));
        m_server->Add(std::move(there));
        Wait();
      }
      void Wait(std::uint32_t _ticks = TICKS_PER_SECOND)
      {
        std::vector<std::byte> message;
        for (std::uint32_t i = 0; i < _ticks; ++i)
        {
          m_server->Step();
          while (m_link->Receive(message))
          {
          }
          while (m_link->ReceiveSure(message))
          {
            AnswerPacket answer;
            RecordPacket record;
            if (ReadAnswer(message, answer))
            {
              m_answer = answer.answer;
            }
            else if (ReadRecord(message, record))
            {
              m_level = record.progress.level;
            }
            else
            {
              Assert::IsTrue(ReadAccountReply(message, m_reply));
            }
          }
        }
      }
      AccountReply Ask(const AccountRequest& _request)
      {
        m_reply = {};
        m_link->SendSurely(WriteAccountRequest(_request));
        Wait();
        return m_reply;
      }
      AccountReply Ask(AccountAction _action)
      {
        return Ask({.action = _action});
      }
      AccountReply Create(const TestAuthenticator& _device, std::string_view _name)
      {
        Assert::IsTrue(Ask(AccountAction::AskToCreate).news == AccountNews::Challenge);
        return Ask({.action = AccountAction::Create,
                    .text = std::string(_name),
                    .signature = {.id = {}, .authenticatorData = _device.Create(), .signature = {}}});
      }
      AccountReply SignIn(const TestAuthenticator& _device)
      {
        const AccountReply asked = Ask(AccountAction::AskToSignIn);
        Assert::IsTrue(asked.news == AccountNews::Challenge);
        return Ask(Signed(_device, asked.random));
      }
      [[nodiscard]] AccountRequest Signed(const TestAuthenticator& _device, const Digest& _random) const
      {
        return {.action = AccountAction::SignIn,
                .text = {},
                .signature = _device.Sign(PasskeyClientData(PasskeyUse::SignIn, PasskeyChallenge(_random, m_mark), PASSKEY_DOMAIN))};
      }

      [[nodiscard]] int Level() const noexcept
      {
        return m_level;
      }
      [[nodiscard]] Answer ServerAnswer() const noexcept
      {
        return m_answer;
      }
      [[nodiscard]] bool IsOpen() const
      {
        return m_link->IsOpen();
      }

    private:
      BattleServer* m_server;
      Digest m_mark;
      Digest m_key = RandomSecret();
      std::unique_ptr<LocalLink> m_link;
      AccountReply m_reply;
      Answer m_answer = Answer::None;
      int m_level = 0;
    };

  } // namespace

  TEST_CLASS(AccountTests)
  {
  public:
    TEST_METHOD(ACommanderComesAlongToAnotherComputer)
    {
      const TestFolder folder("AccountComesAlong");
      const Digest mark = RandomSecret();
      const TestAuthenticator phone(PASSKEY_DOMAIN);
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::Salvage, {}, &archive, mark);
      Computer old(server, mark);
      old.Connect(4);
      Assert::AreEqual(4, old.Level());
      Assert::IsTrue(old.Ask(AccountAction::Look).passkeyCount == 0);
      const AccountReply made = old.Create(phone, "Stefan");
      Assert::IsTrue(made.news == AccountNews::Created && made.name == "Stefan" && made.passkeyCount == 1 && made.computerCount == 1);

      Computer laptop(server, mark);
      laptop.Connect(2);
      Assert::AreEqual(2, laptop.Level());
      Assert::IsTrue(laptop.SignIn(phone).news == AccountNews::SignedIn);
      laptop.Connect(1); // The game does this by itself, and what it brings no longer counts.
      Assert::AreEqual(4, laptop.Level());
      Assert::IsTrue(laptop.Ask(AccountAction::Look).computerCount == 2);

      // The old one hears why it is out, and is let go after that.
      old.Wait();
      Assert::IsTrue(old.ServerAnswer() == Answer::Elsewhere && old.IsOpen());
      old.Wait(4 * TICKS_PER_SECOND);
      Assert::IsFalse(old.IsOpen());
      Assert::AreEqual(std::size_t{1}, server.CommanderCount());
      old.Connect(1);
      Assert::AreEqual(4, old.Level());
      laptop.Wait();
      Assert::IsTrue(laptop.ServerAnswer() == Answer::Elsewhere);
    }

    TEST_METHOD(AnAccountSurvivesTheEndOfTheServerAndANewBeginning)
    {
      const TestFolder folder("AccountSurvives");
      const Digest mark = RandomSecret();
      const TestAuthenticator phone(PASSKEY_DOMAIN);
      const TestAuthenticator hardwareKey(PASSKEY_DOMAIN, true);
      std::string code;
      {
        CommanderArchive archive(folder.Path());
        BattleServer server(Scenario::Salvage, {}, &archive, mark);
        Computer computer(server, mark);
        computer.Connect(4);
        Assert::IsTrue(computer.Create(phone, "Stefan").news == AccountNews::Created);
        Assert::IsTrue(computer.Create(hardwareKey, "ignored").passkeyCount == 2);
        const AccountReply made = computer.Ask(AccountAction::MakeCode);
        Assert::IsTrue(made.news == AccountNews::CodeMade && made.hasCode && made.name == "Stefan");
        code = made.code;
        computer.Connect(4, true); // Everything from the start, twice F4.
        Assert::AreEqual(1, computer.Level());
      }
      CommanderArchive archive(folder.Path());
      Assert::AreEqual(std::size_t{1}, archive.Count());
      BattleServer server(Scenario::Salvage, {}, &archive, mark);
      for (const TestAuthenticator* device : {&phone, &hardwareKey})
      {
        Computer other(server, mark);
        other.Connect(3);
        Assert::IsTrue(other.SignIn(*device).news == AccountNews::SignedIn);
        other.Connect(3);
        Assert::AreEqual(1, other.Level());
      }
      Computer other(server, mark);
      other.Connect(3);
      std::ranges::transform(code, code.begin(), [](char _letter) { return _letter >= 'A' ? static_cast<char>(_letter + 32) : _letter; });
      Assert::IsTrue(other.Ask({.action = AccountAction::UseCode, .text = code}).news == AccountNews::SignedIn);
      other.Connect(3);
      Assert::AreEqual(1, other.Level());
      Assert::IsTrue(other.Ask(AccountAction::MakeCode).code.size() == code.size());
      Assert::IsTrue(other.Ask({.action = AccountAction::UseCode, .text = code}).news == AccountNews::UnknownHere); // Only the new one.
    }

    TEST_METHOD(NobodyComesInWithoutThePasskey)
    {
      const TestFolder folder("AccountThief");
      const Digest mark = RandomSecret();
      const TestAuthenticator phone(PASSKEY_DOMAIN);
      const TestAuthenticator strange(PASSKEY_DOMAIN);
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::Salvage, {}, &archive, mark);
      Computer owner(server, mark);
      owner.Connect(4);
      Assert::IsTrue(owner.Create(phone, "Stefan").news == AccountNews::Created);
      Assert::IsTrue(owner.Create(phone, "Stefan").news == AccountNews::NotAccepted); // The same one again.

      Computer thief(server, mark);
      thief.Connect(1);
      Assert::IsTrue(thief.SignIn(strange).news == AccountNews::UnknownHere);
      // A signature without a question, and one that is used twice.
      Assert::IsTrue(thief.Ask(thief.Signed(phone, RandomSecret())).news == AccountNews::NotAccepted);
      const AccountRequest overheard = thief.Signed(phone, thief.Ask(AccountAction::AskToSignIn).random);
      Computer friendly(server, mark);
      friendly.Connect(1);
      Assert::IsTrue(friendly.Ask(AccountAction::AskToSignIn).news == AccountNews::Challenge);
      Assert::IsTrue(friendly.Ask(overheard).news == AccountNews::NotAccepted); // Another question was asked there.
      // The question for a new passkey is not one for signing in.
      const Digest random = thief.Ask(AccountAction::AskToCreate).random;
      Assert::IsTrue(thief.Ask(thief.Signed(phone, random)).news == AccountNews::NotAccepted);
      // A server in between, with another mark.
      Computer betrayed(server, RandomSecret());
      betrayed.Connect(1);
      Assert::IsTrue(betrayed.SignIn(phone).news == AccountNews::NotAccepted);
      for (const std::string_view guess : {"", "0000-0000-0000-0000-0000", "nonsense!", "00000000000000000000000000000000"})
      {
        Assert::IsTrue(thief.Ask({.action = AccountAction::UseCode, .text = std::string(guess)}).news == AccountNews::UnknownHere);
      }
      thief.Connect(1);
      Assert::AreEqual(1, thief.Level());
      Assert::IsTrue(thief.Ask(AccountAction::SignOutOthers).news == AccountNews::OthersSignedOut); // Of nothing.
      owner.Connect(1);
      Assert::AreEqual(4, owner.Level());
    }

    TEST_METHOD(WhoIsSignedOutBecomesSomebodyElseUntilTheyComeBack)
    {
      const TestFolder folder("AccountSignedOut");
      const Digest mark = RandomSecret();
      const TestAuthenticator phone(PASSKEY_DOMAIN);
      CommanderArchive archive(folder.Path());
      BattleServer server(Scenario::Salvage, {}, &archive, mark);
      Computer first(server, mark);
      first.Connect(4);
      Assert::IsTrue(first.Create(phone, "Stefan").news == AccountNews::Created);
      Computer second(server, mark);
      second.Connect(2);
      Assert::IsTrue(second.SignIn(phone).news == AccountNews::SignedIn);
      second.Connect(2);
      const AccountReply alone = second.Ask(AccountAction::SignOutOthers);
      Assert::IsTrue(alone.news == AccountNews::OthersSignedOut && alone.computerCount == 1);

      first.Connect(1, true); // Starting over must not reach the commander that it was signed out of.
      Assert::AreEqual(1, first.Level());
      second.Connect(1);
      Assert::AreEqual(4, second.Level());
      Assert::IsTrue(first.SignIn(phone).news == AccountNews::SignedIn);
      first.Connect(1);
      Assert::AreEqual(4, first.Level());
    }

    TEST_METHOD(ABrokenAccountStopsTheServer)
    {
      StoredCommander commander;
      commander.account = {.name = "Two Names 2",
                           .passkeys = {{.id = {std::byte{1}}, .publicKey = {std::byte{2}, std::byte{3}}},
                                        {.id = {std::byte{4}}, .publicKey = {std::byte{5}}}},
                           .computers = {RandomSecret(), RandomSecret()},
                           .codeHash = RandomSecret()};
      const std::string text = WriteStoredText(commander);
      Assert::IsTrue(ReadStoredText(text) == commander);
      for (const std::string_view damaged : {"\"id\"", "\"computers\"", "\"Two Names 2\"", "\"0203\""})
      {
        std::string other = text;
        other.replace(other.find(damaged), damaged.size(), "\"?\"");
        Assert::IsFalse(ReadStoredText(other).has_value());
      }
    }

    TEST_METHOD(AMessageAboutAnAccountSurvivesTheWayAndNonsenseDoesNot)
    {
      const TestAuthenticator device(PASSKEY_DOMAIN);
      const std::vector<std::byte> request =
        WriteAccountRequest({.action = AccountAction::SignIn, .text = "text", .signature = device.Sign("text")});
      const std::vector<std::byte> reply = WriteAccountReply({.news = AccountNews::Challenge,
                                                              .name = "Stefan",
                                                              .passkeyCount = 2,
                                                              .computerCount = 3,
                                                              .hasCode = true,
                                                              .code = "code",
                                                              .random = RandomSecret(),
                                                              .knownIds = {device.Id(), {std::byte{1}}}});
      AccountRequest readRequest;
      AccountReply readReply;
      Assert::IsTrue(ReadAccountRequest(request, readRequest) && WriteAccountRequest(readRequest) == request);
      Assert::IsTrue(ReadAccountReply(reply, readReply) && WriteAccountReply(readReply) == reply);
      for (std::size_t size = 0; size < request.size(); ++size)
      {
        Assert::IsFalse(ReadAccountRequest(std::span(request).first(size), readRequest));
      }
      for (std::size_t size = 0; size < reply.size(); ++size)
      {
        Assert::IsFalse(ReadAccountReply(std::span(reply).first(size), readReply));
      }
      // The largest answer there can be still goes through a stream.
      const std::vector<std::vector<std::byte>> longIds(MAX_PASSKEYS, std::vector<std::byte>(MAX_PASSKEY_ID_BYTES));
      const std::vector<std::byte> longest = WriteAccountReply({.news = AccountNews::Challenge, .knownIds = longIds});
      Assert::IsTrue(longest.size() <= Link::MAX_SURE_BYTES && ReadAccountReply(longest, readReply));
      for (const std::string_view name : {"", " a", "a ", "a  b", "12345678901234567", "a\"b", "caf\xC3\xA9"})
      {
        Assert::IsFalse(IsAccountName(name));
      }
      Assert::IsTrue(IsAccountName("Stefan 2"));
    }
  };

} // namespace GameLogicTests
