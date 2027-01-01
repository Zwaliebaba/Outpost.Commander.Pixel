#include "pch.h"

#include "RandomSequence.h"

namespace Neuron
{

  namespace
  {
    constexpr std::uint32_t NEXT_BITS = 24;
  } // namespace

  RandomSequence::RandomSequence(std::uint32_t _seed) noexcept
    : m_state(_seed)
  {
  }

  std::uint32_t RandomSequence::Next() noexcept
  {
    m_state = m_state * 1664525U + 1013904223U;
    return m_state >> (32U - NEXT_BITS);
  }

  std::uint32_t RandomSequence::Below(std::uint32_t _limit) noexcept
  {
    return static_cast<std::uint32_t>((std::uint64_t{Next()} * _limit) >> NEXT_BITS);
  }

  float RandomSequence::Between(float _low, float _high) noexcept
  {
    return _low + (_high - _low) * (static_cast<float>(Next()) / static_cast<float>(1U << NEXT_BITS));
  }

} // namespace Neuron
