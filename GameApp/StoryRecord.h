#pragma once

#include "Story.h"

#include <optional>
#include <string>
#include <string_view>

namespace Game
{

  /// What a commander knows and has done, as the JSON text that is kept until the next time (ADR-017).
  [[nodiscard]] std::string WriteStoryText(const Story& _story);

  /// Nothing when it is no such text, or when nobody can have come that far.
  [[nodiscard]] std::optional<Story> ReadStoryText(std::string_view _text);

} // namespace Game
