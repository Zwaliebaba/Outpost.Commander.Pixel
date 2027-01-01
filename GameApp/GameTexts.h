#pragma once

#include "AbilityTexts.h"
#include "SalvageTexts.h"
#include "SkillTexts.h"
#include "TextTable.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>

namespace Game
{

  /// Each is one line in the file of every language, Assets/Texts/en.json for English (ADR-025). GameTexts.cpp says which.
  enum class TextId : std::uint8_t
  {
    AdviceSelect,
    AdviceAttack,
    AdviceBehindRock,
    AdviceOutOfSight,
    AdviceTooFar,
    AdviceTurnLeft,
    AdviceTurnRight,

    LevelSame,
    LevelAbove,
    LevelBelow,
    LevelFarBelow,

    QuestTakeAnother,
    QuestBringHome,
    QuestDestroy,
    QuestFetchLost,
    QuestSearchWreck,
    QuestFindSignal,

    PromptUnload,
    PromptNeedsLight,
    PromptTake,
    PromptHoldFull,

    CalloutVolleyHide,
    CalloutVolleyJam,
    CalloutVolleyOther,
    CalloutUnload,
    CalloutHoldFull,
    CalloutQuietAgain,
    CalloutFirstRaider,
    CalloutSecondRaider,
    CalloutThirdRaider,
    CalloutLightFirst,
    CalloutTouchCallsRaider,
    CalloutSixThings,
    CalloutSignal
  };
  inline constexpr std::size_t TEXT_COUNT = 34;

  /// Everything that the player reads, in one language. What belongs to a thing in the game stands in the order of that thing.
  struct GameTexts
  {
    Neuron::TextTable table; // Holds what the others show.
    std::array<std::string_view, TEXT_COUNT> lines;
    std::array<SkillText, SKILL_COUNT> skills;
    std::array<AbilityText, ABILITY_COUNT + 1> abilities; // The first is none.
    std::array<FindText, FIND_COUNT> finds;
    std::array<std::string_view, FIT_PLACE_COUNT> fitPlaces;
  };

  /// Reads the file of a language. Throws std::runtime_error that names the file and the text when one is missing, or when there is one
  /// that the game does not know.
  [[nodiscard]] GameTexts LoadGameTexts(const std::filesystem::path& _textFile);

  /// From here on the game speaks this language. Only between two frames, on the thread that draws: whatever was shown before is gone.
  void UseTexts(GameTexts _texts);
  /// Without any text until UseTexts was called.
  [[nodiscard]] const GameTexts& TextsInUse() noexcept;
  [[nodiscard]] std::string_view Say(TextId _id) noexcept;

} // namespace Game
