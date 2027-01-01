#include "pch.h"

#include "TextTable.h"

#include "Json.h"

#include <format>
#include <stdexcept>

namespace Neuron
{

  namespace
  {

    /// Calls it with the id and the value of everything that is not an object.
    template <typename Fn> void ForEachText(const JsonValue& _value, const std::string& _id, const Fn& _function)
    {
      const auto* members = _value.As<std::vector<JsonMember>>();
      if (members == nullptr)
      {
        _function(_id, _value);
        return;
      }
      for (const JsonMember& member : *members)
      {
        ForEachText(member.value, _id.empty() ? member.name : _id + "." + member.name, _function);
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
                  if (!m_entries.try_emplace(_id, *text).second)
                  {
                    throw std::runtime_error(std::format("there are two texts \"{}\"", _id));
                  }
                });
  }

  std::string_view TextTable::Take(std::string_view _id)
  {
    const auto found = m_entries.find(_id);
    if (found == m_entries.end() || found->second.text.empty())
    {
      throw std::runtime_error(std::format("the text \"{}\" is missing", _id));
    }
    found->second.isTaken = true;
    return found->second.text;
  }

  void TextTable::RefuseUntaken() const
  {
    for (const auto& [id, entry] : m_entries)
    {
      if (!entry.isTaken)
      {
        throw std::runtime_error(std::format("the game has no use for the text \"{}\"", id));
      }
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

} // namespace Neuron
