#pragma once

#include "Image.h"

#include <filesystem>

namespace Neuron
{

  /// Reads a DDS file from disk using the format constraints of ReadDds.
  [[nodiscard]] Image ReadDdsFile(const std::filesystem::path& _filePath);

} // namespace Neuron
