#include "pch.h"

#include "NeuronCore.h"

#include <bcrypt.h>

#include "Passkey.h"

#include <algorithm>
#include <format>
#include <limits>
#include <utility>

namespace Neuron
{

  namespace
  {

    using Bytes = std::span<const std::byte>;

    constexpr std::size_t COORDINATE_BYTES = 32; // Of a point on the curve P-256.

    /// Reads from the front. Everything here comes from another computer: past the end there is nothing, and it says so.
    class Cursor
    {
    public:
      explicit Cursor(Bytes _bytes) noexcept
        : m_bytes(_bytes)
      {
      }
      [[nodiscard]] std::optional<Bytes> Take(std::size_t _count) noexcept
      {
        if (_count > m_bytes.size())
        {
          return std::nullopt;
        }
        const Bytes taken = m_bytes.first(_count);
        m_bytes = m_bytes.subspan(_count);
        return taken;
      }
      /// A number with the high byte first.
      [[nodiscard]] std::optional<std::uint64_t> TakeNumber(std::size_t _byteCount) noexcept
      {
        constexpr unsigned BITS = 8;
        const std::optional<Bytes> bytes = Take(_byteCount);
        if (!bytes.has_value())
        {
          return std::nullopt;
        }
        std::uint64_t number = 0;
        for (const std::byte byte : *bytes)
        {
          number = (number << BITS) | std::to_integer<std::uint64_t>(byte);
        }
        return number;
      }
      [[nodiscard]] std::size_t Left() const noexcept
      {
        return m_bytes.size();
      }

    private:
      Bytes m_bytes;
    };

    // CBOR, only as far as a public key needs it (RFC 8949).

    enum class CborKind : std::uint8_t
    {
      Number,
      NegativeNumber,
      Bytes,
      Text,
      List,
      Map
    };

    struct CborHead
    {
      std::uint8_t kind = 0;   // A CborKind, or one that is not needed here.
      std::uint64_t value = 0; // The number, or how much follows.
    };

    std::optional<CborHead> TakeHead(Cursor& _cursor) noexcept
    {
      constexpr unsigned VALUE_BITS = 5;
      constexpr std::uint64_t VALUE_MASK = 31;
      constexpr std::uint64_t LARGEST_INSIDE = 23; // Above that it says how many bytes the value takes.
      constexpr std::uint64_t EIGHT_BYTES = 27;
      const std::optional<std::uint64_t> first = _cursor.TakeNumber(1);
      if (!first.has_value())
      {
        return std::nullopt;
      }
      const auto kind = static_cast<std::uint8_t>(*first >> VALUE_BITS);
      const std::uint64_t value = *first & VALUE_MASK;
      if (value <= LARGEST_INSIDE)
      {
        return CborHead{.kind = kind, .value = value};
      }
      if (value > EIGHT_BYTES)
      {
        return std::nullopt;
      }
      const std::optional<std::uint64_t> longer = _cursor.TakeNumber(std::size_t{1} << (value - LARGEST_INSIDE - 1));
      return longer.has_value() ? std::optional(CborHead{.kind = kind, .value = *longer}) : std::nullopt;
    }

