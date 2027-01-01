#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace Neuron
{

  /// One end of a connection. A message arrives whole or not at all, and perhaps later than the one sent after it.
  class Link
  {
  public:
    static constexpr std::size_t MAX_MESSAGE_BYTES = 1100; // What fits in one packet on any connection.

    Link() = default;
    virtual ~Link() = default;
    Link(const Link&) = delete;
    Link& operator=(const Link&) = delete;
    Link(Link&&) = delete;
    Link& operator=(Link&&) = delete;

    virtual void Send(std::span<const std::byte> _message) = 0;
    /// Takes the next message that arrived. Returns false when there is none.
    [[nodiscard]] virtual bool Receive(std::vector<std::byte>& _message) = 0;
    /// False once the other side is gone or could not be reached.
    [[nodiscard]] virtual bool IsOpen() const = 0;
  };

} // namespace Neuron
