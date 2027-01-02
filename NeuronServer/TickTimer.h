#pragma once

#include <chrono>
#include <cstdint>
#include <memory>

namespace Neuron
{

  /// Wakes a program that has no screen once for every tick.
  class TickTimer
  {
  public:
    /// Throws when Windows gives no timer.
    explicit TickTimer(std::uint32_t _ticksPerSecond);
    ~TickTimer();
    TickTimer(const TickTimer&) = delete;
    TickTimer& operator=(const TickTimer&) = delete;
    TickTimer(TickTimer&&) = delete;
    TickTimer& operator=(TickTimer&&) = delete;

    /// Waits until the next tick is due. Returns how many seconds the last one ran into it: zero when it was done in time. After a hitch the
    /// game slows down instead of leaping ahead.
    float WaitForNext();

  private:
    using Clock = std::chrono::steady_clock;

    struct State;
    std::unique_ptr<State> m_state;
    Clock::duration m_period;
    Clock::time_point m_due;
  };

} // namespace Neuron
