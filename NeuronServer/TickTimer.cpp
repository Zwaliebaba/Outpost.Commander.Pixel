#include "pch.h"

#include "NeuronCore.h"

#include "TickTimer.h"

#include <algorithm>
#include <stdexcept>

namespace Neuron
{

  struct TickTimer::State
  {
    HANDLE timer = nullptr;
  };

  TickTimer::TickTimer(std::uint32_t _ticksPerSecond)
    : m_state(std::make_unique<State>()),
      m_period(std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / _ticksPerSecond))),
      m_due(Clock::now())
  {
    // An ordinary timer of Windows wakes up to 16 milliseconds late, which is two whole ticks.
    m_state->timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (m_state->timer == nullptr)
    {
      throw std::runtime_error("Windows gave no timer.");
    }
  }

  TickTimer::~TickTimer()
  {
    CloseHandle(m_state->timer);
  }

  float TickTimer::WaitForNext()
  {
    constexpr Clock::duration LONGEST_DEBT = std::chrono::milliseconds(100);
    m_due += m_period;
    const Clock::time_point now = Clock::now();
    if (now >= m_due)
    {
      const float lateSeconds = std::chrono::duration<float>(now - m_due).count();
      m_due = std::max(m_due, now - LONGEST_DEBT);
      return lateSeconds;
    }
    using HundredNanoseconds = std::chrono::duration<std::int64_t, std::ratio<1, 10'000'000>>;
    LARGE_INTEGER due{};
    due.QuadPart = -std::chrono::duration_cast<HundredNanoseconds>(m_due - now).count(); // Below zero: from now on.
    if (SetWaitableTimer(m_state->timer, &due, 0, nullptr, nullptr, FALSE) != FALSE)
    {
      WaitForSingleObject(m_state->timer, INFINITE);
    }
    return 0.0F;
  }

} // namespace Neuron
