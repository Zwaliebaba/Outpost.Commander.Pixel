#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Neuron
{

/// Pixels in memory, four bytes each in the order R, G, B, A, rows from top to bottom without padding.
struct Image
{
  std::uint32_t widthPixels = 0;
  std::uint32_t heightPixels = 0;
  std::vector<std::byte> bytes;
};

/// Decodes a PNG through the Windows Imaging Component. COM must be initialized on the calling thread.
[[nodiscard]] Image DecodePng(std::span<const std::byte> _file);

} // namespace Neuron
