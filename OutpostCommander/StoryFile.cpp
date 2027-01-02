#include "pch.h"

#include "StoryFile.h"

#include "StoryRecord.h"
#include "ServerProgram.h"
#include "UserFolders.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

using namespace Game;

StoryFile::StoryFile()
{
  constexpr const wchar_t* NAME = L"story.json";
  constexpr const wchar_t* BROKEN_NAME = L"story-broken.json";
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
    if (const std::optional<Story> story = ReadStoryText(text))
    {
      m_loaded = *story;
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
    const std::filesystem::path trial = folders[i] / L"story-trial.tmp";
    if (std::ofstream(trial).is_open())
    {
      std::error_code ignored;
      std::filesystem::remove(trial, ignored);
      m_path = folders[i] / NAME;
    }
  }
}

void StoryFile::Keep(const Story& _story)
{
  if (_story == m_written)
  {
    return;
  }
  m_written = _story; // Also when it fails, or it would try again in every frame.
  if (m_path.empty())
  {
    return;
  }
  // Beside the old one first. Whatever happens in between, one whole file is there.
  std::filesystem::path unfinished = m_path;
  unfinished += L".tmp";
  std::ofstream file(unfinished, std::ios::binary | std::ios::trunc);
  file << WriteStoryText(_story);
  file.close();
  std::error_code error;
  if (file)
  {
    std::filesystem::rename(unfinished, m_path, error);
  }
  DEBUG_WARNING(!file || error, "story.json could not be written: {}\n", error ? error.message() : "the disk may be full");
}

void StoryFile::PutAside() const
{
  if (m_path.empty() || m_written == Story{})
  {
    return;
  }
  std::error_code ignored;
  std::filesystem::copy_file(m_path, m_path.parent_path() / L"story-before.json", std::filesystem::copy_options::overwrite_existing,
                             ignored);
}
