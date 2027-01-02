#include "pch.h"

#include "KeyRing.h"

#include "Debug.h"
#include "Json.h"

#include <format>
#include <stdexcept>

using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr double TEXT_VERSION = 1.0;

    /// Throws when it is not there, or something else.
    template <typename T> const T& Member(const JsonValue& _object, std::string_view _name)
    {
      if (const auto* members = _object.As<std::vector<JsonMember>>())
      {
        const auto member = std::ranges::find(*members, _name, &JsonMember::name);
        if (const T* value = member != members->end() ? member->value.As<T>() : nullptr)
        {
          return *value;
        }
      }
      throw std::runtime_error(std::format("{} is missing or not possible.", _name));
    }

    /// Throws when it is none.
    template <typename T> T Must(const std::optional<T>& _value, std::string_view _name)
    {
      if (!_value.has_value())
      {
        throw std::runtime_error(std::format("{} is not possible.", _name));
      }
      return *_value;
    }

    Digest ShowKey(const std::string& _hidden)
    {
      const std::vector<std::byte> open = Must(ShowToUser(Must(BytesOfHex(_hidden), "key")), "key");
      Digest key{};
      if (open.size() != key.size())
      {
        throw std::runtime_error("The key has another length.");
      }
      std::ranges::copy(open, key.begin());
      return key;
    }

  } // namespace

  std::optional<Digest> KeyRing::MarkAt(std::string_view _address) const
  {
    const auto entry = std::ranges::find_if(m_entries, [_address](const Entry& _entry)
                                            { return std::ranges::find(_entry.addresses, _address) != _entry.addresses.end(); });
    return entry == m_entries.end() ? std::nullopt : std::optional(entry->mark);
  }

  Digest KeyRing::KeyFor(const Digest& _mark, std::string_view _address)
  {
    auto entry = std::ranges::find(m_entries, _mark, &Entry::mark);
    if (entry == m_entries.end())
    {
      m_entries.push_back({.mark = _mark, .key = RandomSecret(), .addresses = {}});
      entry = std::prev(m_entries.end());
    }
    if (!_address.empty() && !MarkAt(_address).has_value())
    {
      entry->addresses.emplace_back(_address);
    }
    return entry->key;
  }

  std::string KeyRing::WriteText() const
  {
    std::string text = std::format("{{\n  \"version\": {},\n  \"servers\": [", TEXT_VERSION);
    std::string_view separator;
    for (const Entry& entry : m_entries)
    {
      text += std::format("{}\n    {{ \"mark\": \"{}\",\n      \"addresses\": [", separator, HexOf(entry.mark));
      separator = ",";
      std::string_view between;
      for (const std::string& address : entry.addresses)
      {
        text += std::format("{}\"{}\"", between, address); // Only digits and dots can be typed.
        between = ", ";
      }
      text += std::format("],\n      \"key\": \"{}\" }}", HexOf(HideForUser(entry.key)));
    }
    return text + "\n  ]\n}\n";
  }

  std::optional<KeyRing> KeyRing::ReadText(std::string_view _text)
  {
    try
    {
      const JsonValue whole = ParseJson(_text);
      if (Member<double>(whole, "version") != TEXT_VERSION)
      {
        return std::nullopt;
      }
      KeyRing ring;
      for (const JsonValue& server : Member<std::vector<JsonValue>>(whole, "servers"))
      {
        Entry entry{.mark = Must(DigestOfHex(Member<std::string>(server, "mark")), "mark"),
                    .key = ShowKey(Member<std::string>(server, "key")),
                    .addresses = {}};
        for (const JsonValue& address : Member<std::vector<JsonValue>>(server, "addresses"))
        {
          if (const auto* text = address.As<std::string>())
          {
            entry.addresses.push_back(*text);
          }
        }
        ring.m_entries.push_back(std::move(entry));
      }
      return ring;
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("servers.json cannot be read: {}\n", error.what());
      return std::nullopt;
    }
  }

  bool KeyRing::IsFromElsewhere(std::string_view _text)
  {
    try
    {
      const JsonValue whole = ParseJson(_text);
      return std::ranges::any_of(Member<std::vector<JsonValue>>(whole, "servers"), [](const JsonValue& _server)
                                 { return !ShowToUser(Must(BytesOfHex(Member<std::string>(_server, "key")), "key")).has_value(); });
    }
    catch (const std::runtime_error&)
    {
      return false; // It is broken, and that is something else.
    }
  }

} // namespace Game
