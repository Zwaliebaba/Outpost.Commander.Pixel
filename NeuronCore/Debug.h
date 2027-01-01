#pragma once

#include <format>
#include <string>
#include <string_view>
#include <utility>

// What goes wrong in our own code, and how it is found. ADR-026 says which one to use when.

#ifdef _DEBUG
#   include <crtdbg.h>
#   define NEW new (_NORMAL_BLOCK, __FILE__, __LINE__)
#else
#   define NEW new
#endif

namespace Neuron
{
  /// Sends the text to the output window of the debugger.
  void WriteDebugOutput(const std::string& _text) noexcept;
  void WriteDebugOutput(const std::wstring& _text) noexcept;

  /// Writes the text to the debugger, stops there when one is attached, and throws it as a std::runtime_error.
  [[noreturn]] void StopWith(const std::string& _text);
  [[noreturn]] void StopWith(const std::wstring& _text);

  /// Stops with the expression that did not hold, its place, and the text when there is one.
  [[noreturn]] void StopAtAssert(const char* _expression, const char* _file, int _line, const std::string& _text = {});
  [[noreturn]] void StopAtAssert(const char* _expression, const char* _file, int _line, const std::wstring& _text);

  /// Only in Debug. The text ends with \n, or the next one continues on its line. Release writes nothing, but still computes the arguments.
  /// Never throws, so it can stand in a catch block and in a destructor.
  template <class... Types> void DebugTrace([[maybe_unused]] std::format_string<Types...> _fmt, [[maybe_unused]] Types&&... _args) noexcept
  {
#ifdef _DEBUG
    try
    {
      WriteDebugOutput(std::format(_fmt, std::forward<Types>(_args)...));
    }
    catch (...)
    {
      WriteDebugOutput(std::string{});
    }
#endif
  }

  template <class... Types> void DebugTrace([[maybe_unused]] std::wformat_string<Types...> _fmt, [[maybe_unused]] Types&&... _args) noexcept
  {
#ifdef _DEBUG
    try
    {
      WriteDebugOutput(std::format(_fmt, std::forward<Types>(_args)...));
    }
    catch (...)
    {
      WriteDebugOutput(std::string{});
    }
#endif
  }

  /// The program cannot go on. Also in Release.
  template <class... Types> [[noreturn]] void Fatal(std::format_string<Types...> _fmt, Types&&... _args)
  {
    StopWith(std::format(_fmt, std::forward<Types>(_args)...));
  }

  template <class... Types> [[noreturn]] void Fatal(std::wformat_string<Types...> _fmt, Types&&... _args)
  {
    StopWith(std::format(_fmt, std::forward<Types>(_args)...));
  }
} // namespace Neuron

// Also in Release. Never for what comes from a file or from another computer.
#define ASSERT(expression) (void)((!!(expression)) || (Neuron::StopAtAssert(#expression, __FILE__, __LINE__), 0))
#define ASSERT_TEXT(expression, ...) \
  (void)((!!(expression)) || (Neuron::StopAtAssert(#expression, __FILE__, __LINE__, std::format(__VA_ARGS__)), 0))

// Only in Debug. Release does not compute the expression. DEBUG_WARNING writes when its expression is TRUE, the other way around from the
// asserts: it names what is wrong, and they name what must be right.
#ifdef _DEBUG
#   define DEBUG_ASSERT(expression) ASSERT(expression)
#   define DEBUG_ASSERT_TEXT(expression, ...) ASSERT_TEXT(expression, __VA_ARGS__)
#   define DEBUG_WARNING(expression, ...) (void)((!(expression)) || (Neuron::DebugTrace(__VA_ARGS__), 0))
#else
#   define DEBUG_ASSERT(expression) (__noop(expression))
#   define DEBUG_ASSERT_TEXT(expression, ...) (__noop(expression, __VA_ARGS__))
#   define DEBUG_WARNING(expression, ...) (__noop(expression, __VA_ARGS__))
#endif
