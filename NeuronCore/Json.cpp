#include "pch.h"

#include "Json.h"

#include <charconv>
#include <format>
#include <stdexcept>
#include <utility>

namespace Neuron
{

  namespace
  {

    constexpr std::size_t MAX_DEPTH = 64; // Of lists and objects in each other. More than any file of ours, less than the stack can take.

    void AppendUtf8(std::string& _text, std::uint32_t _codePoint)
    {
      constexpr std::uint32_t SIX_BITS = 0x3FU;
      const auto append = [&_text](std::uint32_t _byte) { _text += static_cast<char>(static_cast<unsigned char>(_byte)); };
      if (_codePoint < 0x80U)
      {
        append(_codePoint);
        return;
      }
      if (_codePoint < 0x800U)
      {
        append(0xC0U | (_codePoint >> 6U));
      }
      else
      {
        if (_codePoint < 0x10000U)
        {
          append(0xE0U | (_codePoint >> 12U));
        }
        else
        {
          append(0xF0U | (_codePoint >> 18U));
          append(0x80U | ((_codePoint >> 12U) & SIX_BITS));
        }
        append(0x80U | ((_codePoint >> 6U) & SIX_BITS));
      }
      append(0x80U | (_codePoint & SIX_BITS));
    }

    class JsonParser
    {
    public:
      explicit JsonParser(std::string_view _text) noexcept
        : m_text(_text)
      {
      }

      [[nodiscard]] JsonValue ParseAll()
      {
        JsonValue value = ParseValue(0);
        SkipSpace();
        if (m_position < m_text.size())
        {
          Fail("there is something after the end");
        }
        return value;
      }

    private:
      [[noreturn]] void Fail(std::string_view _reason) const
      {
        const auto line = std::ranges::count(m_text.substr(0, m_position), '\n') + 1;
        throw std::runtime_error(std::format("Line {}: {}.", line, _reason));
      }

      void SkipSpace() noexcept
      {
        m_position = std::min(m_text.find_first_not_of(" \t\r\n", m_position), m_text.size());
      }

      /// The next character, or zero at the end.
      [[nodiscard]] char Peek() const noexcept
      {
        return m_position < m_text.size() ? m_text[m_position] : '\0';
      }

      [[nodiscard]] bool Take(std::string_view _expected) noexcept
      {
        const bool isThere = m_text.substr(m_position).starts_with(_expected);
        m_position += isThere ? _expected.size() : 0;
        return isThere;
      }

      [[nodiscard]] JsonValue ParseValue(std::size_t _depth)
      {
        if (_depth > MAX_DEPTH)
        {
          Fail("too many lists and objects in each other");
        }
        SkipSpace();
        switch (Peek())
        {
        case '{':
          return {ParseObject(_depth)};
        case '[':
          return {ParseList(_depth)};
        case '"':
          return {ParseText()};
        default:
          break;
        }
        if (Take("true"))
        {
          return {true};
        }
        if (Take("false"))
        {
          return {false};
        }
        if (Take("null"))
        {
          return {nullptr};
        }
        return {ParseNumber()};
      }

      /// After a value in a list or an object: true for a comma, false at the end.
      [[nodiscard]] bool GoesOn(std::string_view _end)
      {
        SkipSpace();
        if (Take(","))
        {
          return true;
        }
        if (!Take(_end))
        {
          Fail(std::format("a , or a {} is missing", _end));
        }
        return false;
      }

      [[nodiscard]] std::vector<JsonMember> ParseObject(std::size_t _depth)
      {
        std::vector<JsonMember> members;
        ++m_position;
        SkipSpace();
        if (Take("}"))
        {
          return members;
        }
        do
        {
          SkipSpace();
          if (Peek() != '"')
          {
            Fail("a name in quotes is missing");
          }
          std::string name = ParseText();
          if (std::ranges::contains(members, name, &JsonMember::name))
          {
            Fail(std::format("{} is there twice", name));
          }
          SkipSpace();
          if (!Take(":"))
          {
            Fail(std::format("the : after {} is missing", name));
          }
          members.push_back({std::move(name), ParseValue(_depth + 1)});
        } while (GoesOn("}"));
        return members;
      }

