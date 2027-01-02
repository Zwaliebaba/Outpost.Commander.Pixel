#pragma once

#include "Debug.h"

#include <exception>
#include <filesystem>
#include <string_view>

namespace GameLogicTests
{

  /// An empty folder for one test, which is gone after it. Each test needs a name of its own.
  class TestFolder
  {
  public:
    explicit TestFolder(std::string_view _name)
      : m_path(std::filesystem::temp_directory_path() / "OutpostCommanderTests" / _name)
    {
      std::filesystem::remove_all(m_path);
      std::filesystem::create_directories(m_path);
    }
    ~TestFolder()
    {
      try
      {
        std::filesystem::remove_all(m_path);
      }
      catch (const std::exception& error)
      {
        Neuron::DebugTrace("A test folder stays: {}\n", error.what());
      }
    }
    TestFolder(const TestFolder&) = delete;
    TestFolder& operator=(const TestFolder&) = delete;
    TestFolder(TestFolder&&) = delete;
    TestFolder& operator=(TestFolder&&) = delete;

    [[nodiscard]] const std::filesystem::path& Path() const noexcept
    {
      return m_path;
    }

  private:
    std::filesystem::path m_path;
  };

} // namespace GameLogicTests
