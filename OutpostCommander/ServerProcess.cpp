#include "pch.h"

#include "ServerProcess.h"

#include "ServerProgram.h"

#include <array>
#include <vector>

using namespace Game;
using namespace winrt;

namespace
{

  /// The two ends of a pipe.
  struct Pipe
  {
    file_handle ours;
    file_handle theirs;
  };

  /// Only their end can go along to another program. If ours did, the pipe would never end.
  Pipe MakePipe(bool _isRead)
  {
    SECURITY_ATTRIBUTES inherited{.nLength = sizeof(SECURITY_ATTRIBUTES), .lpSecurityDescriptor = nullptr, .bInheritHandle = TRUE};
    Pipe pipe;
    file_handle& readEnd = _isRead ? pipe.ours : pipe.theirs;
    file_handle& writeEnd = _isRead ? pipe.theirs : pipe.ours;
    check_bool(CreatePipe(readEnd.put(), writeEnd.put(), &inherited, 0));
    check_bool(SetHandleInformation(pipe.ours.get(), HANDLE_FLAG_INHERIT, 0));
    return pipe;
  }

  /// Says that a new program gets these handles and no others. They must stay where they are until it has started.
  class HandleList
  {
  public:
    explicit HandleList(std::array<HANDLE, 2>& _handles)
    {
      SIZE_T sizeBytes = 0;
      InitializeProcThreadAttributeList(nullptr, 1, 0, &sizeBytes); // Only tells the size.
      m_bytes.resize(sizeBytes);
      check_bool(InitializeProcThreadAttributeList(Get(), 1, 0, &sizeBytes));
      check_bool(UpdateProcThreadAttribute(Get(), 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, static_cast<void*>(_handles.data()),
                                           _handles.size() * sizeof(HANDLE), nullptr, nullptr));
    }
    ~HandleList()
    {
      DeleteProcThreadAttributeList(Get());
    }
    HandleList(const HandleList&) = delete;
    HandleList& operator=(const HandleList&) = delete;
    HandleList(HandleList&&) = delete;
    HandleList& operator=(HandleList&&) = delete;

    [[nodiscard]] LPPROC_THREAD_ATTRIBUTE_LIST Get() noexcept
    {
      return reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(m_bytes.data());
    }

  private:
    std::vector<std::byte> m_bytes;
  };

} // namespace

ServerProcess::ServerProcess(const std::filesystem::path& _program)
{
  try
  {
    Start(_program);
  }
  catch (const hresult_error& error)
  {
    m_lastWords = std::format("{} did not start: {}", _program.filename().string(), to_string(error.message()));
    m_state = State::Failed;
  }
}

void ServerProcess::Start(const std::filesystem::path& _program)
{
  Pipe input = MakePipe(false);
  Pipe output = MakePipe(true);
  std::array<HANDLE, 2> theirs{input.theirs.get(), output.theirs.get()};
  HandleList handles(theirs);
  STARTUPINFOEXW startup{};
  startup.StartupInfo.cb = sizeof(startup);
  startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  startup.StartupInfo.hStdInput = input.theirs.get();
  startup.StartupInfo.hStdOutput = output.theirs.get();
  startup.StartupInfo.hStdError = output.theirs.get();
  startup.lpAttributeList = handles.Get();
  std::wstring command = std::format(L"\"{}\" {}", _program.wstring(), to_hstring(FOR_GAME_OPTION));
  PROCESS_INFORMATION process{};
  check_bool(CreateProcessW(_program.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                            nullptr, nullptr, &startup.StartupInfo, &process));
  const handle mainThread(process.hThread); // Only to close it.
  m_process.attach(process.hProcess);
  m_input = std::move(input.ours);
  m_output = std::move(output.ours);
}

ServerProcess::~ServerProcess()
{
  constexpr DWORD LONGEST_GOODBYE_MILLISECONDS = 5000;
  m_input.close();
  if (m_process && WaitForSingleObject(m_process.get(), LONGEST_GOODBYE_MILLISECONDS) != WAIT_OBJECT_0)
  {
    Neuron::DebugTrace("Server: it did not stop, and is ended.\n");
    TerminateProcess(m_process.get(), 1);
  }
}

ServerProcess::State ServerProcess::Look()
{
  if (!m_process || m_state == State::RunsAlready || m_state == State::Failed)
  {
    return m_state;
  }
  const bool hasEnded = WaitForSingleObject(m_process.get(), 0) == WAIT_OBJECT_0; // Before its last words are heard, or some are missed.
  Hear();
  if (hasEnded)
  {
    m_lastWords = m_unfinished.empty() ? m_lastWords : std::exchange(m_unfinished, {}); // An error ends without a new line.
    DWORD code = 0;
    GetExitCodeProcess(m_process.get(), &code);
    m_state = code == static_cast<DWORD>(SERVER_RUNS_ALREADY) ? State::RunsAlready : State::Failed;
  }
  return m_state;
}

void ServerProcess::Hear()
{
  DWORD waitingBytes = 0;
  while (PeekNamedPipe(m_output.get(), nullptr, 0, nullptr, &waitingBytes, nullptr) != FALSE && waitingBytes > 0)
  {
    std::array<char, 512> letters{};
    DWORD readBytes = 0;
    if (ReadFile(m_output.get(), letters.data(), static_cast<DWORD>(letters.size()), &readBytes, nullptr) == FALSE)
    {
      return;
    }
    for (const char letter : std::span(letters).first(readBytes))
    {
      if (letter != '\n')
      {
        if (letter != '\r')
        {
          m_unfinished += letter;
        }
        continue;
      }
      m_state = m_unfinished == SERVER_READY ? State::Ready : m_state;
      m_lastWords = std::exchange(m_unfinished, {});
      Neuron::DebugTrace("Server: {}\n", std::string_view(m_lastWords));
    }
  }
}
