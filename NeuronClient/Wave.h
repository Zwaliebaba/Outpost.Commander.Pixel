#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Neuron
{

  /// A sound in memory, without compression. A frame is one sample for every channel.
  struct Wave
  {
    std::uint32_t channelCount = 0;
    std::uint32_t framesPerSecond = 0;
    std::uint32_t bitsPerSample = 0;
    bool isFloat = false;
    std::vector<std::byte> bytes;

    [[nodiscard]] std::uint32_t FrameBytes() const noexcept
    {
      return channelCount * bitsPerSample / 8;
    }
    [[nodiscard]] std::uint32_t FrameCount() const noexcept
    {
      return static_cast<std::uint32_t>(bytes.size() / FrameBytes());
    }
  };

  /// Reads a .wav file with one or two channels, of 8, 16, 24 or 32 bits or of 32-bit floats. Throws std::runtime_error on anything else.
  [[nodiscard]] Wave ReadWave(std::span<const std::byte> _file);

} // namespace Neuron
