#pragma once

#include "AccountMessages.h"
#include "CommanderArchive.h"
#include "Passkey.h"
#include "Secret.h"

#include <cstdint>
#include <optional>

namespace Game
{

  /// What the desk has to remember of somebody who is connected.
  struct AccountVisit
  {
    Neuron::Digest computer{};              // The hash of its secret.
    std::optional<Neuron::Digest> random{}; // That was sent, and not answered yet. It is good for one answer.
    Neuron::PasskeyUse use = Neuron::PasskeyUse::SignIn;
    std::uint32_t askedTick = 0;
    std::optional<Neuron::Digest> invitation{}; // The hash of the one they showed. It is used up when the passkey is there.
    StoredCommander brought{};                  // What a commander has who is new here. Kept only with their first passkey.
  };

  /// Makes accounts and lets people in to them (Design/ADR/ADR-035-passkeys.md).
  class AccountDesk
  {
  public:
    /// Without an archive it has no accounts. The mark of the server is in every signature.
    AccountDesk(CommanderArchive* _archive, const Neuron::Digest& _mark) noexcept
      : m_archive(_archive),
        m_mark(_mark)
    {
    }

    /// Whether this computer may play the commander: they have a passkey, and it is signed in to them. Without an archive everybody may.
    [[nodiscard]] bool IsSignedIn(const Neuron::Digest& _commander, const Neuron::Digest& _computer) const;
    /// The first account owns the server. On one from before there were owners, that is the first one that comes in.
    void NoteArrival(const Neuron::Digest& _commander) const;
    /// For somebody who plays this commander now, or is at the door as them.
    [[nodiscard]] AccountReply Answer(const Neuron::Digest& _commander, AccountVisit& _visit, const AccountRequest& _request,
                                      std::uint32_t _tick) const;

  private:
    [[nodiscard]] AccountReply Ask(const Account& _account, AccountVisit& _visit, Neuron::PasskeyUse _use, std::uint32_t _tick) const;
    [[nodiscard]] AccountNews Create(const Neuron::Digest& _commander, const AccountVisit& _visit, const AccountRequest& _request) const;
    [[nodiscard]] AccountNews SignIn(const AccountVisit& _visit, const Neuron::PasskeySignature& _signature,
                                     const Neuron::Digest& _random) const;
    [[nodiscard]] AccountNews UseCode(const AccountVisit& _visit, std::string_view _code) const;
    /// Returns the code. The archive has only its hash.
    [[nodiscard]] std::string MakeCode(const Neuron::Digest& _commander, const AccountVisit& _visit) const;
    /// Somebody who has no account yet needs one, except for the first on a server.
    [[nodiscard]] bool NeedsInvitation(const Account& _account) const;
    /// Returns the code for somebody else. Of too many that nobody used, the oldest is worth nothing any more.
    [[nodiscard]] std::string Invite(const Neuron::Digest& _commander) const;
    void SignOutOthers(const Neuron::Digest& _commander, const AccountVisit& _visit) const;

    CommanderArchive* m_archive;
    Neuron::Digest m_mark;
  };

} // namespace Game