    std::optional<std::int64_t> AsNumber(const CborHead& _head) noexcept
    {
      if (_head.value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
      {
        return std::nullopt;
      }
      const auto value = static_cast<std::int64_t>(_head.value);
      if (_head.kind == static_cast<std::uint8_t>(CborKind::Number))
      {
        return value;
      }
      return _head.kind == static_cast<std::uint8_t>(CborKind::NegativeNumber) ? std::optional(-1 - value) : std::nullopt;
    }

    // COSE: what stands at which number in a key (RFC 9052, 9053 and 8230).
    constexpr std::int64_t KIND_LABEL = 1;
    constexpr std::int64_t ALGORITHM_LABEL = 3;
    constexpr std::int64_t CURVE_LABEL = -1;
    constexpr std::int64_t X_LABEL = -2;
    constexpr std::int64_t Y_LABEL = -3;
    constexpr std::int64_t MODULUS_LABEL = -1;
    constexpr std::int64_t EXPONENT_LABEL = -2;
    constexpr std::int64_t CURVE_KIND = 2;
    constexpr std::int64_t RSA_KIND = 3;
    constexpr std::int64_t P256 = 1;
    constexpr std::int64_t ES256 = -7;
    constexpr std::int64_t RS256 = -257;

    struct KeyParts
    {
      std::vector<std::pair<std::int64_t, std::int64_t>> numbers;
      std::vector<std::pair<std::int64_t, Bytes>> bytes;

      [[nodiscard]] bool Is(std::int64_t _label, std::int64_t _value) const noexcept
      {
        return std::ranges::find(numbers, std::pair{_label, _value}) != numbers.end();
      }
      [[nodiscard]] Bytes At(std::int64_t _label) const noexcept
      {
        const auto found = std::ranges::find(bytes, _label, &std::pair<std::int64_t, Bytes>::first);
        return found == bytes.end() ? Bytes{} : found->second;
      }
      [[nodiscard]] bool Has(std::int64_t _label) const noexcept
      {
        return std::ranges::contains(numbers, _label, &std::pair<std::int64_t, std::int64_t>::first) ||
               std::ranges::contains(bytes, _label, &std::pair<std::int64_t, Bytes>::first);
      }
    };

    std::optional<KeyParts> TakeKeyParts(Cursor& _cursor)
    {
      constexpr std::uint64_t MOST_PARTS = 16;
      const std::optional<CborHead> map = TakeHead(_cursor);
      if (!map.has_value() || map->kind != static_cast<std::uint8_t>(CborKind::Map) || map->value > MOST_PARTS)
      {
        return std::nullopt;
      }
      KeyParts parts;
      for (std::uint64_t i = 0; i < map->value; ++i)
      {
        const std::optional<CborHead> labelHead = TakeHead(_cursor);
        const std::optional<std::int64_t> label = labelHead.has_value() ? AsNumber(*labelHead) : std::nullopt;
        const std::optional<CborHead> head = label.has_value() ? TakeHead(_cursor) : std::nullopt;
        if (!head.has_value() || parts.Has(*label))
        {
          return std::nullopt;
        }
        if (const std::optional<std::int64_t> number = AsNumber(*head))
        {
          parts.numbers.emplace_back(*label, *number);
          continue;
        }
        const std::optional<Bytes> bytes = head->kind == static_cast<std::uint8_t>(CborKind::Bytes) && head->value <= _cursor.Left()
                                             ? _cursor.Take(static_cast<std::size_t>(head->value))
                                             : std::nullopt;
        if (!bytes.has_value())
        {
          return std::nullopt;
        }
        parts.bytes.emplace_back(*label, *bytes);
      }
      return parts;
    }

    BYTE* ForWindows(Bytes _bytes) noexcept
    {
      return const_cast<BYTE*>(reinterpret_cast<const BYTE*>(_bytes.data())); // The interfaces of Windows say so, and only read.
    }

    template <typename T> void Append(std::vector<std::byte>& _to, const T& _part)
    {
      const Bytes bytes = std::as_bytes(std::span(&_part, 1));
      _to.insert(_to.end(), bytes.begin(), bytes.end());
    }

    void Append(std::vector<std::byte>& _to, Bytes _part)
    {
      _to.insert(_to.end(), _part.begin(), _part.end());
    }

    /// A public key that Windows can check signatures with.
    class CheckingKey
    {
    public:
      CheckingKey(LPCWSTR _algorithm, LPCWSTR _format, Bytes _key) noexcept
      {
        if (BCryptOpenAlgorithmProvider(&m_algorithm, _algorithm, nullptr, 0) >= 0)
        {
          static_cast<void>(
            BCryptImportKeyPair(m_algorithm, nullptr, _format, &m_key, ForWindows(_key), static_cast<ULONG>(_key.size()), 0));
        }
      }
      ~CheckingKey()
      {
        if (m_key != nullptr)
        {
          BCryptDestroyKey(m_key);
        }
        if (m_algorithm != nullptr)
        {
          BCryptCloseAlgorithmProvider(m_algorithm, 0);
        }
      }
      CheckingKey(const CheckingKey&) = delete;
      CheckingKey& operator=(const CheckingKey&) = delete;
      CheckingKey(CheckingKey&&) = delete;
      CheckingKey& operator=(CheckingKey&&) = delete;

      [[nodiscard]] bool IsUsable() const noexcept
      {
        return m_key != nullptr;
      }
      [[nodiscard]] bool HasSigned(const Digest& _hash, Bytes _signature, void* _padding, ULONG _flags) const noexcept
      {
        return IsUsable() && !_signature.empty() &&
               BCryptVerifySignature(m_key, _padding, ForWindows(_hash), static_cast<ULONG>(_hash.size()), ForWindows(_signature),
                                     static_cast<ULONG>(_signature.size()), _flags) >= 0;
      }

    private:
      BCRYPT_ALG_HANDLE m_algorithm = nullptr;
      BCRYPT_KEY_HANDLE m_key = nullptr;
    };

    /// One of the two numbers of a signature on a curve, filled up to the length that Windows wants.
    bool TakeCoordinate(Cursor& _cursor, std::vector<std::byte>& _to)
    {
      constexpr std::uint64_t INTEGER_TAG = 0x02;
      if (_cursor.TakeNumber(1) != INTEGER_TAG)
      {
        return false;
      }
      const std::optional<std::uint64_t> size = _cursor.TakeNumber(1);
      std::optional<Bytes> bytes = size.has_value() ? _cursor.Take(static_cast<std::size_t>(*size)) : std::nullopt;
      if (!bytes.has_value())
      {
        return false;
      }
      while (!bytes->empty() && bytes->front() == std::byte{0})
      {
        bytes = bytes->subspan(1);
      }
      if (bytes->size() > COORDINATE_BYTES)
      {
        return false;
      }
      _to.insert(_to.end(), COORDINATE_BYTES - bytes->size(), std::byte{0});
      Append(_to, *bytes);
      return true;
    }

    /// From the way of ASN.1, which passkeys use, to the one of Windows: both numbers one after the other. Empty when it is no signature.
    std::vector<std::byte> SignatureForWindows(Bytes _signature)
    {
      constexpr std::uint64_t SEQUENCE_TAG = 0x30;
      Cursor cursor(_signature);
      const bool isSequence = cursor.TakeNumber(1) == SEQUENCE_TAG;
      const std::optional<std::uint64_t> size = cursor.TakeNumber(1);
      std::vector<std::byte> both;
      if (!isSequence || size != cursor.Left() || !TakeCoordinate(cursor, both) || !TakeCoordinate(cursor, both) || cursor.Left() != 0)
      {
        return {};
      }
      return both;
    }

    std::vector<std::byte> CurveKeyForWindows(const KeyParts& _parts)
    {
      const Bytes x = _parts.At(X_LABEL);
      const Bytes y = _parts.At(Y_LABEL);
      if (!_parts.Is(KIND_LABEL, CURVE_KIND) || !_parts.Is(CURVE_LABEL, P256) || x.size() != COORDINATE_BYTES ||
          y.size() != COORDINATE_BYTES)
      {
        return {};
      }
      std::vector<std::byte> key;
      Append(key, BCRYPT_ECCKEY_BLOB{.dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC, .cbKey = COORDINATE_BYTES});
      Append(key, x);
      Append(key, y);
      return key;
    }

    std::vector<std::byte> RsaKeyForWindows(const KeyParts& _parts)
    {
      constexpr std::size_t LEAST_BYTES = 256; // 2048 bits. Nobody makes a shorter one, and it would be unsafe.
      constexpr std::size_t MOST_BYTES = 512;
      constexpr std::size_t MOST_EXPONENT_BYTES = 4;
      constexpr ULONG BITS = 8;
      const Bytes modulus = _parts.At(MODULUS_LABEL);
      const Bytes exponent = _parts.At(EXPONENT_LABEL);
      if (!_parts.Is(KIND_LABEL, RSA_KIND) || modulus.size() < LEAST_BYTES || modulus.size() > MOST_BYTES || exponent.empty() ||
          exponent.size() > MOST_EXPONENT_BYTES)
      {
        return {};
      }
      std::vector<std::byte> key;
      Append(key, BCRYPT_RSAKEY_BLOB{.Magic = BCRYPT_RSAPUBLIC_MAGIC,
                                     .BitLength = static_cast<ULONG>(modulus.size()) * BITS,
                                     .cbPublicExp = static_cast<ULONG>(exponent.size()),
                                     .cbModulus = static_cast<ULONG>(modulus.size()),
                                     .cbPrime1 = 0,
                                     .cbPrime2 = 0});
      Append(key, exponent);
      Append(key, modulus);
      return key;
    }

    bool IsKeyUsable(const KeyParts& _parts)
    {
      if (_parts.Is(ALGORITHM_LABEL, ES256))
      {
        return CheckingKey(BCRYPT_ECDSA_P256_ALGORITHM, BCRYPT_ECCPUBLIC_BLOB, CurveKeyForWindows(_parts)).IsUsable();
      }
      return _parts.Is(ALGORITHM_LABEL, RS256) &&
             CheckingKey(BCRYPT_RSA_ALGORITHM, BCRYPT_RSAPUBLIC_BLOB, RsaKeyForWindows(_parts)).IsUsable();
    }

    struct AuthenticatorHead
    {
      bool isVerified = false; // Somebody was there, and it was the owner.
      bool hasPasskey = false;
      bool hasExtensions = false;
    };

    /// The part that every answer begins with. Nothing when it is for another domain.
    std::optional<AuthenticatorHead> TakeAuthenticatorHead(Cursor& _cursor, std::string_view _domain)
    {
      constexpr std::uint64_t IS_PRESENT = 0x01;
      constexpr std::uint64_t IS_VERIFIED = 0x04;
      constexpr std::uint64_t HAS_PASSKEY = 0x40;
      constexpr std::uint64_t HAS_EXTENSIONS = 0x80;
      const Digest wanted = HashOf(std::as_bytes(std::span(_domain)));
      const std::optional<Bytes> domain = _cursor.Take(wanted.size());
      const std::optional<std::uint64_t> flags = _cursor.TakeNumber(1);
      const std::optional<std::uint64_t> count = _cursor.TakeNumber(4); // Of uses. Most passkeys always say zero, so it proves nothing.
      if (!domain.has_value() || !flags.has_value() || !count.has_value() || !std::ranges::equal(*domain, wanted))
      {
        return std::nullopt;
      }
      return AuthenticatorHead{.isVerified = (*flags & IS_PRESENT) != 0 && (*flags & IS_VERIFIED) != 0,
                               .hasPasskey = (*flags & HAS_PASSKEY) != 0,
                               .hasExtensions = (*flags & HAS_EXTENSIONS) != 0};
    }

    /// Without the signs that stand for something in an address, and without an end.
    std::string Base64Of(Bytes _bytes)
    {
      constexpr std::string_view LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
      constexpr unsigned BITS = 8;
      constexpr unsigned LETTER_BITS = 6;
      constexpr unsigned LETTER_MASK = 63;
      std::string text;
      unsigned kept = 0;
      unsigned keptBits = 0;
      for (const std::byte byte : _bytes)
      {
        kept = (kept << BITS) | std::to_integer<unsigned>(byte);
        keptBits += BITS;
        while (keptBits >= LETTER_BITS)
        {
          keptBits -= LETTER_BITS;
          text += LETTERS[(kept >> keptBits) & LETTER_MASK];
        }
      }
      if (keptBits > 0)
      {
        text += LETTERS[(kept << (LETTER_BITS - keptBits)) & LETTER_MASK];
      }
      return text;
    }

  } // namespace

