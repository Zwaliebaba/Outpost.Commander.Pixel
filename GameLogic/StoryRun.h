#pragma once

#include "CombatShip.h"
#include "Courier.h"
#include "Story.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <span>

namespace Game
{

  /// The story of one commander while they play: the generator and its breaker, the station, the caller, and what Suri hears. It decides everything that
  /// Story remembers.
  class StoryRun
  {
  public:
    /// Goes on where the commander was.
    void Continue(const Story& _story) noexcept;
    /// New Raiders, and a new ship outside.
    void BeginRound() noexcept;
    /// Others than before, and each has something to say.
    void MeetNewRaiders() noexcept
    {
      m_listenSeconds = {};
    }

    /// Plays one tick: holding F, and what the commander does in the station. While the crew is busy with a find, everything else waits.
    /// Whoever brought a first find home looks for the place where the Raiders hide.
    void Step(CombatShip& _ship, const BattleCommand& _command, bool _isCrewBusy, bool _knowsWhatToLookFor = false) noexcept;
    /// The cable goes where the ship went in this tick. In the sector of the region.
    void StepCourier(CombatShip& _ship, std::span<const Rock> _rocks) noexcept;
    /// The ship is lost, or it has left the region. The courier waits where it is.
    void LetGo() noexcept;
    [[nodiscard]] const Courier& SeenCourier() const noexcept
    {
      return m_courier;
    }
    /// A Raider that this commander hit is destroyed.
    void DestroyRaider() noexcept;
    /// A Raider that this commander let go has reached the place where it hides.
    void LoseRaider() noexcept;
    /// The heavy ship leans against the wall around the key. Returns true when that broke it.
    [[nodiscard]] bool BreakWall() noexcept;
    /// A Raider leaves its caller there. None does yet: it comes with the question after the first evening.
    void LeaveCaller(const DirectX::XMFLOAT2& _place) noexcept;
    /// How far away each Raider is that talks now, and whether the ship is so silent that Suri can listen. It has to go on for a while, and
    /// each Raider says one thing in a round.
    void Listen(std::span<const float> _distancesUnits, bool _isSilent) noexcept;
    /// Somebody has the parts that they wanted, and does with them what they said.
    void Fulfil(Person _person) noexcept;
    /// What the second ship needs for it is at home.
    void Finish(RamSection _section) noexcept
    {
      m_story.secondShip.isDone[static_cast<std::size_t>(_section)] = true;
    }
    /// There is a coil to ask about.
    void ShowCoils() noexcept
    {
      m_story.Learn(Word::Coils);
    }
    /// Renn calls. Returns false when he has nothing to call with, or has to wait.
    [[nodiscard]] bool Call() noexcept;

    [[nodiscard]] const Story& Known() const noexcept
    {
      return m_story;
    }
    [[nodiscard]] bool IsDocked() const noexcept
    {
      return m_isDocked;
    }
    /// Only while it floats.
    [[nodiscard]] const DirectX::XMFLOAT2& CallerPlace() const noexcept
    {
      return m_callerPlace;
    }
    /// From zero to one, while F is held.
    [[nodiscard]] float WorkFraction() const noexcept
    {
      return m_workFraction;
    }
    [[nodiscard]] Hearing Heard() const noexcept
    {
      return m_hearing;
    }
    /// From zero to one, while Suri listens to a line.
    [[nodiscard]] float ListenFraction() const noexcept
    {
      return m_listenFraction;
    }
    /// Until Renn can call again.
    [[nodiscard]] float CallSeconds() const noexcept
    {
      return m_callSeconds;
    }

  private:
    static constexpr std::size_t VOICE_COUNT = 8; // More than there are Raiders in a round.

    void StepInStation(const StoryCommand& _command) noexcept;
    void GoOn() noexcept;
    /// Looks inside the courier, takes it on the cable or lets it go. Returns true when F was about that.
    [[nodiscard]] bool StepCable(const CombatShip& _ship, bool _isPressed, bool _isWorking) noexcept;
    void Give(Person _person) noexcept;
    [[nodiscard]] bool Work(float _seconds) noexcept;

    Story m_story;
    bool m_isDocked = false;
    Courier m_courier;
    float m_leavingSeconds = 0.0F;
    bool m_wasWorking = false; // F, in the tick before.
    bool m_isKeyUsed = false;  // F has done something with the courier, and does the next thing only when it is pressed again.
    DirectX::XMFLOAT2 m_callerPlace{};
    float m_workFraction = 0.0F;
    float m_callSeconds = 0.0F;
    Hearing m_hearing = Hearing::Nothing;
    float m_listenFraction = 0.0F;
    std::array<float, VOICE_COUNT> m_listenSeconds{}; // Below zero: it has said its line.
  };

} // namespace Game
