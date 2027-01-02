#pragma once

#include "NeuronCore.h"

#include <bcrypt.h>

#include "Passkey.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace NeuronCoreTests
{

  /// Does what Windows Hello, a phone or a hardware key does, with a real key pair and real signatures. No test can press a finger on
  /// something, so this is as near as they get.
  class TestAuthenticator
  {
  public:
    static constexpr std::uint8_t PRESENT = 0x01;
    static constexpr std::uint8_t VERIFIED = 0x04;
    static constexpr std::uint8_t HAS_PASSKEY = 0x40;

    explicit TestAuthenticator(std::string_view _domain, bool _isRsa = false)
      : m_domain(Neuron::HashOf(std::as_bytes(std::span(_domain)))),
        m_isRsa(_isRsa)
    {
      constexpr ULONG RSA_BITS = 2048;
      constexpr ULONG CURVE_BITS = 256;
      Check(BCryptOpenAlgorithmProvider(&m_algorithm, _isRsa ? BCRYPT_RSA_ALGORITHM : BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0));
      Check(BCryptGenerateKeyPair(m_algorithm, &m_key, _isRsa ? RSA_BITS : CURVE_BITS, 0));
      Check(BCryptFinalizeKeyPair(m_key, 0));
      const Neuron::Digest id = Neuron::RandomSecret();
      m_id.assign(id.begin(), id.end());
    }
    ~TestAuthenticator()
    {
      BCryptDestroyKey(m_key);
      BCryptCloseAlgorithmProvider(m_algorithm, 0);
    }
    TestAuthenticator(const TestAuthenticator&) = delete;
    TestAuthenticator& operator=(const TestAuthenticator&) = delete;
    TestAuthenticator(TestAuthenticator&&) = delete;
    TestAuthenticator& operator=(TestAuthenticator&&) = delete;

    [[nodiscard]] const std::vector<std::byte>& Id() const noexcept
    {
      return m_id;
    }

    /// The authenticator data of its new passkey.
    [[nodiscard]] std::vector<std::byte> Create(std::uint8_t _flags = PRESENT | VERIFIED | HAS_PASSKEY) const
    {
      std::vector<std::byte> data = Head(_flags);
      data.insert(data.end(), 16, std::byte{0}); // Which kind of device it is.
      Add(data, {0, static_cast<std::uint8_t>(m_id.size())});
      data.insert(data.end(), m_id.begin(), m_id.end());
      const std::vector<std::byte> blob = PublicKey();
      const std::span<const std::byte> numbers = std::span(blob).subspan(m_isRsa ? sizeof(BCRYPT_RSAKEY_BLOB) : sizeof(BCRYPT_ECCKEY_BLOB));
      if (m_isRsa)
      {
        constexpr std::size_t MODULUS_BYTES = 256;
        const std::span<const std::byte> exponent = numbers.first(numbers.size() - MODULUS_BYTES);
        Add(data, {0xA4, 0x01, 0x03, 0x03, 0x39, 0x01, 0x00, 0x20, 0x59, 0x01, 0x00}); // RS256, and 256 bytes follow.
        Add(data, numbers.last(MODULUS_BYTES));
        Add(data, {0x21, static_cast<std::uint8_t>(0x40 + exponent.size())});
        Add(data, exponent);
        return data;
      }
      Add(data, {0xA5, 0x01, 0x02, 0x03, 0x26, 0x20, 0x01, 0x21, 0x58, 0x20}); // ES256, and 32 bytes follow.
      Add(data, numbers.first(numbers.size() / 2));
      Add(data, {0x22, 0x58, 0x20});
      Add(data, numbers.last(numbers.size() / 2));
      return data;
    }

    [[nodiscard]] Neuron::PasskeySignature Sign(std::string_view _clientData, std::uint8_t _flags = PRESENT | VERIFIED) const
    {
      Neuron::PasskeySignature answer{.id = m_id, .authenticatorData = Head(_flags), .signature = {}};
      std::vector<std::byte> text = answer.authenticatorData;
      Add(text, Neuron::HashOf(std::as_bytes(std::span(_clientData))));
      Neuron::Digest hash = Neuron::HashOf(text);
      BCRYPT_PKCS1_PADDING_INFO padding{.pszAlgId = BCRYPT_SHA256_ALGORITHM};
      std::array<std::byte, 512> made{};
      ULONG size = 0;
      Check(BCryptSignHash(m_key, m_isRsa ? &padding : nullptr, reinterpret_cast<BYTE*>(hash.data()), static_cast<ULONG>(hash.size()),
                           reinterpret_cast<BYTE*>(made.data()), static_cast<ULONG>(made.size()), &size, m_isRsa ? BCRYPT_PAD_PKCS1 : 0));
      const std::span<const std::byte> both = std::span(made).first(size);
      if (m_isRsa)
      {
        answer.signature.assign(both.begin(), both.end());
        return answer;
      }
      std::vector<std::byte> numbers{};
      AddNumber(numbers, both.first(size / 2));
      AddNumber(numbers, both.last(size / 2));
      Add(answer.signature, {0x30, static_cast<std::uint8_t>(numbers.size())});
      Add(answer.signature, numbers);
      return answer;
    }

  private:
    static void Check(NTSTATUS _status)
    {
      if (_status < 0)
      {
        throw std::runtime_error("Windows made no key for the test.");
      }
    }
    static void Add(std::vector<std::byte>& _to, std::initializer_list<std::uint8_t> _bytes)
    {
      for (const std::uint8_t byte : _bytes)
      {
        _to.push_back(static_cast<std::byte>(byte));
      }
    }
    static void Add(std::vector<std::byte>& _to, std::span<const std::byte> _bytes)
    {
      _to.insert(_to.end(), _bytes.begin(), _bytes.end());
    }
    /// As ASN.1 wants it: no zeros in front, except one where the number would look negative.
    static void AddNumber(std::vector<std::byte>& _to, std::span<const std::byte> _number)
    {
      constexpr std::byte SIGN{0x80};
      while (_number.size() > 1 && _number.front() == std::byte{0})
      {
        _number = _number.subspan(1);
      }
      const bool looksNegative = (_number.front() & SIGN) != std::byte{0};
      Add(_to, {0x02, static_cast<std::uint8_t>(_number.size() + (looksNegative ? 1 : 0))});
      if (looksNegative)
      {
        _to.push_back(std::byte{0});
      }
      Add(_to, _number);
    }
    [[nodiscard]] std::vector<std::byte> Head(std::uint8_t _flags) const
    {
      std::vector<std::byte> head(m_domain.begin(), m_domain.end());
      Add(head, {_flags, 0, 0, 0, 0}); // It does not count its uses, like most.
      return head;
    }
    [[nodiscard]] std::vector<std::byte> PublicKey() const
    {
      const wchar_t* const format = m_isRsa ? BCRYPT_RSAPUBLIC_BLOB : BCRYPT_ECCPUBLIC_BLOB;
      std::array<std::byte, 600> blob{};
      ULONG size = 0;
      Check(BCryptExportKey(m_key, nullptr, format, reinterpret_cast<BYTE*>(blob.data()), static_cast<ULONG>(blob.size()), &size, 0));
      const std::span<const std::byte> bytes = std::span(blob).first(size);
      return {bytes.begin(), bytes.end()};
    }

    Neuron::Digest m_domain;
    bool m_isRsa;
    std::vector<std::byte> m_id;
    BCRYPT_ALG_HANDLE m_algorithm = nullptr;
    BCRYPT_KEY_HANDLE m_key = nullptr;
  };

} // namespace NeuronCoreTests
