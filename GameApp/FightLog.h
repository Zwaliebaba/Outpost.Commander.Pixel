#pragma once

#include "AbilityTexts.h"
#include "BattleMessages.h"
#include "RockField.h"
#include "Selection.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace Game
{

  /// What the commander did in one frame, next to the picture that was on the screen.
  struct LogFrame
  {
    std::string_view pressed; // The keys that went down, by name. Empty when there were none.
    std::string_view held;    // Of those that fly the ship.
    std::uint8_t targetIndex = NO_TARGET;
    bool isAttacking = false;
    float frameSeconds = 0.0F;
  };

  /// Writes down what somebody needs to find out afterwards why a fight went as it did. Above all: why the cannon was silent.
  class FightLog
  {
  public:
    FightLog();

    /// Call once per frame.
    void Step(const BattleSnapshot& _state, const LogFrame& _frame);
    /// How the time with the attack on was spent, since the last time that this was written.
    void Summarize();
    /// Something that is not in the picture, such as another way to play.
    void Note(std::string_view _text);
    /// What was added since the last call.
    [[nodiscard]] std::vector<std::string> TakeLines();

  private:
    void StepContacts(const BattleSnapshot& _state);
    void StepProgress(const BattleSnapshot& _state);
    void StepFinds(const BattleSnapshot& _state);
    void StepParts(const BattleSnapshot& _state);
    void StepStory(const BattleSnapshot& _state);
    void StepSecondShip(const SecondShip& _now, const SecondShip& _before);
    void StepShip(const BattleSnapshot& _state);
    void StepSilence(const BattleSnapshot& _state, const LogFrame& _frame);
    void AddState(const BattleSnapshot& _state, const LogFrame& _frame);

    std::vector<Rock> m_rocks;
    std::vector<std::string> m_lines;
    float m_seconds = 0.0F; // Since the log began.
    float m_untilStateSeconds = 0.0F;
    BattleSnapshot m_before;
    std::uint8_t m_targetBefore = NO_TARGET;
    bool m_wasAttacking = false;
    Silence m_silence = Silence::NothingSelected;
    float m_silenceSeconds = 0.0F;
    bool m_hasWarned = false;
    std::array<float, SILENCE_COUNT> m_spentSeconds{}; // By reason, while the attack is on.
    std::uint32_t m_shotCount = 0;
  };

} // namespace Game
