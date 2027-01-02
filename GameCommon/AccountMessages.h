#pragma once

#include "Passkey.h"
#include "Secret.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

/// What client and server say to each other about accounts (Design/ADR/ADR-035-passkeys.md). It travels surely.
namespace Game
{

  /// For whom every passkey of the game is. Windows, a phone and a hardware key keep them under this name, so after a change of it nobody can
  /// use theirs any more.
  inline constexpr std::string_view PASSKEY_DOMAIN = "zwaliebaba.com";

  inline constexpr std::size_t MAX_ACCOUNT_NAME = 16;
  inline constexpr std::size_t MAX_PASSKEYS = 8;
  /// Letters, digits and single spaces between them.
  [[nodiscard]] bool IsAccountName(std::string_view _name) noexcept;

  enum class AccountAction : std::uint8_t
  {
    None,
    Look,          // How it stands with the account.
    AskToCreate,   // The random number for a new passkey. Somebody new brings an invitation, if the server wants one.
    AskToSignIn,   // The one for an old passkey.
    Create,        // Here is the new passkey.
    SignIn,        // Here is the signature.
    MakeCode,      // A new recovery code. The old one no longer works.
    UseCode,       // Sign in with it.
    SignOutOthers, // Only this computer stays signed in.
    Invite         // A code with which one other player can make an account. For the owner of the server.
  };

  struct AccountRequest
  {
    AccountAction action = AccountAction::None;
    std::string text{};                   // The name for Create, the code for UseCode, the invitation for AskToCreate.
    Neuron::PasskeySignature signature{}; // For SignIn. Create has only the authenticator data.
  };

  enum class AccountNews : std::uint8_t
  {
    None,
    Status,
    Challenge,
    Created,
    SignedIn, // From the next hello on, this computer plays the commander of that account.
    CodeMade,
    OthersSignedOut,
    NotAccepted, // The passkey or the signature is not right, or came too late.
    UnknownHere, // This server knows no such passkey or code.
    TooMany,     // Passkeys.
    InvitationMade,
    NoInvitation, // It is missing, wrong or used.
    NotKept       // This server remembers nobody.
  };

  /// The answer to every request. How it stands with the account is always in it.
  struct AccountReply
  {
    AccountNews news = AccountNews::None;
    std::string name{}; // Empty as long as there is no account.
    std::uint8_t passkeyCount = 0;
    std::uint8_t computerCount = 0;
    bool hasCode = false;
    bool isOwner = false;                           // Of the server. They invite the others.
    bool needsInvitation = false;                   // A new account here takes one.
    std::uint8_t invitationCount = 0;               // That nobody used yet.
    std::string code{};                             // With CodeMade or InvitationMade, and never again.
    Neuron::Digest random{};                        // With Challenge.
    std::vector<std::vector<std::byte>> knownIds{}; // With Challenge, for a new passkey. Whoever has one of them makes no second one.
  };

  /// Structures to bytes and back, as in BattleWire.h.
  [[nodiscard]] std::vector<std::byte> WriteAccountRequest(const AccountRequest& _request);
  [[nodiscard]] bool ReadAccountRequest(std::span<const std::byte> _bytes, AccountRequest& _request);
  [[nodiscard]] std::vector<std::byte> WriteAccountReply(const AccountReply& _reply);
  [[nodiscard]] bool ReadAccountReply(std::span<const std::byte> _bytes, AccountReply& _reply);

} // namespace Game
