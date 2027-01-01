#include "pch.h"

#include "TextTable.h"

#include "Json.h"

#include <format>
#include <stdexcept>

namespace Neuron
{

  namespace
  {

    /// Calls it with the id and the value of everything that is neither an object nor a list.
    template <typename Fn> void ForEachText(const JsonValue& _value, const std::string& _id, const Fn& _function)
    {
      const std::string start = _id.empty() ? _id : _id + ".";
      if (const auto* list = _value.As<std::vector<JsonValue>>())
      {
        for (std::size_t i = 0; i < list->size(); ++i)
        {
          ForEachText((*list)[i], start + std::to_string(i), _function);
        }
        return;
      }
      const auto* members = _value.As<std::vector<JsonMember>>();
      if (members == nullptr)
      {
        _function(_id, _value);
        return;
      }
      for (const JsonMember& member : *members)
      {
        ForEachText(member.value, start + member.name, _function);
      }
    }

  } // namespace

  TextTable::TextTable(std::string_view _json)
  {
    ForEachText(ParseJson(_json), {},
                [this](const std::string& _id, const JsonValue& _value)
                {
                  const auto* text = _value.As<std::string>();
                  if (text == nullptr)
                  {
                    throw std::runtime_error(std::format("\"{}\" must be a text", _id));
                  }
                  m_entries.push_back({.id = _id, .text = *text});
                });
    std::ranges::sort(m_entries, {}, &Entry::id);
    if (const auto twice = std::ranges::adjacent_find(m_entries, {}, &Entry::id); twice != m_entries.end())
    {
      throw std::runtime_error(std::format("there are two texts \"{}\"", twice->id));
    }
  }

  std::string_view TextTable::Take(std::string_view _id)
  {
    const std::optional<std::string_view> text = Find(_id);
    if (!text.has_value() || text->empty())
    {
      throw std::runtime_error(std::format("the text \"{}\" is missing", _id));
    }
    return *text;
  }

  std::optional<std::string_view> TextTable::Find(std::string_view _id)
  {
    const auto found = std::ranges::lower_bound(m_entries, _id, {}, &Entry::id);
    if (found == m_entries.end() || found->id != _id)
    {
      return std::nullopt;
    }
    found->isTaken = true;
    return found->text;
  }

  void TextTable::RefuseUntaken() const
  {
    if (const auto left = std::ranges::find(m_entries, false, &Entry::isTaken); left != m_entries.end())
    {
      throw std::runtime_error(std::format("the game has no use for the text \"{}\"", left->id));
    }
  }

  std::string FillText(std::string_view _text, std::initializer_list<TextPart> _parts)
  {
    std::string filled;
    while (!_text.empty())
    {
      const std::size_t open = _text.find('{');
      const std::size_t close = open == std::string_view::npos ? open : _text.find('}', open);
      if (close == std::string_view::npos)
      {
        break;
      }
      const std::string_view name = _text.substr(open + 1, close - open - 1);
      const auto* const part = std::ranges::find(_parts, name, &TextPart::name);
      filled += _text.substr(0, open);
      filled += part != _parts.end() ? std::string_view(part->value) : _text.substr(open, close - open + 1);
      _text.remove_prefix(close + 1);
    }
    return filled.append(_text);
  }

  std::size_t LetterCount(std::string_view _text) noexcept
  {
    const auto startsLetter = [](char _byte) { return (static_cast<unsigned char>(_byte) & 0xC0U) != 0x80U; };
    return static_cast<std::size_t>(std::ranges::count_if(_text, startsLetter));
  }

  std::string Capitalized(std::string_view _text)
  {
    constexpr char TO_CAPITAL = 'a' - 'A'; // The same distance from U+00E0 to U+00C0, in the second byte.
    std::string text(_text);
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
      text[0] = static_cast<char>(text[0] - TO_CAPITAL);
    }
    else if (text.size() > 1 && text[0] == '\xC3' && text[1] >= '\xA0' && text[1] <= '\xBE' && text[1] != '\xB7') // Not the division sign.
    {
      text[1] = static_cast<char>(text[1] - TO_CAPITAL);
    }
    return text;
  }

} // namespace Neuron
