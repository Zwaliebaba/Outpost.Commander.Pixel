#include "pch.h"

#include "NeuronCore.h"

#include "Debug.h"

#include <stdexcept>

namespace Neuron
{

  namespace
  {
    std::string Utf8Of(const std::wstring& _text)
    {
      const int length = static_cast<int>(_text.size());
      std::string bytes(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, _text.data(), length, nullptr, 0, nullptr, nullptr)), ' ');
      WideCharToMultiByte(CP_UTF8, 0, _text.data(), length, bytes.data(), static_cast<int>(bytes.size()), nullptr, nullptr);
      return bytes;
    }
  } // namespace

  void WriteDebugOutput(const std::string& _text) noexcept
  {
    OutputDebugStringA(_text.c_str());
  }

  void WriteDebugOutput(const std::wstring& _text) noexcept
  {
    OutputDebugStringW(_text.c_str());
  }

  void StopWith(const std::string& _text)
  {
    OutputDebugStringA(_text.c_str());
    OutputDebugStringA("\n");
    // Without a debugger a breakpoint ends the program on the spot, and nobody would read the text.
    if (IsDebuggerPresent() != FALSE)
    {
      __debugbreak();
    }
    throw std::runtime_error(_text);
  }

  void StopWith(const std::wstring& _text)
  {
    StopWith(Utf8Of(_text));
  }

  void StopAtAssert(const char* _expression, const char* _file, int _line, const std::string& _text)
  {
    const std::string place =
      std::format("{} line {}: {} does not hold", std::filesystem::path(_file).filename().string(), _line, _expression);
    StopWith(_text.empty() ? place + "." : std::format("{}. {}", place, _text));
  }

  void StopAtAssert(const char* _expression, const char* _file, int _line, const std::wstring& _text)
  {
    StopAtAssert(_expression, _file, _line, Utf8Of(_text));
  }

} // namespace Neuron
