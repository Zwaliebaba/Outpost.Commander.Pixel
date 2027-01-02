#pragma once

#include "Secret.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

/// What a server has to know of passkeys (WebAuthn, https://www.w3.org/TR/webauthn-3/). The secret half of one never leaves the computer,
/// phone or hardware key that made it. A server sends a random number, and checks that the secret half signed it. Nothing here comes from a
/// server of somebody else, and nothing goes there.
namespace Neuron
{

  enum class PasskeyUse : std::uint8_t
  {
    Create,
    SignIn
  };

  /// The half of a passkey that everybody may know.
  struct Passkey
  {
    std::vector<std::byte> id{};
    std::vector<std::byte> publicKey{}; // As the one who made it wrote it, in COSE.

    [[nodiscard]] bool operator==(const Passkey&) const = default;
  };

  inline constexpr std::size_t MAX_PASSKEY_ID_BYTES = 1023; // The limit of the standard.

  /// What is signed in the end. The mark of the server is in it, so a signature that somebody made for one server is worth nothing on another
  /// one. Without that, a bad server could pass on the question of a good one and sign in there as the player.
  [[nodiscard]] Digest PasskeyChallenge(const Digest& _random, const Digest& _serverMark);

  /// The text whose hash is signed. Client and server both write it for themselves, so it is never sent and never read.
  [[nodiscard]] std::string PasskeyClientData(PasskeyUse _use, const Digest& _challenge, std::string_view _domain);

  /// From the authenticator data of a new passkey. Nothing when it is damaged, for another domain, made without asking for a PIN, a face or
  /// a finger, or of a kind that cannot be checked here. ES256 and RS256 can.
  [[nodiscard]] std::optional<Passkey> ReadNewPasskey(std::span<const std::byte> _authenticatorData, std::string_view _domain);

  /// What comes back when somebody signs in.
  struct PasskeySignature
  {
    std::vector<std::byte> id{}; // Of the passkey that was used.
    std::vector<std::byte> authenticatorData{};
    std::vector<std::byte> signature{};
  };

  /// Whether the owner of this public key signed exactly this.
  [[nodiscard]] bool IsSignedWith(std::span<const std::byte> _publicKey, std::string_view _clientData,
                                  std::span<const std::byte> _authenticatorData, std::span<const std::byte> _signature);
  /// The same, and it was for this domain, and somebody was asked for a PIN, a face or a finger.
  [[nodiscard]] bool IsSignIn(const Passkey& _passkey, const PasskeySignature& _signature, std::string_view _clientData,
                              std::string_view _domain);

} // namespace Neuron
