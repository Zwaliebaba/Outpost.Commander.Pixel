#pragma once

#include <filesystem>
#include <string_view>
#include <vector>

namespace Neuron
{

  /// Where a program keeps what its user may want to find: a folder with this name in their documents. Windows can protect those against
  /// programs that it does not know, so the public documents are the second choice. The folders are made when they are not there, and may
  /// still refuse a file.
  [[nodiscard]] std::vector<std::filesystem::path> UserFolders(std::wstring_view _name);

} // namespace Neuron
