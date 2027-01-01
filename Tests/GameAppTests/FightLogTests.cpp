#include "pch.h"

#include "FightLog.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    constexpr float FRAME_SECONDS = 1.0F / 60.0F;

    /// A Ram in front of the ship, in reach.
    BattleSnapshot InFront()
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {100.0F, 0.0F}, .hullFraction = 1.0F};
      return state;
    }

    /// What a log says about some time in which nothing changes.
    std::string Play(FightLog& _log, const BattleSnapshot& _state, bool _isAttacking, int _frames, std::string_view _pressed = {})
    {
      std::string text;
      for (int i = 0; i < _frames; ++i)
      {
        _log.Step(_state, {.pressed = i == 0 ? _pressed : std::string_view{},
                           .held = {},
                           .targetIndex = 0,
                           .isAttacking = _isAttacking,
                           .frameSeconds = FRAME_SECONDS});
      }
      for (const std::string& line : _log.TakeLines())
      {
        text += line + "\n";
      }
      return text;
    }

  } // namespace

  TEST_CLASS(FightLogTests)
  {
  public:
    TEST_METHOD(ItSaysWhatWasPressedAndWhyTheCannonIsSilent)
    {
      FightLog log;
      BattleSnapshot state = InFront();
      const std::string off = Play(log, state, false, 1, "Q");
      Assert::IsTrue(off.contains("KEY      Q") && off.contains("SELECT   Ram 1, in sight, 100 units") && off.contains("attack is off"));
      state.contacts[0].position = {400.0F, 0.0F};
      const std::string distant = Play(log, state, true, 30, "1");
      Assert::IsTrue(distant.contains("ATTACK   on") && distant.contains("silent: too far") && distant.contains("400 units"));
      state.contacts[0].position = {0.0F, 100.0F};
      Assert::IsTrue(Play(log, state, true, 30).contains("silent: beside the nose"));
      log.Summarize();
      const std::vector<std::string> summary = log.TakeLines();
      Assert::IsTrue(summary.size() == 1 && summary[0].contains("beside the nose 50%") && summary[0].contains("too far 50%"));
    }

    TEST_METHOD(AShotAndAHitAreWrittenDownOnce)
    {
      FightLog log;
      BattleSnapshot state = InFront();
      state.ship.cannonSeconds = 1.0F;
      static_cast<void>(Play(log, state, true, 1));
      state.ship.sinceShotSeconds = 0.0F;
      state.ship.abilities.last = Ability::Cannon;
      state.contacts[0].hullFraction = 0.9F;
      state.contacts[0].sinceHitSeconds = 0.0F;
      const std::string text = Play(log, state, true, 10);
      Assert::IsTrue(text.contains("FIRES    Cannon") && text.contains("HIT      Ram 1: hull 90.0 of 100, lost 10.0"));
      Assert::IsTrue(text.find("FIRES") == text.rfind("FIRES"));
    }

    TEST_METHOD(ACannonThatIsSilentWithoutAReasonStandsOut)
    {
      FightLog log;
      Assert::IsFalse(Play(log, InFront(), true, 30).contains("WITHOUT A REASON"));
      const std::string text = Play(log, InFront(), true, 120);
      Assert::IsTrue(text.contains("WITHOUT A REASON"));
      Assert::IsTrue(text.find("WITHOUT") == text.rfind("WITHOUT"));
    }
  };

} // namespace GameAppTests
