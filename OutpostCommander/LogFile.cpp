#include "pch.h"

#include "LogFile.h"

#include <shlobj.h>
#include <shellapi.h>

#include <format>
#include <system_error>

LogFile::LogFile()
{
  // Windows can protect the documents of the user against programs that it does not know. The public ones are the second choice.
  for (const KNOWNFOLDERID& folder : {FOLDERID_Documents, FOLDERID_PublicDocuments})
  {
    PWSTR documents = nullptr;
    const HRESULT result = SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &documents);
    const std::filesystem::path directory =
      SUCCEEDED(result) ? std::filesystem::path(documents) / L"OutpostCommander" : std::filesystem::path{};
    CoTaskMemFree(documents);
    if (directory.empty())
    {
      continue;
    }
    std::error_code ignored; // What matters is whether the file opens.
    std::filesystem::create_directories(directory, ignored);
    m_path = directory / L"fight-log.txt";
    std::filesystem::rename(m_path, directory / L"fight-log-previous.txt", ignored);
    m_file.open(m_path, std::ios::out | std::ios::trunc);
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
