#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace Neuron
{

  /// Everything in a file. Throws std::runtime_error naming the file when it cannot be read.
  [[nodiscard]] std::vector<std::byte> ReadBinaryFile(const std::filesystem::path& _filePath);

  /// The name of a file without its directory, as UTF-8, for messages.
  [[nodiscard]] std::string FileNameOf(const std::filesystem::path& _filePath);

} // namespace Neuron
