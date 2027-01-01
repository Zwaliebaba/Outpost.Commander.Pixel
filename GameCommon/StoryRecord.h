#pragma once

#include "Json.h"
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
  /// The same for a part of a larger text.
  [[nodiscard]] std::optional<Story> ReadStory(const Neuron::JsonValue& _whole);

} // namespace Game
