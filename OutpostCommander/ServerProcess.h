#pragma once

#include <winrt/base.h>

#include <cstdint>
#include <filesystem>
#include <string>

/// The server program of this game. It runs as long as this object is there, without a window of its own.
class ServerProcess
{
public:
  enum class State : std::uint8_t
  {
    Starting,
    Ready,
    RunsAlready, // This computer has one that somebody else started. This one has ended, and the game can join the other.
    Failed
  };

  /// Starts it and returns at once. Never throws when that is impossible: then it has failed.
  explicit ServerProcess(const std::filesystem::path& _program);
  /// Asks it to stop, and waits until it has.
  ~ServerProcess();
  ServerProcess(const ServerProcess&) = delete;
  ServerProcess& operator=(const ServerProcess&) = delete;
  ServerProcess(ServerProcess&&) = delete;
  ServerProcess& operator=(ServerProcess&&) = delete;

  /// How it is now. Call it regularly, because it also takes in what the server writes, and a server that nobody listens to would wait.
  State Look();
  /// What it said last. That is why, when it has failed.
  [[nodiscard]] const std::string& LastWords() const noexcept
  {
    return m_lastWords;
  }

private:
  void Start(const std::filesystem::path& _program);
  void Hear();

  winrt::handle m_process;
  winrt::file_handle m_input; // Its end is the sign to stop. Nothing is written to it.
  winrt::file_handle m_output;
  std::string m_unfinished; // A line that is not whole yet.
  std::string m_lastWords;
  State m_state = State::Starting;
};
