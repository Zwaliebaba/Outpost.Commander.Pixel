#pragma once

#include "Secret.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Game
{

  /// Who the player is on each server, and which server answers at which address. A server is known by its mark, the hash of the key that
  /// its certificate proves. So it stays the same at another address, and another one at the same address is noticed.
  class KeyRing
  {
  public:
    /// Who answered at this address before, or nothing when nobody has gone there yet.
    [[nodiscard]] std::optional<Neuron::Digest> MarkAt(std::string_view _address) const;
    /// The secret of the player on the server with this mark. Each server gets one of its own, made when it is asked for the first time. So
    /// no server learns what another one knows. Without an address none is remembered.
    [[nodiscard]] Neuron::Digest KeyFor(const Neuron::Digest& _mark, std::string_view _address);

    /// As JSON text. The secrets are hidden, and only the same user on the same computer can read them.
    [[nodiscard]] std::string WriteText() const;
    /// Nothing when it is no such text, or from another user or computer.
    [[nodiscard]] static std::optional<KeyRing> ReadText(std::string_view _text);
    /// The text is right, but another user or computer hid the secrets in it.
    [[nodiscard]] static bool IsFromElsewhere(std::string_view _text);

    [[nodiscard]] bool operator==(const KeyRing&) const = default;

  private:
    struct Entry
    {
      Neuron::Digest mark{};
      Neuron::Digest key{};
      std::vector<std::string> addresses;

      [[nodiscard]] bool operator==(const Entry&) const = default;
    };

    std::vector<Entry> m_entries;
  };

} // namespace Game
