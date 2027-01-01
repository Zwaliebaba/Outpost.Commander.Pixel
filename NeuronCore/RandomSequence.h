#pragma once

#include <cstdint>

namespace Neuron
{

  /// A small generator that gives the same numbers for the same seed, on the client and on the server.
  class RandomSequence
  {
  public:
    explicit RandomSequence(std::uint32_t _seed) noexcept;

    /// The next number, from zero up to but not including _limit.
    [[nodiscard]] std::uint32_t Below(std::uint32_t _limit) noexcept;
    /// The next number, from _low up to but not including _high.
    [[nodiscard]] float Between(float _low, float _high) noexcept;

  private:
    /// 24 random bits: the lower ones of this generator repeat too soon, and a float holds no more than 24.
    [[nodiscard]] std::uint32_t Next() noexcept;

    std::uint32_t m_state;
  };

} // namespace Neuron
