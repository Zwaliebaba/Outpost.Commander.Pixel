#pragma once

#include <filesystem>
#include <string_view>

namespace Neuron
{

  /// Replaces a file, or makes it. Whatever happens in between, also when the power fails, either the old one or the new one is there as a
  /// whole. Returns false when it did not work, and then the old one is still there.
  [[nodiscard]] bool WriteSafely(const std::filesystem::path& _filePath, std::string_view _text) noexcept;

} // namespace Neuron
