#include "pch.h"

#include "TickClock.h"

#include "Debug.h"

#include <algorithm>

namespace Neuron
{

  namespace
  {
    constexpr float LONGEST_ADVANCE_SECONDS = 0.1F;
  } // namespace

  TickClock::TickClock(std::uint32_t _ticksPerSecond) noexcept
    : m_secondsPerTick(1.0F / static_cast<float>(_ticksPerSecond))
  {
    DEBUG_ASSERT(_ticksPerSecond > 0);
  }

  std::uint32_t TickClock::Advance(float _seconds) noexcept
  {
    m_unplayedSeconds += std::clamp(_seconds, 0.0F, LONGEST_ADVANCE_SECONDS);
    std::uint32_t ticks = 0;
    while (m_unplayedSeconds >= m_secondsPerTick)
    {
      m_unplayedSeconds -= m_secondsPerTick;
      ++ticks;
    }
    return ticks;
  }

} // namespace Neuron
