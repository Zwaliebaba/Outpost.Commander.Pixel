#include "pch.h"

#include "AccountView.h"

#include "Controls.h"
#include "GameTextures.h"

using namespace DirectX;
using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr std::int32_t HEAD_HEIGHT = 20;
    constexpr std::int32_t MARGIN = 12;
    constexpr std::int32_t TEXT_WIDTH = 440;
    constexpr std::int32_t TEXT_LEFT = CENTER_X - TEXT_WIDTH / 2;
    constexpr std::int32_t TEXT_LINE = 12;
    constexpr std::int32_t STATUS_TOP = 38;
    constexpr std::int32_t CHOICES_TOP = 84;
    constexpr std::int32_t CHOICE_HEIGHT = 34;
    constexpr std::int32_t CHOICE_STEP = 39;
    constexpr std::int32_t SAID_TOP = 290;
    constexpr std::int32_t GOES_ON_TOP = 338;
    constexpr std::int32_t TYPED_TOP = 130;
    constexpr std::size_t MAX_CODE_LETTERS = 24; // With the lines in between.

    constexpr Tint SPACE_COLOR{7, 7, 16, 255};
    constexpr RowStyle CHOICE_STYLE{.fill = {18, 22, 46, 255}, .litFill = {36, 46, 84, 255}};

    /// Nobody holds Shift for a name here, so it gets its capitals by itself.
    void AddToName(std::string& _name, char _letter)
    {
      const bool isFirst = _name.empty() || _name.back() == ' ';
      if (_name.size() >= MAX_ACCOUNT_NAME || (_letter == ' ' && isFirst))
      {
        return;
      }
      _name += !isFirst && _letter >= 'A' && _letter <= 'Z' ? static_cast<char>(_letter - 'A' + 'a') : _letter;
    }

    TextId TextFor(AccountNews _news) noexcept
    {
      switch (_news)
      {
      case AccountNews::Created:
        return TextId::AccountCreated;
      case AccountNews::SignedIn:
        return TextId::AccountSignedIn;
      case AccountNews::OthersSignedOut:
        return TextId::AccountOthersOut;
      case AccountNews::UnknownHere:
        return TextId::AccountUnknown;
      case AccountNews::TooMany:
        return TextId::AccountTooMany;
      case AccountNews::NoInvitation:
        return TextId::AccountNoInvitation;
      case AccountNews::NotKept:
        return TextId::AccountNotKept;
      default:
        return TextId::AccountNotAccepted;
      }
    }

  } // namespace

  AccountView::AccountView(const GameTextures& _textures)
    : GameCanvas(_textures)
  {
  }

  std::vector<AccountView::Choice> AccountView::Choices() const
  {
    if (!HasAccount())
    {
      return {{.kind = AccountWish::Kind::Create, .text = TextId::AccountRegister, .note = TextId::AccountRegisterNote},
              {.kind = AccountWish::Kind::SignIn, .text = TextId::AccountSignIn, .note = TextId::AccountSignInNote},
              {.kind = AccountWish::Kind::UseCode, .text = TextId::AccountUseCode, .note = TextId::AccountUseCodeNote}};
    }
    std::vector<Choice> choices;
    if (m_isGate)
    {
      choices.push_back({.kind = AccountWish::Kind::Play, .text = TextId::AccountPlay, .note = TextId::AccountPlayNote});
    }
    choices.push_back({.kind = AccountWish::Kind::Create, .text = TextId::AccountCreate, .note = TextId::AccountCreateNote});
    choices.push_back({.kind = AccountWish::Kind::MakeCode,
                       .text = TextId::AccountMakeCode,
                       .note = m_status.hasCode ? TextId::AccountMakeCodeAgain : TextId::AccountMakeCodeNote});
    if (m_status.isOwner)
    {
      choices.push_back({.kind = AccountWish::Kind::Invite, .text = TextId::AccountInvite, .note = TextId::AccountInviteNote});
    }
    if (m_status.computerCount > 1)
    {
      choices.push_back({.kind = AccountWish::Kind::SignOutOthers, .text = TextId::AccountSignOut, .note = TextId::AccountSignOutNote});
    }
    return choices;
  }

  std::optional<ScreenArea> AccountView::AreaOf(AccountWish::Kind _kind) const
  {
    const std::vector<Choice> choices = Choices();
    const auto choice = std::ranges::find(choices, _kind, &Choice::kind);
    if (m_page != Page::Choices || choice == choices.end())
    {
      return std::nullopt;
    }
    const auto index = static_cast<std::int32_t>(choice - choices.begin());
    return ScreenArea{{TEXT_LEFT, CHOICES_TOP + index * CHOICE_STEP}, {TEXT_WIDTH, CHOICE_HEIGHT}};
  }

  void AccountView::Open(Page _page)
  {
    m_page = _page;
    m_typed.clear();
    m_said.reset();
  }

  void AccountView::SetGate(bool _isGate, bool _hasCommander)
  {
    m_hasCommander = _hasCommander;
    if (_isGate == m_isGate || (m_isGate && m_page == Page::NewCode))
    {
      return; // Nobody takes the code away before it is written down.
    }
    m_isGate = _isGate;
    m_isWaiting = false;
    m_status = {};
    m_invitation.clear();
    Open(_isGate ? Page::Choices : Page::Closed);
  }

  AccountWish AccountView::Wait(AccountWish _wish)
  {
    m_isWaiting = true;
    m_said.reset();
    m_doubted = AccountWish::Kind::None;
    m_page = Page::Choices;
    return _wish;
  }

  AccountWish AccountView::Choose(const AccountInput& _input)
  {
    const std::vector<Choice> choices = Choices();
    for (std::size_t i = 0; i < choices.size(); ++i)
    {
      const AccountWish::Kind kind = choices[i].kind;
      const std::optional<ScreenArea> area = AreaOf(kind);
      const bool isClicked = _input.clickPixel.has_value() && area.has_value() && area->Contains(*_input.clickPixel);
      if (!isClicked && !_input.typed.contains(static_cast<char>('1' + i)))
      {
        continue;
      }
      const bool leavesSomebody = (kind == AccountWish::Kind::SignIn || kind == AccountWish::Kind::UseCode) && m_hasCommander;
      if (leavesSomebody && m_doubted != kind)
      {
        Say(TextId::AccountDoubt);
        m_doubted = kind;
        return {};
      }
      m_invitation.clear();
      if (kind == AccountWish::Kind::UseCode)
      {
        Open(Page::Code);
        return {};
      }
      if (kind == AccountWish::Kind::Create && m_status.name.empty())
      {
        Open(m_status.needsInvitation ? Page::Invitation : Page::Name);
        return {};
      }
      return Wait({.kind = kind, .text = kind == AccountWish::Kind::Create ? m_status.name : std::string{}});
    }
    return {};
  }

  AccountWish AccountView::Type(const AccountInput& _input)
  {
    if (_input.erases && !m_typed.empty())
    {
      m_typed.pop_back();
    }
    for (const char letter : _input.typed)
    {
      if (m_page == Page::Name)
      {
        AddToName(m_typed, letter);
      }
      else if (letter != ' ' && m_typed.size() < MAX_CODE_LETTERS)
      {
        constexpr std::size_t GROUP_AND_LINE = 5;
        m_typed += m_typed.size() % GROUP_AND_LINE == GROUP_AND_LINE - 1 ? "-" : ""; // As it is written on the paper.
        m_typed += letter;
      }
    }
    if (!_input.confirms)
    {
      return {};
    }
    if (m_page == Page::Invitation && !m_typed.empty())
    {
      m_invitation = m_typed;
      Open(Page::Name);
      return {};
    }
    const bool isName = m_page == Page::Name;
    while (isName && !m_typed.empty() && m_typed.back() == ' ')
    {
      m_typed.pop_back();
    }
    if (m_typed.empty())
    {
      return {};
    }
    return Wait({.kind = isName ? AccountWish::Kind::Create : AccountWish::Kind::UseCode,
                 .text = std::exchange(m_typed, {}),
                 .invitation = m_invitation});
  }

  AccountWish AccountView::Step(const AccountInput& _input)
  {
    if (!IsOpen())
    {
      if (!_input.toggles)
      {
        return {};
      }
      m_page = Page::Choices;
      m_said.reset();
      m_doubted = AccountWish::Kind::None;
      return {.kind = AccountWish::Kind::Look};
    }
    if (m_page == Page::NewCode)
    {
      if (!_input.leaves && !_input.confirms)
      {
        return {};
      }
      m_code.clear();
      m_page = Page::Choices;
      return {.kind = m_isGate ? AccountWish::Kind::Play : AccountWish::Kind::None};
    }
    if (_input.leaves && m_page == Page::Choices)
    {
      m_page = m_isGate ? m_page : Page::Closed;
      return {.kind = m_isGate ? AccountWish::Kind::Quit : AccountWish::Kind::None};
    }
    if (_input.leaves)
    {
      Open(Page::Choices);
      return {};
    }
    if (m_isWaiting)
    {
      return {};
    }
    switch (m_page)
    {
    case Page::Choices:
      return Choose(_input);
    case Page::Invitation:
    case Page::Name:
    case Page::Code:
      return Type(_input);
    default:
      return {};
    }
  }

  void AccountView::Hear(const AccountReply& _reply)
  {
    if (_reply.news != AccountNews::NotKept)
    {
      m_status = _reply;
      m_status.code.clear();
    }
    if (_reply.news == AccountNews::CodeMade || _reply.news == AccountNews::InvitationMade)
    {
      m_isInvitation = _reply.news == AccountNews::InvitationMade;
      m_isWaiting = false;
      m_code = _reply.code;
      m_page = Page::NewCode; // Also when somebody closed the screen: this is the only time that it can be seen.
      return;
    }
    if (_reply.news != AccountNews::Status)
    {
      Say(TextFor(_reply.news));
      m_isWaiting = m_isGate && _reply.news == AccountNews::Created && !_reply.hasCode; // The recovery code is on its way.
    }
  }

  void AccountView::Say(TextId _text) noexcept
  {
    m_said = _text;
    m_isWaiting = false;
  }

  void AccountView::DrawStatus()
  {
    const Paragraph place{.topLeft = {TEXT_LEFT, STATUS_TOP}, .widthPixels = TEXT_WIDTH, .lineHeightPixels = TEXT_LINE};
    if (!HasAccount())
    {
      Paragraph next = place;
      next.topLeft.y = AddWrappedText(*this, Small(), TextOf(TextId::AccountNone), place, TEXT_COLOR);
      if (m_hasCommander)
      {
        static_cast<void>(AddWrappedText(*this, Small(), TextOf(TextId::AccountComesAlong), next, QUEST_COLOR));
      }
      return;
    }
    if (!m_status.name.empty())
    {
      AddText(Large(), m_status.name, place.topLeft, FRIEND_COLOR);
    }
    const std::string counts = FillText(TextOf(TextId::AccountCounts), {{"passkeys", std::to_string(m_status.passkeyCount)},
                                                                        {"computers", std::to_string(m_status.computerCount)}});
    AddText(Small(), counts, {TEXT_LEFT, STATUS_TOP + 15}, TEXT_COLOR);
    const bool isSafe = m_status.hasCode || m_status.passkeyCount > 1;
    AddText(Small(), TextOf(isSafe ? TextId::AccountSafe : TextId::AccountNotSafe), {TEXT_LEFT, STATUS_TOP + 15 + TEXT_LINE},
            isSafe ? QUIET_TEXT_COLOR : WARM_COLOR);
    if (m_status.isOwner)
    {
      const std::string count = FillText(TextOf(TextId::AccountInvitations), {{"count", std::to_string(m_status.invitationCount)}});
      AddTextRight(Small(), count, {TEXT_LEFT + TEXT_WIDTH, STATUS_TOP}, QUIET_TEXT_COLOR);
    }
  }

  void AccountView::DrawChoices(const XMINT2& _mousePixel)
  {
    DrawStatus();
    std::size_t number = 0;
    for (const Choice& choice : Choices())
    {
      const ScreenArea area = AreaOf(choice.kind).value_or(ScreenArea{});
      const std::string text = std::format("{}: {}", ++number, TextOf(choice.text));
      AddButton(*this,
                {.area = area,
                 .text = text,
                 .tint = m_isWaiting ? QUIET_TEXT_COLOR : TEXT_COLOR,
                 .note = TextOf(choice.note),
                 .noteTint = QUIET_TEXT_COLOR,
                 .isBelowMouse = !m_isWaiting && area.Contains(_mousePixel)},
                CHOICE_STYLE);
    }
  }

  void AccountView::DrawTyping()
  {
    const TextId other = m_page == Page::Invitation ? TextId::AccountTypeInvitation : TextId::AccountTypeCode;
    AddTextCentered(Large(), TextOf(m_page == Page::Name ? TextId::AccountTypeName : other), TYPED_TOP - 30, TEXT_COLOR);
    AddTextCentered(Large(), m_typed + "_", TYPED_TOP, QUEST_COLOR);
    AddTextCentered(Small(), TextOf(TextId::AccountTypeHelp), TYPED_TOP + 30, QUIET_TEXT_COLOR);
  }

  void AccountView::DrawCode()
  {
    AddTextCentered(Large(), TextOf(m_isInvitation ? TextId::AccountInvitationTitle : TextId::AccountCodeTitle), TYPED_TOP - 30,
                    TEXT_COLOR);
    AddTextCentered(Large(), m_code, TYPED_TOP, QUEST_COLOR);
    static_cast<void>(AddWrappedText(*this, Small(), TextOf(m_isInvitation ? TextId::AccountInvitationHelp : TextId::AccountCodeHelp),
                                     {.topLeft = {TEXT_LEFT, TYPED_TOP + 30}, .widthPixels = TEXT_WIDTH, .lineHeightPixels = TEXT_LINE},
                                     TEXT_COLOR));
  }

  std::span<const Sprite> AccountView::Build(const XMINT2& _mousePixel)
  {
    Clear();
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, SPACE_COLOR);
    AddBar({0, 0}, SCREEN_WIDTH, HEAD_HEIGHT, EMPTY_BAR_COLOR);
    AddText(Large(), TextOf(TextId::AccountTitle), {MARGIN, 7}, QUEST_COLOR);
    const TextId close = m_isGate ? TextId::AccountQuit : TextId::AccountClose;
    const TextId back = m_page == Page::NewCode ? TextId::AccountCodeClose : TextId::AccountBack;
    AddTextRight(Small(), TextOf(m_page == Page::Choices ? close : back), {SCREEN_WIDTH - MARGIN, 8}, TEXT_COLOR);
    switch (m_page)
    {
    case Page::Invitation:
    case Page::Name:
    case Page::Code:
      DrawTyping();
      break;
    case Page::NewCode:
      DrawCode();
      break;
    default:
      DrawChoices(_mousePixel);
      break;
    }
    if (m_isWaiting || m_said.has_value())
    {
      const TextId said = m_isWaiting ? TextId::AccountWaiting : *m_said;
      static_cast<void>(AddWrappedText(*this, Small(), TextOf(said),
                                       {.topLeft = {TEXT_LEFT, SAID_TOP}, .widthPixels = TEXT_WIDTH, .lineHeightPixels = TEXT_LINE},
                                       QUEST_COLOR));
    }
    if (!m_isGate)
    {
      AddTextCentered(Small(), TextOf(TextId::AccountGoesOn), GOES_ON_TOP, QUIET_TEXT_COLOR);
    }
    AddArrow(_mousePixel, TEXT_COLOR);
    return Sprites();
  }

} // namespace Game
