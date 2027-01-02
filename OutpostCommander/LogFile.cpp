#include "pch.h"

#include "LogFile.h"

#include "ServerProgram.h"
#include "UserFolders.h"

#include <shellapi.h>

#include <format>
#include <system_error>

LogFile::LogFile()
{
  for (const std::filesystem::path& directory : Neuron::UserFolders(Game::GAME_FOLDER))
  {
    std::error_code ignored; // What matters is whether the file opens.
    m_path = directory / L"fight-log.txt";
    std::filesystem::rename(m_path, directory / L"fight-log-previous.txt", ignored);
    std::ofstream(m_path, std::ios::out | std::ios::trunc).close();
    // A second game on this computer has the same file, and neither may write over the lines of the other.
    m_file.open(m_path, std::ios::out | std::ios::app);
    if (m_file.is_open())
    {
      const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
      m_file << std::format("Outpost:Commander fight log, {:%Y-%m-%d %H:%M:%S} UTC\n", now) << std::flush;
      return;
    }
  }
}

void LogFile::Write(std::span<const std::string> _lines)
{
  if (_lines.empty() || !m_file.is_open())
  {
    return;
  }
  for (const std::string& line : _lines)
  {
    m_file << line << '\n';
  }
  m_file.flush();
}

void LogFile::Show()
{
  if (m_file.is_open())
  {
    const std::wstring parameters = std::format(L"/select,\"{}\"", m_path.wstring());
    ShellExecuteW(nullptr, L"open", L"explorer.exe", parameters.c_str(), nullptr, SW_SHOWNORMAL);
  }
}
