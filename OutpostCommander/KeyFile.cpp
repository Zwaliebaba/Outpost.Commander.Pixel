#include "pch.h"

#include "KeyFile.h"

#include "BinaryFile.h"
#include "SafeFile.h"
#include "ServerProgram.h"
#include "UserFolders.h"

#include <optional>
#include <system_error>

using namespace Neuron;
using namespace Game;

KeyFile::KeyFile()
{
  for (bool isTaken = true; isTaken;)
  {
    ++m_gameNumber;
    const HANDLE mutex = CreateMutexW(nullptr, FALSE, std::format(L"Local\\OutpostCommander-game-{}", m_gameNumber).c_str());
    isTaken = mutex != nullptr && GetLastError() == ERROR_ALREADY_EXISTS;
    m_gameMutex.attach(mutex);
  }

  constexpr const wchar_t* NAME = L"servers.json";
  constexpr const wchar_t* BROKEN_NAME = L"servers-broken.json";
  std::error_code ignored;
  const std::vector<std::filesystem::path> folders = UserFolders(GAME_FOLDER);
  const auto folder = std::ranges::find_if(folders, [&](const auto& _folder) { return std::filesystem::exists(_folder / NAME, ignored); });
  if (folder != folders.end())
  {
    m_path = *folder / NAME;
    const std::vector<std::byte> bytes = ReadBinaryFile(m_path);
    if (std::optional<KeyRing> ring = KeyRing::ReadText({reinterpret_cast<const char*>(bytes.data()), bytes.size()}))
    {
      m_ring = std::move(*ring);
      return;
    }
    std::filesystem::rename(m_path, *folder / BROKEN_NAME, ignored);
    return;
  }
  for (const std::filesystem::path& candidate : folders)
  {
    // The first one that takes a file.
    if (WriteSafely(candidate / NAME, m_ring.WriteText()))
    {
      m_path = candidate / NAME;
      return;
    }
  }
}

Digest KeyFile::KeyFor(const Digest& _mark, std::string_view _address)
{
  const KeyRing before = m_ring;
  const Digest key = m_ring.KeyFor(_mark, _address);
  if (m_ring != before)
  {
    [[maybe_unused]] const bool isWritten = !m_path.empty() && WriteSafely(m_path, m_ring.WriteText());
    DEBUG_WARNING(!isWritten, "servers.json could not be written.\n");
  }
  if (IsFirstGame())
  {
    return key;
  }
  const std::string other = std::format("{} {}", HexOf(key), m_gameNumber);
  return HashOf(std::as_bytes(std::span(other)));
}
