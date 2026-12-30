#pragma once

#include <cstddef>
#include <filesystem>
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

/// Reads a DDS file with one uncompressed R8G8B8A8_UNORM texture and a DX10 header (ADR-003). Throws std::runtime_error on
/// anything else: block compression would smear pixel art, so it is refused rather than supported.
[[nodiscard]] Image ReadDds(std::span<const std::byte> _file);
[[nodiscard]] Image ReadDdsFile(const std::filesystem::path& _filePath);

} // namespace Neuron
