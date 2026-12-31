#pragma once

#include <filesystem>
#include <fstream>
#include <span>
#include <string>

/// A text file in the folder Documents\OutpostCommander, where a player can find it. Windows hides what a packaged app writes to AppData.
/// The file of the time before is kept beside it.
class LogFile
{
public:
  /// Never throws for a file that cannot be written: the game goes on without a log.
  LogFile();

  /// Every line is on the disk at once, so it is there after a crash as well.
  void Write(std::span<const std::string> _lines);
  /// Opens the folder with the file selected.
  void Show();
  [[nodiscard]] bool IsOpen() const noexcept
  {
    return m_file.is_open();
  }

private:
  std::filesystem::path m_path;
  std::ofstream m_file;
};
