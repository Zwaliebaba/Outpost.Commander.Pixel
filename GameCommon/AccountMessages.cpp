#include "pch.h"

#include "AccountMessages.h"

#include "ByteStream.h"
#include "WireHeader.h"

using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr std::size_t MAX_TEXT_BYTES = 64;
    constexpr std::size_t MAX_ANSWER_BYTES = 2048; // Of a passkey. A long key and a long name together stay below it.

    template <typename T> void WriteRow(ByteWriter& _writer, const T& _values)
    {
      _writer.Write(static_cast<std::uint16_t>(_values.size()));
      for (const auto value : _values)
      {
        _writer.Write(value);
      }
    }

    /// A std::string or a std::vector. Longer than the most is broken, before any room is made for it.
    template <typename T> [[nodiscard]] T ReadRow(ByteReader& _reader, std::size_t _most)
    {
      const std::size_t size = _reader.Read<std::uint16_t>();
      if (size > _most)
      {
        _reader.MarkBroken();
        return {};
      }
      T values;
      for (std::size_t i = 0; i < size && !_reader.IsBroken(); ++i)
      {
        values.push_back(_reader.Read<typename T::value_type>());
      }
      return values;
    }

    std::vector<std::byte> Taken(const ByteWriter& _writer)
    {
      return {_writer.Bytes().begin(), _writer.Bytes().end()};
    }

    bool IsLetterOrDigit(char _letter) noexcept
    {
      return (_letter >= 'A' && _letter <= 'Z') || (_letter >= 'a' && _letter <= 'z') || (_letter >= '0' && _letter <= '9');
    }

  } // namespace

  bool IsAccountName(std::string_view _name) noexcept
  {
    return !_name.empty() && _name.size() <= MAX_ACCOUNT_NAME && _name.front() != ' ' && _name.back() != ' ' &&
           _name.find("  ") == std::string_view::npos &&
           std::ranges::all_of(_name, [](char _letter) { return _letter == ' ' || IsLetterOrDigit(_letter); });
  }

  std::vector<std::byte> WriteAccountRequest(const AccountRequest& _request)
  {
    ByteWriter writer;
    WriteHeader(writer, MessageKind::AccountRequest);
    writer.Write(_request.action);
    WriteRow(writer, _request.text);
    WriteRow(writer, _request.signature.id);
    WriteRow(writer, _request.signature.authenticatorData);
    WriteRow(writer, _request.signature.signature);
    return Taken(writer);
  }

  bool ReadAccountRequest(std::span<const std::byte> _bytes, AccountRequest& _request)
  {
    ByteReader reader(_bytes);
    if (!ReadHeader(reader, MessageKind::AccountRequest))
    {
      return false;
    }
    _request.action = reader.ReadUpTo(AccountAction::Invite);
    _request.text = ReadRow<std::string>(reader, MAX_TEXT_BYTES);
    _request.signature.id = ReadRow<std::vector<std::byte>>(reader, MAX_PASSKEY_ID_BYTES);
    _request.signature.authenticatorData = ReadRow<std::vector<std::byte>>(reader, MAX_ANSWER_BYTES);
    _request.signature.signature = ReadRow<std::vector<std::byte>>(reader, MAX_ANSWER_BYTES);
    return reader.IsComplete();
  }

  std::vector<std::byte> WriteAccountReply(const AccountReply& _reply)
  {
    ByteWriter writer;
    WriteHeader(writer, MessageKind::AccountReply);
    writer.Write(_reply.news);
    WriteRow(writer, _reply.name);
    writer.Write(_reply.passkeyCount);
    writer.Write(_reply.computerCount);
    writer.Write(_reply.hasCode);
    writer.Write(_reply.isOwner);
    writer.Write(_reply.needsInvitation);
    writer.Write(_reply.invitationCount);
    WriteRow(writer, _reply.code);
    for (const std::byte byte : _reply.random)
    {
      writer.Write(byte);
    }
    writer.Write(static_cast<std::uint8_t>(_reply.knownIds.size()));
    for (const std::vector<std::byte>& id : _reply.knownIds)
    {
      WriteRow(writer, id);
    }
    return Taken(writer);
  }

  bool ReadAccountReply(std::span<const std::byte> _bytes, AccountReply& _reply)
  {
    ByteReader reader(_bytes);
    if (!ReadHeader(reader, MessageKind::AccountReply))
    {
      return false;
    }
    _reply.news = reader.ReadUpTo(AccountNews::NotKept);
    _reply.name = ReadRow<std::string>(reader, MAX_ACCOUNT_NAME);
    _reply.passkeyCount = reader.Read<std::uint8_t>();
    _reply.computerCount = reader.Read<std::uint8_t>();
    _reply.hasCode = reader.Read<bool>();
    _reply.isOwner = reader.Read<bool>();
    _reply.needsInvitation = reader.Read<bool>();
    _reply.invitationCount = reader.Read<std::uint8_t>();
    _reply.code = ReadRow<std::string>(reader, MAX_TEXT_BYTES);
    for (std::byte& byte : _reply.random)
    {
      byte = reader.Read<std::byte>();
    }
    const std::size_t idCount = reader.Read<std::uint8_t>();
    if (idCount > MAX_PASSKEYS || (!_reply.name.empty() && !IsAccountName(_reply.name)))
    {
      return false;
    }
    _reply.knownIds.clear();
    for (std::size_t i = 0; i < idCount; ++i)
    {
      _reply.knownIds.push_back(ReadRow<std::vector<std::byte>>(reader, MAX_PASSKEY_ID_BYTES));
    }
    return reader.IsComplete();
  }

} // namespace Game
