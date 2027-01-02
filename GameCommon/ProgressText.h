#pragma once

#include "Json.h"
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

  /// What commander.json and the log call them. Never translated and never changed, or a saved game loses them.
  [[nodiscard]] std::string_view RecordNameOf(Skill _skill) noexcept;
  [[nodiscard]] std::string_view RecordNameOf(FindKind _kind) noexcept;

  /// As JSON text (ADR-016, ADR-018).
  [[nodiscard]] std::string WriteCommanderText(const CommanderRecord& _record);

  /// Nothing when it is no such text, or when nobody can have come that far. A text from before the finds is one without any.
  [[nodiscard]] std::optional<CommanderRecord> ReadCommanderText(std::string_view _text);
  /// The same for a part of a larger text.
  [[nodiscard]] std::optional<CommanderRecord> ReadCommander(const Neuron::JsonValue& _whole);

} // namespace Game
