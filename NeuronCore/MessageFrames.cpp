#include "pch.h"

#include "MessageFrames.h"

#include "ByteStream.h"
#include "Debug.h"
#include "Link.h"

#include <cstdint>
#include <utility>

namespace Neuron
{

  namespace
  {

    using Length = std::uint16_t;
    static_assert(Link::MAX_SURE_BYTES <= UINT16_MAX);

    constexpr std::size_t MAX_WAITING_MESSAGES = 1024; // Whoever sends more than anybody reads is not one of ours.

  } // namespace

  std::vector<std::byte> MessageFrames::Wrap(std::span<const std::byte> _message)
  {
    ASSERT_TEXT(!_message.empty() && _message.size() <= Link::MAX_SURE_BYTES, "No message of {} bytes fits.", _message.size());
    ByteWriter writer;
    writer.Write(static_cast<Length>(_message.size()));
    std::vector<std::byte> bytes(writer.Bytes().begin(), writer.Bytes().end());
    bytes.insert(bytes.end(), _message.begin(), _message.end());
    return bytes;
  }

  bool MessageFrames::Add(std::span<const std::byte> _bytes)
  {
    m_partial.insert(m_partial.end(), _bytes.begin(), _bytes.end());
    std::span<const std::byte> rest = m_partial;
    while (rest.size() >= sizeof(Length))
    {
      const std::size_t length = ByteReader(rest.first(sizeof(Length))).Read<Length>();
      if (length == 0 || length > Link::MAX_SURE_BYTES || m_whole.size() >= MAX_WAITING_MESSAGES)
      {
        return false;
      }
      if (rest.size() < sizeof(Length) + length)
      {
        break;
      }
      const std::span<const std::byte> message = rest.subspan(sizeof(Length), length);
      m_whole.emplace_back(message.begin(), message.end());
      rest = rest.subspan(sizeof(Length) + length);
    }
    m_partial.erase(m_partial.begin(), m_partial.end() - static_cast<std::ptrdiff_t>(rest.size()));
    return true;
  }

  bool MessageFrames::Take(std::vector<std::byte>& _message)
  {
    if (m_whole.empty())
    {
      return false;
    }
    _message = std::move(m_whole.front());
    m_whole.pop_front();
    return true;
  }

} // namespace Neuron
