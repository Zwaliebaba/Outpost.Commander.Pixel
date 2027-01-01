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

    LocalLink(std::shared_ptr<Queue> _outgoing, std::shared_ptr<Queue> _incoming) noexcept;

    [[nodiscard]] static std::pair<std::unique_ptr<LocalLink>, std::unique_ptr<LocalLink>> CreatePair();

    void Send(std::span<const std::byte> _message) override;
    [[nodiscard]] bool Receive(std::vector<std::byte>& _message) override;
    [[nodiscard]] bool IsOpen() const override;

  private:
    std::shared_ptr<Queue> m_outgoing;
    std::shared_ptr<Queue> m_incoming;
  };

} // namespace Neuron
