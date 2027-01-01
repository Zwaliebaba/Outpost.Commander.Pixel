#pragma once

#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Neuron
{

  /// The texts of one language (ADR-025). The file is JSON with texts in objects in objects, and the id of a text is the way to it:
  /// {"skill": {"lance": {"name": "Lance"}}} holds "skill.lance.name". In a list the way is a number, from 0.
  class TextTable
  {
  public:
    struct Entry
    {
      std::string id;
      std::string text;
      bool isTaken = false;
    };

    TextTable() = default;
    ~TextTable() = default;
    TextTable(TextTable&&) noexcept = default;
    TextTable& operator=(TextTable&&) noexcept = default;
    TextTable(const TextTable&) = delete; // What was taken belongs to this one.
    TextTable& operator=(const TextTable&) = delete;
    /// Throws std::runtime_error on anything that is not such a file, and names the text.
    explicit TextTable(std::string_view _json);

    /// Stays where it is as long as the table lives, also when the table moves. Throws std::runtime_error when there is no such text, or
    /// when it is empty.
    [[nodiscard]] std::string_view Take(std::string_view _id);
    /// The same for a text that does not have to be there. Nothing when there is none.
    [[nodiscard]] std::optional<std::string_view> Find(std::string_view _id);
    /// Throws std::runtime_error when there is a text that nobody has taken. It is a typing error, or left over.
    void RefuseUntaken() const;

    /// Sorted by id.
    [[nodiscard]] std::span<const Entry> Entries() const noexcept
    {
      return m_entries;
    }

  private:
    std::vector<Entry> m_entries; // Sorted by id. It never grows after the constructor, so its texts stay where they are.
  };

  /// What stands in one place of a text.
  struct TextPart
  {
    std::string_view name;
    std::string value;
  };

  /// Puts the values into the places of a text, such as {count}. Each language has them in its own order. A place without a value stays
  /// as it is, so that it can be seen.
  [[nodiscard]] std::string FillText(std::string_view _text, std::initializer_list<TextPart> _parts);
  /// Counts characters, not bytes: a text is UTF-8.
  [[nodiscard]] std::size_t LetterCount(std::string_view _text) noexcept;
  /// The same text with a capital at the start. Knows the letters of Western Europe.
  [[nodiscard]] std::string Capitalized(std::string_view _text);

} // namespace Neuron
