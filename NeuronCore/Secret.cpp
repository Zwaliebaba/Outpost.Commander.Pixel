#include "pch.h"

#include "NeuronCore.h"

#include <bcrypt.h>
#include <dpapi.h>

#include "Secret.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <stdexcept>

namespace Neuron
{

  namespace
  {

    /// The interfaces of Windows want a pointer to bytes that can be changed, also where they only read.
    BYTE* ForWindows(std::span<const std::byte> _bytes) noexcept
    {
      return const_cast<BYTE*>(reinterpret_cast<const BYTE*>(_bytes.data()));
    }

    /// Takes what Windows made, and gives its memory back.
    std::vector<std::byte> Take(const DATA_BLOB& _blob)
    {
      const std::span<const std::byte> bytes = std::as_bytes(std::span(_blob.pbData, _blob.cbData));
      std::vector<std::byte> taken(bytes.begin(), bytes.end());
      LocalFree(_blob.pbData);
      return taken;
    }

  } // namespace

  Digest RandomSecret()
  {
    Digest secret{};
    if (BCryptGenRandom(nullptr, ForWindows(secret), static_cast<ULONG>(secret.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
    {
      throw std::runtime_error("Windows gave no random numbers.");
    }
    return secret;
  }

  Digest HashOf(std::span<const std::byte> _bytes)
  {
    Digest hash{};
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    const bool isOpen = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0;
    const bool isDone = isOpen && BCryptHash(algorithm, nullptr, 0, ForWindows(_bytes), static_cast<ULONG>(_bytes.size()), ForWindows(hash),
                                             static_cast<ULONG>(hash.size())) >= 0;
    if (isOpen)
    {
      BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    if (!isDone)
    {
      throw std::runtime_error("Windows made no hash.");
    }
    return hash;
  }

  std::string HexOf(std::span<const std::byte> _bytes)
  {
    std::string text;
    text.reserve(_bytes.size() * 2);
    for (const std::byte byte : _bytes)
    {
      text += std::format("{:02x}", std::to_integer<unsigned>(byte));
    }
    return text;
  }

  std::optional<std::vector<std::byte>> BytesOfHex(std::string_view _text)
  {
    constexpr int SIXTEEN = 16;
    if (_text.size() % 2 != 0)
    {
      return std::nullopt;
    }
    std::vector<std::byte> bytes;
    bytes.reserve(_text.size() / 2);
    for (const std::span<const char> letters(_text); bytes.size() < _text.size() / 2;)
    {
      const std::span<const char> pair = letters.subspan(bytes.size() * 2, 2);
      std::uint8_t value = 0;
      const char* end = pair.data() + pair.size();
      const auto [last, error] = std::from_chars(pair.data(), end, value, SIXTEEN);
      if (error != std::errc{} || last != end)
      {
        return std::nullopt;
      }
      bytes.push_back(static_cast<std::byte>(value));
    }
    return bytes;
  }

  std::optional<Digest> DigestOfHex(std::string_view _text)
  {
    const std::optional<std::vector<std::byte>> bytes = BytesOfHex(_text);
    Digest digest{};
    if (!bytes.has_value() || bytes->size() != digest.size())
    {
      return std::nullopt;
    }
    std::ranges::copy(*bytes, digest.begin());
    return digest;
  }

  std::vector<std::byte> HideForUser(std::span<const std::byte> _bytes)
  {
    DATA_BLOB open{.cbData = static_cast<DWORD>(_bytes.size()), .pbData = ForWindows(_bytes)};
    DATA_BLOB hidden{};
    if (CryptProtectData(&open, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &hidden) == FALSE)
    {
      throw std::runtime_error("Windows did not hide a secret.");
    }
    return Take(hidden);
  }

  std::optional<std::vector<std::byte>> ShowToUser(std::span<const std::byte> _hidden)
  {
    DATA_BLOB hidden{.cbData = static_cast<DWORD>(_hidden.size()), .pbData = ForWindows(_hidden)};
    DATA_BLOB open{};
    if (CryptUnprotectData(&hidden, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &open) == FALSE)
    {
      return std::nullopt;
    }
    return Take(open);
  }

} // namespace Neuron