  Digest PasskeyChallenge(const Digest& _random, const Digest& _serverMark)
  {
    std::vector<std::byte> both(_random.begin(), _random.end());
    Append(both, Bytes(_serverMark));
    return HashOf(both);
  }

  std::string PasskeyClientData(PasskeyUse _use, const Digest& _challenge, std::string_view _domain)
  {
    return std::format(R"({{"type":"webauthn.{}","challenge":"{}","origin":"https://{}","crossOrigin":false}})",
                       _use == PasskeyUse::Create ? "create" : "get", Base64Of(_challenge), _domain);
  }

  std::optional<Passkey> ReadNewPasskey(std::span<const std::byte> _authenticatorData, std::string_view _domain)
  {
    constexpr std::size_t KIND_OF_DEVICE_BYTES = 16; // Anybody can claim to be one, so it is not kept.
    Cursor cursor(_authenticatorData);
    const std::optional<AuthenticatorHead> head = TakeAuthenticatorHead(cursor, _domain);
    if (!head.has_value() || !head->isVerified || !head->hasPasskey || !cursor.Take(KIND_OF_DEVICE_BYTES).has_value())
    {
      return std::nullopt;
    }
    const std::optional<std::uint64_t> idSize = cursor.TakeNumber(2);
    const std::optional<Bytes> id =
      idSize.has_value() && *idSize > 0 && *idSize <= MAX_PASSKEY_ID_BYTES ? cursor.Take(static_cast<std::size_t>(*idSize)) : std::nullopt;
    if (!id.has_value())
    {
      return std::nullopt;
    }
    const Bytes rest = _authenticatorData.last(cursor.Left());
    const std::optional<KeyParts> parts = TakeKeyParts(cursor);
    if (!parts.has_value() || (cursor.Left() > 0 && !head->hasExtensions) || !IsKeyUsable(*parts))
    {
      return std::nullopt;
    }
    const Bytes key = rest.first(rest.size() - cursor.Left());
    return Passkey{.id = {id->begin(), id->end()}, .publicKey = {key.begin(), key.end()}};
  }

