#include "pch.h"

#include "AccountView.h"
#include "ConnectionView.h"
#include "TestTexts.h"
#include "TestTextures.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;
using namespace Neuron;

namespace GameAppTests
{

  namespace
  {

    using Kind = AccountWish::Kind;

    AccountWish Click(AccountView& _view, Kind _kind)
    {
      const std::optional<ScreenArea> area = _view.AreaOf(_kind);
      Assert::IsTrue(area.has_value());
      return _view.Step({.clickPixel = area.value_or(ScreenArea{}).topLeft});
    }

    AccountWish Press(AccountView& _view, std::string_view _letters)
    {
      for (const char letter : _letters)
      {
        static_cast<void>(_view.Step({.typed = std::string(1, letter)}));
      }
      return _view.Step({.confirms = true});
    }

    /// Everything that is drawn has to be on the screen.
    void IsOnTheScreen(std::span<const Sprite> _sprites)
    {
      for (const Sprite& sprite : _sprites)
      {
        Assert::IsTrue(sprite.x >= 0 && sprite.y >= 0 && sprite.x + sprite.width <= SCREEN_WIDTH + 1 &&
                       sprite.y + sprite.height <= SCREEN_HEIGHT + 1);
      }
    }

  } // namespace

  TEST_CLASS(AccountViewTests)
  {
  public:
    TEST_METHOD(ANewPlayerMakesAnAccountAtTheGate)
    {
      AccountView view(LoadTextures());
      Assert::IsTrue(view.Step({.typed = "1"}).kind == Kind::None && !view.IsOpen());
      view.SetGate(true, false);
      view.Hear({.news = AccountNews::Status});
      Assert::IsTrue(view.IsOpen() && !view.AreaOf(Kind::MakeCode).has_value() && !view.AreaOf(Kind::Play).has_value());
      Assert::IsTrue(Click(view, Kind::Create).kind == Kind::None);
      Assert::IsTrue(Press(view, "").kind == Kind::None); // Not without a name.
      static_cast<void>(view.Step({.typed = "X"}));
      static_cast<void>(view.Step({.erases = true}));
      const AccountWish wish = Press(view, "  STEFAN  2 ");
      Assert::IsTrue(wish.kind == Kind::Create && wish.text == "Stefan 2" && IsAccountName(wish.text) && wish.invitation.empty());
      Assert::IsTrue(view.IsWaiting());
      Assert::IsTrue(Click(view, Kind::SignIn).kind == Kind::None); // One thing at a time.

      view.Hear({.news = AccountNews::Created, .name = "Stefan 2", .passkeyCount = 1, .computerCount = 1});
      Assert::IsTrue(view.IsWaiting()); // For the recovery code.
      view.Hear(
        {.news = AccountNews::CodeMade, .name = "Stefan 2", .passkeyCount = 1, .computerCount = 1, .hasCode = true, .code = "ABCD"});
      const std::size_t letters = view.Build({0, 0}).size();
      static_cast<void>(view.Step({.typed = "1", .clickPixel = DirectX::XMINT2{320, 100}}));
      view.SetGate(false, false); // The connection is gone. The code is still to be written down.
      Assert::AreEqual(letters, view.Build({0, 0}).size());
      Assert::IsTrue(view.Step({.confirms = true}).kind == Kind::Play);
      view.SetGate(false, false);
      Assert::IsFalse(view.IsOpen());
    }

    TEST_METHOD(AnInvitationComesBeforeTheName)
    {
      AccountView view(LoadTextures());
      view.SetGate(true, false);
      view.Hear({.news = AccountNews::Status, .needsInvitation = true});
      Assert::IsTrue(Click(view, Kind::Create).kind == Kind::None);
      Assert::IsTrue(Press(view, "ABCDEFGHJKMN").kind == Kind::None);
      const AccountWish wish = Press(view, "ANNA");
      Assert::IsTrue(wish.kind == Kind::Create && wish.text == "Anna" && wish.invitation == "ABCD-EFGH-JKMN");
      view.Hear({.news = AccountNews::NoInvitation, .needsInvitation = true});
      Assert::IsTrue(!view.IsWaiting() && view.AreaOf(Kind::Create).has_value());
      Assert::IsTrue(view.Step({.leaves = true}).kind == Kind::Quit); // There is no game behind it.
    }

    TEST_METHOD(WhoWouldLeaveACommanderBehindChoosesTwice)
    {
      AccountView view(LoadTextures());
      view.SetGate(true, true);
      view.Hear({.news = AccountNews::Status});
      Assert::IsTrue(Click(view, Kind::SignIn).kind == Kind::None);
      Assert::IsTrue(view.Step({.typed = "2"}).kind == Kind::SignIn);
      view.Say(TextId::AccountCanceled);
      Assert::IsTrue(Click(view, Kind::UseCode).kind == Kind::None); // The doubt begins again.
      Assert::IsTrue(Press(view, "ABC").kind == Kind::None);
      view.SetGate(false, true);

      view.SetGate(true, false); // Nobody is here to be left behind.
      view.Hear({.news = AccountNews::Status});
      Assert::IsTrue(Click(view, Kind::SignIn).kind == Kind::SignIn);
      view.Hear({.news = AccountNews::SignedIn});
      Assert::IsTrue(Click(view, Kind::UseCode).kind == Kind::None);
      const AccountWish wish = Press(view, "ABCDEFGHJKMNPQRSTVWX999");
      Assert::IsTrue(wish.kind == Kind::UseCode && wish.text == "ABCD-EFGH-JKMN-PQRS-TVWX");
    }

    TEST_METHOD(InTheGameTheOwnerInvites)
    {
      AccountView view(LoadTextures());
      Assert::IsTrue(view.Step({.toggles = true}).kind == Kind::Look && view.IsOpen());
      view.Hear({.news = AccountNews::Status, .name = "Stefan", .passkeyCount = 1, .computerCount = 1});
      Assert::IsFalse(view.AreaOf(Kind::Invite).has_value() || view.AreaOf(Kind::SignOutOthers).has_value());
      Assert::IsTrue(Click(view, Kind::Create).text == "Stefan"); // A second passkey has the same name.
      view.Hear({.news = AccountNews::Created, .name = "Stefan", .passkeyCount = 2, .computerCount = 2, .isOwner = true});
      Assert::IsTrue(!view.IsWaiting() && view.AreaOf(Kind::SignOutOthers).has_value());
      Assert::IsTrue(Click(view, Kind::Invite).kind == Kind::Invite);
      view.Hear({.news = AccountNews::InvitationMade, .name = "Stefan", .passkeyCount = 2, .isOwner = true, .code = "ABCD-EFGH-JKMN"});
      Assert::IsTrue(view.Step({.confirms = true}).kind == Kind::None && view.AreaOf(Kind::Invite).has_value());
      Assert::IsTrue(view.Step({.leaves = true}).kind == Kind::None && !view.IsOpen());
    }

    TEST_METHOD(EveryTextFitsOnTheScreen)
    {
      InEveryLanguage(
        []
        {
          const std::string code = "WWWW-WWWW-WWWW-WWWW-WWWW";
          for (const AccountReply& status :
               {AccountReply{.news = AccountNews::Status, .needsInvitation = true}, AccountReply{.news = AccountNews::Status,
                                                                                                 .name = "WWWWWWWWWWWWWWWW",
                                                                                                 .passkeyCount = 8,
                                                                                                 .computerCount = 8,
                                                                                                 .hasCode = true,
                                                                                                 .isOwner = true,
                                                                                                 .invitationCount = 20}})
          {
            AccountView view(LoadTextures());
            view.SetGate(true, true);
            view.Hear(status);
            for (auto text = static_cast<std::size_t>(TextId::AccountWaiting); text <= static_cast<std::size_t>(TextId::AccountNoAnswer);
                 ++text)
            {
              view.Say(static_cast<TextId>(text));
              IsOnTheScreen(view.Build({320, 180}));
            }
            for (const AccountNews news : {AccountNews::CodeMade, AccountNews::InvitationMade})
            {
              view.Hear({.news = news, .code = code});
              IsOnTheScreen(view.Build({320, 180}));
            }
          }
          ConnectionView connection(LoadTextures());
          for (auto text = static_cast<std::size_t>(TextId::LinkConnecting); text < static_cast<std::size_t>(TextId::LinkHelp); ++text)
          {
            IsOnTheScreen(
              connection.Build(static_cast<TextId>(text), "255.255.255.255", "192.168.100.100, 172.16.100.100, 169.254.100.100"));
          }
        });
    }
  };

} // namespace GameAppTests
