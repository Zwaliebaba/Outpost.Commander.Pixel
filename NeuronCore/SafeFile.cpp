#include "pch.h"

#include "NeuronCore.h"

#include "SafeFile.h"

#include <span>

namespace Neuron
{

  namespace
  {

    /// Returns only when the disk has it.
    bool WriteToDisk(const std::filesystem::path& _filePath, std::string_view _text) noexcept
    {
      const HANDLE file = CreateFileW(_filePath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (file == INVALID_HANDLE_VALUE)
      {
        return false;
      }
      const std::span<const char> letters(_text);
      DWORD writtenBytes = 0;
      const bool isWritten = WriteFile(file, letters.data(), static_cast<DWORD>(letters.size()), &writtenBytes, nullptr) != FALSE &&
                             writtenBytes == letters.size() && FlushFileBuffers(file) != FALSE;
      CloseHandle(file);
      return isWritten;
    }

  } // namespace

  bool WriteSafely(const std::filesystem::path& _filePath, std::string_view _text) noexcept
  {
    try
    {
      std::filesystem::path unfinished = _filePath;
      unfinished += L".tmp";
      return WriteToDisk(unfinished, _text) &&
             MoveFileExW(unfinished.c_str(), _filePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    }
    catch (const std::exception&)
    {
      return false; // No memory for the name.
    }
  }

} // namespace Neuron
