#pragma once

#include <cstdint>

namespace Neuron
{

  /// How well a server keeps up with its ticks.
  class TickMeter
  {
  public:
    /// One tick: how long it took, and how far it ran into the next one.
    void Add(float _workSeconds, float _lateSeconds) noexcept;

    [[nodiscard]] std::uint32_t TickCount() const noexcept
    {
      return m_tickCount;
    }
    /// Of a hundred ticks. A server that has played none is on time.
    [[nodiscard]] float OnTimePercent() const noexcept;
    [[nodiscard]] float AverageMilliseconds() const noexcept;
    [[nodiscard]] float WorstMilliseconds() const noexcept;

  private:
    std::uint32_t m_tickCount = 0;
    std::uint32_t m_lateCount = 0;
    double m_workSeconds = 0.0;
    float m_worstSeconds = 0.0F;
  };

} // namespace Neuron
