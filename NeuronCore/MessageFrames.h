#pragma once

#include <cstddef>
#include <deque>
#include <span>
#include <vector>

namespace Neuron
{

  /// Messages in a stream. A stream is one long row of bytes that arrives in pieces of any size, so every message says first how long it is.
  class MessageFrames
  {
  public:
    /// The bytes to send for one message, which may not be longer than Link::MAX_SURE_BYTES.
    [[nodiscard]] static std::vector<std::byte> Wrap(std::span<const std::byte> _message);

    /// Takes in what arrived. Returns false when it cannot be right, and nothing after that can be.
    [[nodiscard]] bool Add(std::span<const std::byte> _bytes);
    /// The next whole message. Returns false when there is none yet.
    [[nodiscard]] bool Take(std::vector<std::byte>& _message);

  private:
    std::vector<std::byte> m_partial;
    std::deque<std::vector<std::byte>> m_whole;
  };

} // namespace Neuron
