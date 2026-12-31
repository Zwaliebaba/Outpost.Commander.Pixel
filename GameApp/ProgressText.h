#pragma once

#include "Progress.h"

#include <optional>
#include <string>
#include <string_view>

namespace Game
{

/// What a commander has learned, as the JSON text that is kept until the next time (ADR-016).
[[nodiscard]] std::string WriteProgressText(const Progress& _progress);

/// Nothing when it is no such text, or when nobody can have come that far.
[[nodiscard]] std::optional<Progress> ReadProgressText(std::string_view _text);

} // namespace Game
