#include "pch.h"

#include "NeuronCore.h"

#include <objbase.h>
#include <shlobj.h>

#include "UserFolders.h"

#include <system_error>

namespace Neuron
{

  std::vector<std::filesystem::path> UserFolders(std::wstring_view _name)
  {
    std::vector<std::filesystem::path> folders;
    for (const KNOWNFOLDERID& folder : {FOLDERID_Documents, FOLDERID_PublicDocuments})
    {
      PWSTR documents = nullptr;
      if (SUCCEEDED(SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &documents)))
      {
        std::error_code ignored;
        folders.push_back(std::filesystem::path(documents) / _name);
        std::filesystem::create_directories(folders.back(), ignored);
      }
      CoTaskMemFree(documents);
    }
    return folders;
  }

} // namespace Neuron
