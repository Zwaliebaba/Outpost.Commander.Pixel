#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace Neuron
{

  /// One end of a connection, with two ways to send. What is sent plainly arrives whole or not at all, and perhaps later than what was sent
  /// after it. What is sent surely arrives once and in order, for as long as the connection lives, but whatever is lost holds up the rest.
  class Link
  {
  public:
    static constexpr std::size_t MAX_MESSAGE_BYTES = 1100; // What fits in one packet on any connection.
    static constexpr std::size_t MAX_SURE_BYTES = 16384;   // For a message that arrives surely. It may take several packets.

    Link() = default;
    virtual ~Link() = default;
    Link(const Link&) = delete;
    Link& operator=(const Link&) = delete;
    Link(Link&&) = delete;
    Link& operator=(Link&&) = delete;

    virtual void Send(std::span<const std::byte> _message) = 0;
    /// Takes the next message that arrived. Returns false when there is none.
    [[nodiscard]] virtual bool Receive(std::vector<std::byte>& _message) = 0;
    virtual void SendSurely(std::span<const std::byte> _message) = 0;
    /// Takes the next one of those that were sent surely. Returns false when there is none.
    [[nodiscard]] virtual bool ReceiveSure(std::vector<std::byte>& _message) = 0;
    /// False once the other side is gone or could not be reached.
    [[nodiscard]] virtual bool IsOpen() const = 0;
  };

} // namespace Neuron