      [[nodiscard]] std::vector<JsonValue> ParseList(std::size_t _depth)
      {
        std::vector<JsonValue> values;
        ++m_position;
        SkipSpace();
        if (Take("]"))
        {
          return values;
        }
        do
        {
          values.push_back(ParseValue(_depth + 1));
        } while (GoesOn("]"));
        return values;
      }

      [[nodiscard]] std::string ParseText()
      {
        std::string text;
        ++m_position;
        while (!Take("\""))
        {
          const char character = Peek();
          if (static_cast<unsigned char>(character) < 0x20U)
          {
            Fail("the \" at the end of a text is missing");
          }
          ++m_position;
          if (character == '\\')
          {
            ParseEscape(text);
          }
          else
          {
            text += character;
          }
        }
        return text;
      }

      void ParseEscape(std::string& _text)
      {
        constexpr std::string_view NAMES = "\"\\/bfnrt";
        constexpr std::string_view MEANINGS = "\"\\/\b\f\n\r\t";
        if (Take("u"))
        {
          AppendUtf8(_text, ParseCodePoint());
          return;
        }
        const std::size_t index = m_position < m_text.size() ? NAMES.find(m_text[m_position]) : std::string_view::npos;
        if (index == std::string_view::npos)
        {
          Fail("there is no such character after a \\. Write \\\\ for the character itself");
        }
        ++m_position;
        _text += MEANINGS[index];
      }

      [[nodiscard]] std::uint32_t ParseCodePoint()
      {
        constexpr std::uint32_t HIGH_FIRST = 0xD800U;
        constexpr std::uint32_t LOW_FIRST = 0xDC00U;
        constexpr std::uint32_t LOW_END = 0xE000U;
        const std::uint32_t first = ParseHexadecimal();
        if (first < HIGH_FIRST || first >= LOW_END)
        {
          return first;
        }
        // Two halves of one character.
        const std::uint32_t second = first < LOW_FIRST && Take("\\u") ? ParseHexadecimal() : 0;
        if (second < LOW_FIRST || second >= LOW_END)
        {
          Fail("half a character after \\u");
        }
        return 0x10000U + ((first - HIGH_FIRST) << 10U) + (second - LOW_FIRST);
      }

      [[nodiscard]] std::uint32_t ParseHexadecimal()
      {
        constexpr std::size_t DIGIT_COUNT = 4;
        const std::string_view digits = m_text.substr(m_position, DIGIT_COUNT);
        std::uint32_t value = 0;
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), value, 16);
        if (digits.size() < DIGIT_COUNT || error != std::errc{} || end != digits.data() + digits.size())
        {
          Fail("four hexadecimal digits are missing after \\u");
        }
        m_position += DIGIT_COUNT;
        return value;
      }

      std::size_t TakeDigits() noexcept
      {
        const std::size_t start = m_position;
        m_position = std::min(m_text.find_first_not_of("0123456789", m_position), m_text.size());
        return m_position - start;
      }

      [[nodiscard]] double ParseNumber()
      {
        // from_chars takes more than JSON allows, so the shape is checked first.
        const std::size_t start = m_position;
        static_cast<void>(Take("-"));
        const bool startsWithZero = Peek() == '0';
        const std::size_t wholeCount = TakeDigits();
        bool isGood = wholeCount == 1 || (wholeCount > 1 && !startsWithZero);
        if (Take("."))
        {
          isGood = TakeDigits() > 0 && isGood;
        }
        if (Take("e") || Take("E"))
        {
          static_cast<void>(Take("+") || Take("-"));
          isGood = TakeDigits() > 0 && isGood;
        }
        double value = 0.0;
        const std::string_view digits = m_text.substr(start, m_position - start);
        if (!isGood || std::from_chars(digits.data(), digits.data() + digits.size(), value).ec != std::errc{})
        {
          m_position = start;
          Fail("this is not a value");
        }
        return value;
      }

      std::string_view m_text;
      std::size_t m_position = 0;
    };

  } // namespace

  JsonValue ParseJson(std::string_view _text)
  {
    constexpr std::string_view BYTE_ORDER_MARK = "\xEF\xBB\xBF"; // Some editors write it.
    _text.remove_prefix(_text.starts_with(BYTE_ORDER_MARK) ? BYTE_ORDER_MARK.size() : 0);
    return JsonParser(_text).ParseAll();
  }

} // namespace Neuron
