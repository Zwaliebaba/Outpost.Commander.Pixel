#include "pch.h"

#include "GameFolders.h"

#include "BinaryFile.h"
#include "KeyRing.h"
#include "ServerProgram.h"
#include "UserFolders.h"

#include <system_error>

using namespace Neuron;

namespace
{

  bool IsOfOtherComputer(const std::filesystem::path& _folder)
  {
    try
    {
      std::error_code ignored;
      const std::filesystem::path path = _folder / L"servers.json";
      if (!std::filesystem::exists(path, ignored))
      {
        return false;
      }
      const std::vector<std::byte> bytes = ReadBinaryFile(path);
      return Game::KeyRing::IsFromElsewhere({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
    }
    catch (const std::runtime_error&)
    {
      return false; // Whoever needs the file says so.
    }
  }

  std::wstring ComputerName()
  {
    std::array<wchar_t, MAX_COMPUTERNAME_LENGTH + 1> name{};
    auto length = static_cast<DWORD>(name.size());
    return GetComputerNameW(name.data(), &length) != FALSE ? std::wstring(name.data(), length) : std::wstring(L"other");
  }

  std::vector<std::filesystem::path> FindFolders()
  {
    std::vector<std::filesystem::path> folders = UserFolders(Game::GAME_FOLDER);
    for (std::filesystem::path& folder : folders)
    {
      if (IsOfOtherComputer(folder))
      {
        std::error_code ignored; // What matters is whether a file can be written there.
        folder /= L"Computer-" + ComputerName();
        std::filesystem::create_directories(folder, ignored);
      }
    }
    return folders;
  }

} // namespace

const std::vector<std::filesystem::path>& GameFolders()
{
  static const std::vector<std::filesystem::path> g_folders = FindFolders(); // The same for every file, also when OneDrive is busy.
  return g_folders;
}
