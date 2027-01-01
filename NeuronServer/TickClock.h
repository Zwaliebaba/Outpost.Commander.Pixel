#pragma once

#include <cstdint>

namespace Neuron
{

  /// Turns passing time into whole simulation steps. The simulation never sees any other time than its ticks.
  class TickClock
  {
  public:
    explicit TickClock(std::uint32_t _ticksPerSecond) noexcept;

    /// Adds the time that passed and returns how many ticks are due. After a hitch the game slows down instead of leaping ahead.
    [[nodiscard]] std::uint32_t Advance(float _seconds) noexcept;

  private:
    float m_secondsPerTick;
    float m_unplayedSeconds = 0.0F;
  };

} // namespace Neuron
