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

    /// For somebody who plays this commander now.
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
    void SignOutOthers(const Neuron::Digest& _commander, const AccountVisit& _visit) const;

    CommanderArchive* m_archive;
    Neuron::Digest m_mark;
  };

} // namespace Game
