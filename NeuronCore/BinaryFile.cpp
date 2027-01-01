#include "pch.h"

#include "BinaryFile.h"

#include <format>
#include <fstream>
#include <stdexcept>

namespace Neuron
{

  std::vector<std::byte> ReadBinaryFile(const std::filesystem::path& _filePath)
  {
    std::ifstream file(_filePath, std::ios::binary | std::ios::ate);
    const std::streamoff sizeBytes = file ? static_cast<std::streamoff>(file.tellg()) : -1;
    if (sizeBytes < 0)
    {
      throw std::runtime_error(std::format("Unable to open {}.", FileNameOf(_filePath)));
    }
    std::vector<std::byte> bytes(static_cast<std::size_t>(sizeBytes));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), sizeBytes))
    {
      throw std::runtime_error(std::format("Unable to read {}.", FileNameOf(_filePath)));
    }
    return bytes;
  }

  std::string FileNameOf(const std::filesystem::path& _filePath)
  {
    const std::u8string name = _filePath.filename().u8string();
    return {name.begin(), name.end()};
  }

} // namespace Neuron