  bool IsSignedWith(std::span<const std::byte> _publicKey, std::string_view _clientData, std::span<const std::byte> _authenticatorData,
                    std::span<const std::byte> _signature)
  {
    Cursor cursor(_publicKey);
    const std::optional<KeyParts> parts = TakeKeyParts(cursor);
    if (!parts.has_value())
    {
      return false;
    }
    std::vector<std::byte> text(_authenticatorData.begin(), _authenticatorData.end());
    Append(text, Bytes(HashOf(std::as_bytes(std::span(_clientData)))));
    const Digest hash = HashOf(text);
    if (parts->Is(ALGORITHM_LABEL, ES256))
    {
      return CheckingKey(BCRYPT_ECDSA_P256_ALGORITHM, BCRYPT_ECCPUBLIC_BLOB, CurveKeyForWindows(*parts))
        .HasSigned(hash, SignatureForWindows(_signature), nullptr, 0);
    }
    if (parts->Is(ALGORITHM_LABEL, RS256))
    {
      BCRYPT_PKCS1_PADDING_INFO padding{.pszAlgId = BCRYPT_SHA256_ALGORITHM};
      return CheckingKey(BCRYPT_RSA_ALGORITHM, BCRYPT_RSAPUBLIC_BLOB, RsaKeyForWindows(*parts))
        .HasSigned(hash, _signature, &padding, BCRYPT_PAD_PKCS1);
    }
    return false;
  }

  bool IsSignIn(const Passkey& _passkey, const PasskeySignature& _signature, std::string_view _clientData, std::string_view _domain)
  {
    Cursor cursor(_signature.authenticatorData);
    const std::optional<AuthenticatorHead> head = TakeAuthenticatorHead(cursor, _domain);
    return head.has_value() && head->isVerified && _signature.id == _passkey.id &&
           IsSignedWith(_passkey.publicKey, _clientData, _signature.authenticatorData, _signature.signature);
  }

} // namespace Neuron
