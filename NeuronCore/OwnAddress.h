#pragma once

#include <string>
#include <vector>

namespace Neuron
{

  /// Whether this computer has the address, such as 10.0.0.127. 127.0.0.1 is one of every computer. False when it is no IPv4 address.
  [[nodiscard]] bool IsOwnAddress(const std::string& _address) noexcept;

  /// The IPv4 addresses of this computer, without 127.0.0.1. Empty when it has no network.
  [[nodiscard]] std::vector<std::string> OwnAddresses();

} // namespace Neuron
