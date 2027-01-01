#pragma once

#include "Progress.h"
#include "Salvage.h"

#include <optional>
#include <string>
#include <string_view>

namespace Game
{

  /// What is kept of a commander until the next time.
  struct CommanderRecord
  {
    Progress progress;
    Belongings belongings;

    [[nodiscard]] bool operator==(const CommanderRecord&) const = default;
  };

  /// As JSON text (ADR-016, ADR-018).
  [[nodiscard]] std::string WriteCommanderText(const CommanderRecord& _record);

  /// Nothing when it is no such text, or when nobody can have come that far. A text from before the finds is one without any.
  [[nodiscard]] std::optional<CommanderRecord> ReadCommanderText(std::string_view _text);

} // namespace Game
