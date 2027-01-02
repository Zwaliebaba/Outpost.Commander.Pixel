#include "pch.h"

#include "LocalLink.h"

namespace Neuron
{

  LocalLink::LocalLink(std::shared_ptr<Way> _outgoing, std::shared_ptr<Way> _incoming) noexcept
    : m_outgoing(std::move(_outgoing)),
      m_incoming(std::move(_incoming))
  {
  }

  std::pair<std::unique_ptr<LocalLink>, std::unique_ptr<LocalLink>> LocalLink::CreatePair()
  {
    const auto there = std::make_shared<Way>();
    const auto back = std::make_shared<Way>();
    return {std::make_unique<LocalLink>(there, back), std::make_unique<LocalLink>(back, there)};
  }

  void LocalLink::Send(std::span<const std::byte> _message)
  {
    m_outgoing->plain.emplace_back(_message.begin(), _message.end());
  }

  void LocalLink::SendSurely(std::span<const std::byte> _message)
  {
    m_outgoing->sure.emplace_back(_message.begin(), _message.end());
  }

  bool LocalLink::Take(Queue& _queue, std::vector<std::byte>& _message)
  {
    if (_queue.empty())
    {
      return false;
    }
    _message = std::move(_queue.front());
    _queue.pop_front();
    return true;
  }

  bool LocalLink::Receive(std::vector<std::byte>& _message)
  {
    return Take(m_incoming->plain, _message);
  }

  bool LocalLink::ReceiveSure(std::vector<std::byte>& _message)
  {
    return Take(m_incoming->sure, _message);
  }

  bool LocalLink::IsOpen() const
  {
    return m_incoming.use_count() > 1; // The other end holds it too, for as long as it exists.
  }

} // namespace Neuron
