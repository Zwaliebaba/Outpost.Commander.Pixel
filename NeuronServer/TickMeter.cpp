#include "pch.h"

#include "TickMeter.h"

#include <algorithm>

namespace Neuron
{

  namespace
  {
    constexpr float MILLISECONDS_PER_SECOND = 1000.0F;
  } // namespace

  void TickMeter::Add(float _workSeconds, float _lateSeconds) noexcept
  {
    ++m_tickCount;
    m_lateCount += _lateSeconds > 0.0F ? 1U : 0U;
    m_workSeconds += _workSeconds;
    m_worstSeconds = std::max(m_worstSeconds, _workSeconds);
  }

  float TickMeter::OnTimePercent() const noexcept
  {
    constexpr float WHOLE = 100.0F;
    return m_tickCount == 0 ? WHOLE : WHOLE * static_cast<float>(m_tickCount - m_lateCount) / static_cast<float>(m_tickCount);
  }

  float TickMeter::AverageMilliseconds() const noexcept
  {
    return m_tickCount == 0 ? 0.0F : static_cast<float>(m_workSeconds / m_tickCount) * MILLISECONDS_PER_SECOND;
  }

  float TickMeter::WorstMilliseconds() const noexcept
  {
    return m_worstSeconds * MILLISECONDS_PER_SECOND;
  }

} // namespace Neuron
