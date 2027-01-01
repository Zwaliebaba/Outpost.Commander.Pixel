#include "pch.h"

#include "CommanderFile.h"

#include "ServerProgram.h"
#include "UserFolders.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

using namespace Game;

CommanderFile::CommanderFile()
{
  constexpr const wchar_t* NAME = L"commander.json";
  constexpr const wchar_t* BROKEN_NAME = L"commander-broken.json";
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
    if (const std::optional<CommanderRecord> record = ReadCommanderText(text))
    {
      m_loaded = *record;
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

void CommanderFile::Keep(const CommanderRecord& _record)
{
  const Progress& now = _record.progress;
  const Progress& before = m_written.progress;
  const bool hasNewPoint = !std::ranges::equal(now.skills, before.skills, {}, &SkillProgress::points, &SkillProgress::points);
  if (hasNewPoint || now.level != before.level || now.experience != before.experience || _record.belongings != m_written.belongings)
  {
    Write(_record);
  }
}

void CommanderFile::Finish(const CommanderRecord& _record)
{
  if (_record != m_written)
  {
    Write(_record);
  }
}

void CommanderFile::Write(const CommanderRecord& _record)
{
  m_written = _record; // Also when it fails, or it would try again in every frame.
  if (m_path.empty())
  {
    return;
  }
  // Beside the old one first. Whatever happens in between, one whole file is there.
  std::filesystem::path unfinished = m_path;
  unfinished += L".tmp";
  std::ofstream file(unfinished, std::ios::binary | std::ios::trunc);
  file << WriteCommanderText(_record);
  file.close();
  std::error_code error;
  if (file)
  {
    std::filesystem::rename(unfinished, m_path, error);
  }
  DEBUG_WARNING(!file || error, "commander.json could not be written: {}\n", error ? error.message() : "the disk may be full");
}

void CommanderFile::PutAside() const
{
  if (m_path.empty() || m_written == CommanderRecord{})
  {
    return;
  }
  std::error_code ignored;
  std::filesystem::copy_file(m_path, m_path.parent_path() / L"commander-before.json", std::filesystem::copy_options::overwrite_existing,
                             ignored);
}
