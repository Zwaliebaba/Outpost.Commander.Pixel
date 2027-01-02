#include "pch.h"

#include "MapFile.h"

#include "ServerProgram.h"
#include "UserFolders.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

using namespace Game;

MapFile::MapFile()
{
  constexpr const wchar_t* NAME = L"map.json";
  constexpr const wchar_t* BROKEN_NAME = L"map-broken.json";
  const std::vector<std::filesystem::path> folders = Neuron::UserFolders(GAME_FOLDER);
  for (const std::filesystem::path& folder : folders)
  {
    std::ifstream file(folder / NAME, std::ios::binary);
    if (!file.is_open())
    {
      continue;
    }
    const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    file.close();
    m_path = folder / NAME;
    if (const std::optional<ExploredRegion> explored = ExploredRegion::FromText(text))
    {
      m_loaded = *explored;
    }
    else
    {
      std::error_code ignored;
      std::filesystem::rename(m_path, folder / BROKEN_NAME, ignored);
    }
    break;
  }
  m_written = m_loaded;
  for (std::size_t i = 0; m_path.empty() && i < folders.size(); ++i)
  {
    // The first one that takes a file.
    const std::filesystem::path trial = folders[i] / L"map-trial.tmp";
    if (std::ofstream(trial).is_open())
    {
      std::error_code ignored;
      std::filesystem::remove(trial, ignored);
      m_path = folders[i] / NAME;
    }
  }
}

void MapFile::Keep(const ExploredRegion& _explored, float _frameSeconds)
{
  constexpr float PAUSE_SECONDS = 10.0F;
  m_sinceWrittenSeconds += _frameSeconds;
  if (m_sinceWrittenSeconds >= PAUSE_SECONDS)
  {
    Finish(_explored);
  }
}

void MapFile::Finish(const ExploredRegion& _explored)
{
  m_sinceWrittenSeconds = 0.0F;
  if (_explored == m_written)
  {
    return;
  }
  m_written = _explored; // Also when it fails, or it would try again in every frame.
  if (m_path.empty())
  {
    return;
  }
  // Beside the old one first. Whatever happens in between, one whole file is there.
  std::filesystem::path unfinished = m_path;
  unfinished += L".tmp";
  std::ofstream file(unfinished, std::ios::binary | std::ios::trunc);
  file << _explored.ToText();
  file.close();
  std::error_code error;
  if (file)
  {
    std::filesystem::rename(unfinished, m_path, error);
  }
  DEBUG_WARNING(!file || error, "map.json could not be written: {}\n", error ? error.message() : "the disk may be full");
}

void MapFile::PutAside() const
{
  if (m_path.empty() || m_written == ExploredRegion{})
  {
    return;
  }
  std::error_code ignored;
  std::filesystem::copy_file(m_path, m_path.parent_path() / L"map-before.json", std::filesystem::copy_options::overwrite_existing, ignored);
}
