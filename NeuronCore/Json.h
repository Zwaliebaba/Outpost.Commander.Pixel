#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Neuron
{

  struct JsonMember;

  /// One value of a JSON text (RFC 8259), with everything in it.
  struct JsonValue
  {
    std::variant<std::nullptr_t, bool, double, std::string, std::vector<JsonValue>, std::vector<JsonMember>> data;

    /// The value inside, or null when it is of another kind. T is one of the types above.
    template <typename T> [[nodiscard]] const T* As() const noexcept
    {
      return std::get_if<T>(&data);
    }
  };

  /// A name and its value, in the order of the text.
  struct JsonMember
  {
    std::string name;
    JsonValue value;
  };

  /// Reads a whole JSON text in UTF-8. Throws std::runtime_error with the number of the line on anything that is not JSON, and on a name
  /// that an object has twice, because one of the two would be ignored.
  [[nodiscard]] JsonValue ParseJson(std::string_view _text);

} // namespace Neuron
