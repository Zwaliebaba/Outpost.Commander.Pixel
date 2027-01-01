#include "pch.h"

#include "LocalLink.h"

namespace Neuron
{

  LocalLink::LocalLink(std::shared_ptr<Queue> _outgoing, std::shared_ptr<Queue> _incoming) noexcept
    : m_outgoing(std::move(_outgoing)),
      m_incoming(std::move(_incoming))
  {
  }

  std::pair<std::unique_ptr<LocalLink>, std::unique_ptr<LocalLink>> LocalLink::CreatePair()
  {
    const auto there = std::make_shared<Queue>();
    const auto back = std::make_shared<Queue>();
    return {std::make_unique<LocalLink>(there, back), std::make_unique<LocalLink>(back, there)};
  }

  void LocalLink::Send(std::span<const std::byte> _message)
  {
    m_outgoing->emplace_back(_message.begin(), _message.end());
  }

  bool LocalLink::Receive(std::vector<std::byte>& _message)
  {
    if (m_incoming->empty())
    {
      return false;
    }
    _message = std::move(m_incoming->front());
    m_incoming->pop_front();
    return true;
  }

  bool LocalLink::IsOpen() const
  {
    return m_incoming.use_count() > 1; // The other end holds it too, for as long as it exists.
  }

} // namespace Neuron
