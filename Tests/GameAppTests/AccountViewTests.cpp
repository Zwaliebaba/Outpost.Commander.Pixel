#include "pch.h"

#include "AccountView.h"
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
    void IsOnTheScreen(AccountView& _view)
    {
      for (const Sprite& sprite : _view.Build({320, 180}))
      {
        Assert::IsTrue(sprite.x >= 0 && sprite.y >= 0 && sprite.x + sprite.width <= SCREEN_WIDTH + 1 &&
                       sprite.y + sprite.height <= SCREEN_HEIGHT + 1);
      }
    }

  } // namespace

  TEST_CLASS(AccountViewTests)
  {
  public:
    TEST_METHOD(AFirstPasskeyNeedsANameAndASecondOneDoesNot)
    {
      AccountView view(LoadTextures());
      Assert::IsTrue(view.Step({.typed = "1"}).kind == Kind::None && !view.IsOpen());
      Assert::IsTrue(view.Step({.toggles = true}).kind == Kind::Look && view.IsOpen());
      view.Hear({.news = AccountNews::Status});
      Assert::IsTrue(Click(view, Kind::Create).kind == Kind::None);
      Assert::IsTrue(Press(view, "").kind == Kind::None); // Not without a name.
      static_cast<void>(view.Step({.typed = "X"}));
      static_cast<void>(view.Step({.erases = true}));
      const AccountWish wish = Press(view, "  STEFAN  2 ");
      Assert::IsTrue(wish.kind == Kind::Create && wish.text == "Stefan 2" && IsAccountName(wish.text));
      Assert::IsTrue(view.IsWaiting());
      Assert::IsTrue(Click(view, Kind::MakeCode).kind == Kind::None); // One thing at a time.

      view.Hear({.news = AccountNews::Created, .name = "Stefan 2", .passkeyCount = 1, .computerCount = 1});
      Assert::IsFalse(view.IsWaiting() || view.AreaOf(Kind::SignOutOthers).has_value());
      Assert::IsTrue(Click(view, Kind::Create).text == "Stefan 2");
      view.Say(TextId::AccountCanceled);
      Assert::IsFalse(view.IsWaiting());
      Assert::IsTrue(view.Step({.leaves = true}).kind == Kind::None && !view.IsOpen());
    }

    TEST_METHOD(WhoWouldLeaveACommanderBehindChoosesTwice)
    {
      AccountView view(LoadTextures());
      static_cast<void>(view.Step({.toggles = true}));
      view.Hear({.news = AccountNews::Status});
      Assert::IsTrue(Click(view, Kind::SignIn).kind == Kind::None);
      Assert::IsTrue(Click(view, Kind::UseCode).kind == Kind::None); // Another one begins the doubt again.
      Assert::IsTrue(Click(view, Kind::SignIn).kind == Kind::None);
      Assert::IsTrue(view.Step({.typed = "2"}).kind == Kind::SignIn);
      view.Hear({.news = AccountNews::SignedIn, .name = "Stefan", .passkeyCount = 1, .computerCount = 2});
      Assert::IsTrue(Click(view, Kind::SignIn).kind == Kind::SignIn); // Nobody is left behind now.
      view.Say(TextId::AccountCanceled);
      Assert::IsTrue(Click(view, Kind::SignOutOthers).kind == Kind::SignOutOthers);
    }

    TEST_METHOD(ACodeIsTypedAsItIsWrittenAndShownOnlyOnce)
    {
      AccountView view(LoadTextures());
      static_cast<void>(view.Step({.toggles = true}));
      view.Hear({.news = AccountNews::Status, .name = "Stefan", .passkeyCount = 1, .computerCount = 1});
      Assert::IsTrue(Click(view, Kind::UseCode).kind == Kind::None);
      const AccountWish wish = Press(view, "ABCDEFGHJKMNPQRSTVWX999");
      Assert::IsTrue(wish.kind == Kind::UseCode && wish.text == "ABCD-EFGH-JKMN-PQRS-TVWX");
      view.Hear({.news = AccountNews::UnknownHere});

      Assert::IsTrue(Click(view, Kind::MakeCode).kind == Kind::MakeCode);
      static_cast<void>(view.Step({.toggles = true})); // Closed too early.
      const std::string code = "ABCD-EFGH-JKMN-PQRS-TVWX";
      view.Hear({.news = AccountNews::CodeMade, .name = "Stefan", .passkeyCount = 1, .computerCount = 1, .hasCode = true, .code = code});
      Assert::IsTrue(view.IsOpen());
      const std::size_t letters = view.Build({0, 0}).size();
      static_cast<void>(view.Step({.confirms = true, .typed = "1", .clickPixel = DirectX::XMINT2{320, 100}})); // Only Esc ends it.
      Assert::AreEqual(letters, view.Build({0, 0}).size());
      static_cast<void>(view.Step({.leaves = true}));
      Assert::IsTrue(view.IsOpen() && view.AreaOf(Kind::MakeCode).has_value());
    }

    TEST_METHOD(EveryTextFitsOnTheScreen)
    {
      InEveryLanguage(
        []
        {
          const std::string code = "WWWW-WWWW-WWWW-WWWW-WWWW";
          for (const AccountReply& status :
               {AccountReply{.news = AccountNews::Status},
                AccountReply{
                  .news = AccountNews::Status, .name = "WWWWWWWWWWWWWWWW", .passkeyCount = 8, .computerCount = 8, .hasCode = true}})
          {
            AccountView view(LoadTextures());
            static_cast<void>(view.Step({.toggles = true}));
            view.Hear(status);
            for (auto text = static_cast<std::size_t>(TextId::AccountWaiting); text <= static_cast<std::size_t>(TextId::AccountNoAnswer);
                 ++text)
            {
              view.Say(static_cast<TextId>(text));
              IsOnTheScreen(view);
            }
            view.Hear({.news = AccountNews::CodeMade, .code = code});
            IsOnTheScreen(view);
          }
        });
    }
  };

} // namespace GameAppTests
