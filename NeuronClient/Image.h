#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Neuron
{

  /// Pixels in memory, four bytes each, rows from top to bottom without padding. Several pictures of one size follow each other.
  struct Image
  {
    std::uint32_t widthPixels = 0;
    std::uint32_t heightPixels = 0;
    std::uint32_t sliceCount = 1;
    std::vector<std::byte> bytes;
  };

  /// Reads a DDS file with an uncompressed R8G8B8A8_UNORM texture or an array of them, and a DX10 header (ADR-008). Throws
  /// std::runtime_error on anything else: block compression would smear pixel art, so it is refused rather than supported.
  [[nodiscard]] Image ReadDds(std::span<const std::byte> _file);

} // namespace Neuron
