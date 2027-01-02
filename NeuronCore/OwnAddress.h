#pragma once

#include <string>

namespace Neuron
{

  /// Whether this computer has the address, such as 10.0.0.127. 127.0.0.1 is one of every computer. False when it is no IPv4 address.
  [[nodiscard]] bool IsOwnAddress(const std::string& _address) noexcept;

} // namespace Neuron
