#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Neuron
{

  /// The IPv4 addresses behind a name, such as outpost.zwaliebaba.com, or behind an address itself. Empty when nobody knows the name. Can
  /// take many seconds.
  [[nodiscard]] std::vector<std::string> AddressesOf(const std::string& _name);

  /// Asks for them on a thread of its own, so that no picture waits for it.
  class AddressLookup
  {
  public:
    explicit AddressLookup(std::string _name);

    /// Nothing as long as there is no answer. Empty when nobody knows the name.
    [[nodiscard]] std::optional<std::vector<std::string>> Found() const;

  private:
    struct State;
    std::shared_ptr<State> m_state; // The thread has it too, because nobody can stop Windows while it looks.
  };

} // namespace Neuron
