#pragma once

#include "Link.h"

#include <deque>
#include <memory>
#include <utility>

namespace Neuron
{

  /// A connection inside one program, for whoever plays on the computer that is the server. Both ends belong to one thread.
  class LocalLink : public Link
  {
  public:
    using Queue = std::deque<std::vector<std::byte>>;
    /// What is under way in one direction.
    struct Way
    {
      Queue plain;
      Queue sure;
    };

    LocalLink(std::shared_ptr<Way> _outgoing, std::shared_ptr<Way> _incoming) noexcept;

    [[nodiscard]] static std::pair<std::unique_ptr<LocalLink>, std::unique_ptr<LocalLink>> CreatePair();

    void Send(std::span<const std::byte> _message) override;
    [[nodiscard]] bool Receive(std::vector<std::byte>& _message) override;
    void SendSurely(std::span<const std::byte> _message) override;
    [[nodiscard]] bool ReceiveSure(std::vector<std::byte>& _message) override;
    [[nodiscard]] bool IsOpen() const override;

  private:
    [[nodiscard]] static bool Take(Queue& _queue, std::vector<std::byte>& _message);

    std::shared_ptr<Way> m_outgoing;
    std::shared_ptr<Way> m_incoming;
  };

} // namespace Neuron
