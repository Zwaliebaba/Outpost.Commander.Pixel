#pragma once

#include "ByteStream.h"

#include <cstdint>

namespace Game
{

  // A change in any message needs a new version. Two versions understand of each other only the first two bytes, and the answer.
  inline constexpr std::uint8_t WIRE_VERSION = 27;

  /// The second byte of every message.
  enum class MessageKind : std::uint8_t
  {
    None,
    Commands,
    Snapshot,
    Hello,  // This number and the next one stay as they are in every version.
    Answer, // The byte after the header is an Answer, also in every version.
    Deed,
    Record,
    AccountRequest,
    AccountReply
  };

  inline void WriteHeader(Neuron::ByteWriter& _writer, MessageKind _kind)
  {
    _writer.Write(WIRE_VERSION);
    _writer.Write(_kind);
  }

  [[nodiscard]] inline bool ReadHeader(Neuron::ByteReader& _reader, MessageKind _kind) noexcept
  {
    const auto version = _reader.Read<std::uint8_t>();
    return version == WIRE_VERSION && _reader.Read<MessageKind>() == _kind;
  }

} // namespace Game
