#include "pch.h"

#include "CommanderFile.h"

#include "ProgressText.h"
#include "UserFolders.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

CommanderFile::CommanderFile()
{
  constexpr const wchar_t* NAME = L"commander.json";
  constexpr const wchar_t* BROKEN_NAME = L"commander-broken.json";
  const std::vector<std::filesystem::path> folders = UserFolders();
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
    if (const std::optional<Game::Progress> progress = Game::ReadProgressText(text))
    {
      m_loaded = *progress;
    }
    else
    {
      std::error_code ignored;
      std::filesystem::rename(m_path, folder / BROKEN_NAME, ignored);
      m_isStartingOver = true;
    }
    break;
  }
  m_written = m_loaded;
  for (std::size_t i = 0; m_path.empty() && i < folders.size(); ++i)
  {
    // The first one that takes a file.
    const std::filesystem::path trial = folders[i] / L"commander-trial.tmp";
    if (std::ofstream(trial).is_open())
    {
      std::error_code ignored;
      std::filesystem::remove(trial, ignored);
      m_path = folders[i] / NAME;
    }
  }
}

void CommanderFile::Keep(const Game::Progress& _progress)
{
  const bool hasNewPoint =
    !std::ranges::equal(_progress.skills, m_written.skills, {}, &Game::SkillProgress::points, &Game::SkillProgress::points);
  if (hasNewPoint || _progress.level != m_written.level || _progress.experience != m_written.experience)
  {
    Write(_progress);
  }
}

void CommanderFile::Finish(const Game::Progress& _progress)
{
  if (_progress != m_written)
  {
    Write(_progress);
  }
}

void CommanderFile::Write(const Game::Progress& _progress)
{
  m_written = _progress; // Also when it fails, or it would try again in every frame.
  if (m_path.empty())
  {
    return;
  }
  // Beside the old one first. Whatever happens in between, one whole file is there.
  std::filesystem::path unfinished = m_path;
  unfinished += L".tmp";
  std::ofstream file(unfinished, std::ios::binary | std::ios::trunc);
  file << Game::WriteProgressText(_progress);
  file.close();
  if (file)
  {
    std::error_code ignored;
    std::filesystem::rename(unfinished, m_path, ignored);
  }
}
