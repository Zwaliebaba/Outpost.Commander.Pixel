#include "pch.h"

#include "DelayedLink.h"

#include <algorithm>
#include <utility>

namespace Neuron
{

  DelayedLink::DelayedLink(std::unique_ptr<Link> _inner) noexcept
    : m_inner(std::move(_inner))
  {
  }

  void DelayedLink::SetTrouble(const LinkTrouble& _trouble) noexcept
  {
    m_trouble = _trouble;
  }

  float DelayedLink::OneWaySeconds() noexcept
  {
    // Half of the way there, half of the way back, and never exactly as long as the last time.
    constexpr float UNEVEN = 0.15F;
    return m_trouble.roundTripSeconds / 2.0F * m_random.Between(1.0F - UNEVEN, 1.0F + UNEVEN);
  }

  void DelayedLink::Hold(std::vector<Waiting>& _queue, std::vector<std::byte> _message)
  {
    if (m_random.Between(0.0F, 1.0F) < m_trouble.lostFraction)
    {
      return;
    }
    _queue.push_back({OneWaySeconds(), std::move(_message)});
  }

  void DelayedLink::HoldSurely(std::vector<Waiting>& _queue, std::vector<std::byte> _message)
  {
    constexpr float NOTICE_SECONDS = 0.025F; // About what QUIC takes on top of the way there and back.
    float seconds = OneWaySeconds();
    while (m_random.Between(0.0F, 1.0F) < m_trouble.lostFraction)
    {
      seconds += m_trouble.roundTripSeconds + NOTICE_SECONDS;
    }
    _queue.push_back({_queue.empty() ? seconds : std::max(seconds, _queue.back().remainingSeconds), std::move(_message)});
  }

  bool DelayedLink::TakeDue(std::vector<Waiting>& _queue, std::vector<std::byte>& _message)
  {
    const auto due = std::ranges::find_if(_queue, [](const Waiting& _waiting) { return _waiting.remainingSeconds <= 0.0F; });
    if (due == _queue.end())
    {
      return false;
    }
    _message = std::move(due->message);
    _queue.erase(due);
    return true;
  }

  void DelayedLink::Advance(float _seconds)
  {
    for (std::vector<Waiting>* queue : {&m_outgoing, &m_incoming, &m_sureOutgoing, &m_sureIncoming})
    {
      for (Waiting& waiting : *queue)
      {
        waiting.remainingSeconds -= _seconds;
      }
    }
    std::vector<std::byte> message;
    while (TakeDue(m_outgoing, message))
    {
      m_inner->Send(message);
    }
    while (m_inner->Receive(message))
    {
      Hold(m_incoming, std::move(message));
      message.clear();
    }
    while (TakeDue(m_sureOutgoing, message))
    {
      m_inner->SendSurely(message);
    }
    while (m_inner->ReceiveSure(message))
    {
      HoldSurely(m_sureIncoming, std::move(message));
      message.clear();
    }
  }

  void DelayedLink::Send(std::span<const std::byte> _message)
  {
    Hold(m_outgoing, {_message.begin(), _message.end()});
  }

  bool DelayedLink::Receive(std::vector<std::byte>& _message)
  {
    return TakeDue(m_incoming, _message);
  }

  void DelayedLink::SendSurely(std::span<const std::byte> _message)
  {
    HoldSurely(m_sureOutgoing, {_message.begin(), _message.end()});
  }

  bool DelayedLink::ReceiveSure(std::vector<std::byte>& _message)
  {
    return TakeDue(m_sureIncoming, _message);
  }

  bool DelayedLink::IsOpen() const
  {
    return m_inner->IsOpen();
  }

} // namespace Neuron
