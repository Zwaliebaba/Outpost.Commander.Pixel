#pragma once

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <span>
#include <type_traits>
#include <vector>

namespace Neuron
{

  template <typename T>
  concept Scalar = std::is_arithmetic_v<T> || std::is_enum_v<T>;

  /// Writes numbers one after the other, without the gaps that a structure in memory has.
  class ByteWriter
  {
  public:
    static_assert(std::endian::native == std::endian::little, "Every computer that plays this game writes the low byte first.");

    template <Scalar T> void Write(T _value)
    {
      const auto bytes = std::bit_cast<std::array<std::byte, sizeof(T)>>(_value);
      m_bytes.insert(m_bytes.end(), bytes.begin(), bytes.end());
    }
    [[nodiscard]] std::span<const std::byte> Bytes() const noexcept
    {
      return m_bytes;
    }

  private:
    std::vector<std::byte> m_bytes;
  };

  /// Reads what a ByteWriter wrote. The bytes come from another computer, so nothing about them is trusted: past the end, and for a
  /// number that is none, it gives zero and says afterwards that the message is broken.
  class ByteReader
  {
  public:
    explicit ByteReader(std::span<const std::byte> _bytes) noexcept
      : m_bytes(_bytes)
    {
    }

    template <Scalar T> [[nodiscard]] T Read() noexcept
    {
      std::array<std::byte, sizeof(T)> bytes{};
      if (m_bytes.size() < sizeof(T))
      {
        m_isBroken = true;
        m_bytes = {};
        return T{};
      }
      for (std::size_t i = 0; i < sizeof(T); ++i)
      {
        bytes[i] = m_bytes[i];
      }
      m_bytes = m_bytes.subspan(sizeof(T));
      if constexpr (std::is_same_v<T, bool>)
      {
        return bytes[0] != std::byte{0}; // Any other bit pattern is no valid bool.
      }
      else
      {
        const T value = std::bit_cast<T>(bytes);
        if constexpr (std::is_floating_point_v<T>)
        {
          if (!std::isfinite(value))
          {
            m_isBroken = true;
            return T{};
          }
        }
        return value;
      }
    }
    /// An enumerator, up to and including the last one that exists.
    template <typename T>
      requires std::is_enum_v<T>
    [[nodiscard]] T ReadUpTo(T _last) noexcept
    {
      const auto value = Read<std::underlying_type_t<T>>();
      if (value > static_cast<std::underlying_type_t<T>>(_last))
      {
        m_isBroken = true;
        return T{};
      }
      return static_cast<T>(value);
    }
    void MarkBroken() noexcept
    {
      m_isBroken = true;
    }
    /// True when everything that was read was there, and nothing is left.
    [[nodiscard]] bool IsComplete() const noexcept
    {
      return !m_isBroken && m_bytes.empty();
    }
    [[nodiscard]] bool IsBroken() const noexcept
    {
      return m_isBroken;
    }

  private:
    std::span<const std::byte> m_bytes;
    bool m_isBroken = false;
  };

} // namespace Neuron
