#include "pch.h"

#include "UserFolders.h"

#include <shlobj.h>

#include <system_error>

std::vector<std::filesystem::path> UserFolders()
{
  std::vector<std::filesystem::path> folders;
  for (const KNOWNFOLDERID& folder : {FOLDERID_Documents, FOLDERID_PublicDocuments})
  {
    PWSTR documents = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &documents)))
    {
      std::error_code ignored;
      folders.push_back(std::filesystem::path(documents) / L"OutpostCommander");
      std::filesystem::create_directories(folders.back(), ignored);
    }
    CoTaskMemFree(documents);
  }
  return folders;
}
