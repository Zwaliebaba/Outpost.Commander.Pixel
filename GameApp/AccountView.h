#pragma once

#include "AccountMessages.h"
#include "GameCanvas.h"
#include "GameTexts.h"
#include "ScreenArea.h"
#include "Sprite.h"

#include <DirectXMath.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Game
{

  /// What was pressed in one frame.
  struct AccountInput
  {
    bool toggles = false;
    bool leaves = false; // One step back, and then out.
    bool confirms = false;
    bool erases = false;
    std::string typed{};                         // Capitals, digits and spaces.
    std::optional<DirectX::XMINT2> clickPixel{}; // Of the scene.
  };

  /// What the player wants from the server or from Windows.
  struct AccountWish
  {
    enum class Kind : std::uint8_t
    {
      None,
      Look,
      Create,
      SignIn,
      MakeCode,
      UseCode,
      SignOutOthers
    };
    Kind kind = Kind::None;
    std::string text{}; // The name for a new passkey, or the code.
  };

  /// The screen for passkeys and recovery codes, over the whole screen (Design/ADR/ADR-035-passkeys.md). It shows and asks. The server decides,
  /// and only Windows ever sees a PIN, a face or a finger.
  class AccountView : private GameCanvas
  {
  public:
    explicit AccountView(const GameTextures& _textures);

    /// Call once per frame, also while it is closed.
    [[nodiscard]] AccountWish Step(const AccountInput& _input);
    [[nodiscard]] bool IsOpen() const noexcept
    {
      return m_page != Page::Closed;
    }
    /// What the server answered.
    void Hear(const AccountReply& _reply);
    /// How it went, in one line. Ends the waiting.
    void Say(TextId _text) noexcept;
    /// From the wish until the answer. Windows has its own window then.
    [[nodiscard]] bool IsWaiting() const noexcept
    {
      return m_isWaiting;
    }
    [[nodiscard]] std::span<const Neuron::Sprite> Build(const DirectX::XMINT2& _mousePixel);
    /// The button for a wish. Nothing when it is not offered now.
    [[nodiscard]] std::optional<Neuron::ScreenArea> AreaOf(AccountWish::Kind _kind) const;

  private:
    enum class Page : std::uint8_t
    {
      Closed,
      Choices,
      Name,
      Code,
      NewCode // To write down.
    };
    struct Choice
    {
      AccountWish::Kind kind = AccountWish::Kind::None;
      TextId text{};
      TextId note{};
    };

    [[nodiscard]] bool HasAccount() const noexcept
    {
      return m_status.passkeyCount > 0 || m_status.hasCode;
    }
    [[nodiscard]] std::vector<Choice> Choices() const;
    [[nodiscard]] AccountWish Choose(const AccountInput& _input);
    [[nodiscard]] AccountWish Type(const AccountInput& _input);
    [[nodiscard]] AccountWish Wait(AccountWish _wish);
    void DrawStatus();
    void DrawChoices(const DirectX::XMINT2& _mousePixel);
    void DrawTyping();
    void DrawCode();

    Page m_page = Page::Closed;
    AccountReply m_status; // As the server told it last.
    std::string m_typed;
    std::string m_code; // Shown once, and forgotten when the page closes.
    std::optional<TextId> m_said;
    AccountWish::Kind m_doubted = AccountWish::Kind::None; // Chosen once. It would leave a commander behind, so it has to be chosen twice.
    bool m_isWaiting = false;
  };

} // namespace Game
