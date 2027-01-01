#pragma once

#include "Link.h"
#include "RandomSequence.h"

#include <memory>

namespace Neuron
{

  /// How bad a connection pretends to be, on top of what it really is.
  struct LinkTrouble
  {
    float roundTripSeconds = 0.0F;
    float lostFraction = 0.0F; // Of the messages, in each direction.
  };

  /// Makes a good connection worse on purpose, to feel on one desk what a server far away does.
  class DelayedLink : public Link
  {
  public:
    explicit DelayedLink(std::unique_ptr<Link> _inner) noexcept;

    void SetTrouble(const LinkTrouble& _trouble) noexcept;
    /// Lets time pass. Without it nothing arrives that was delayed.
    void Advance(float _seconds);

    void Send(std::span<const std::byte> _message) override;
    [[nodiscard]] bool Receive(std::vector<std::byte>& _message) override;
    [[nodiscard]] bool IsOpen() const override;

  private:
    struct Waiting
    {
      float remainingSeconds = 0.0F;
      std::vector<std::byte> message;
    };

    void Hold(std::vector<Waiting>& _queue, std::vector<std::byte> _message);
    [[nodiscard]] static bool TakeDue(std::vector<Waiting>& _queue, std::vector<std::byte>& _message);

    std::unique_ptr<Link> m_inner;
    LinkTrouble m_trouble;
    RandomSequence m_random{1};
    std::vector<Waiting> m_outgoing;
    std::vector<Waiting> m_incoming;
  };

} // namespace Neuron
