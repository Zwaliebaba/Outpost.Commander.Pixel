#include "pch.h"

#include "StoryRun.h"

#include "Salvage.h"
#include "Warren.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    // Starting values, meant to be changed while playing.
    constexpr float GENERATOR_SECONDS = 2.5F;
    constexpr float DOCK_SECONDS = 0.8F;
    constexpr float TAKE_SECONDS = 1.5F; // The caller, or the breaker.
    constexpr float LOOK_SECONDS = 1.5F; // Into the courier.
    constexpr float HITCH_SECONDS = 1.0F;
    constexpr float CUT_SECONDS = 3.0F;      // Once, so it may take a while.
    constexpr float LEAVING_SECONDS = 12.0F; // As long as the courier is in sight, and Ines talks about it.
    constexpr float LISTEN_SECONDS = 3.0F;
    constexpr float HEARD_UNITS = 350.0F;
    constexpr float AUDIBLE_UNITS = 700.0F;  // That somebody talks, and no more.
    constexpr float STARTLED_SECONDS = 0.5F; // After a hit the crew starts over.

    float SpeedOf(const CombatShip& _ship) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.flight.velocity)));
    }

  } // namespace

  void StoryRun::Continue(const Story& _story) noexcept
  {
    *this = {};
    m_story = _story;
    m_courier.state = _story.trail >= Trail::CourierHome ? CourierState::Nowhere : CourierState::Adrift;
    BeginRound();
  }

  void StoryRun::BeginRound() noexcept
  {
    // What floated in the last round is gone. The next Raider has one too.
    m_story.caller = m_story.caller == CallerState::Floating ? CallerState::Nowhere : m_story.caller;
    m_isDocked = false;
    LetGo();
    m_workFraction = 0.0F;
    m_callSeconds = 0.0F;
    MeetNewRaiders();
  }

  bool StoryRun::Work(float _seconds) noexcept
  {
    m_workFraction += TICK_SECONDS / _seconds;
    if (m_workFraction < 1.0F)
    {
      return false;
    }
    m_workFraction = 0.0F;
    return true;
  }

  void StoryRun::Step(CombatShip& _ship, const BattleCommand& _command, bool _isCrewBusy, bool _knowsWhatToLookFor) noexcept
  {
    m_callSeconds = std::max(0.0F, m_callSeconds - TICK_SECONDS);
    const bool isPressed = _command.work && !m_wasWorking;
    m_wasWorking = _command.work;
    m_isKeyUsed = m_isKeyUsed && _command.work;
    if (m_isDocked)
    {
      StepInStation(_command.story);
      return;
    }
    const bool isWorking =
      _command.work && !_isCrewBusy && SpeedOf(_ship) < WORK_SPEED_UNITS_PER_SECOND && _ship.sinceHurtSeconds > STARTLED_SECONDS;
    const auto distanceTo = [&](const XMFLOAT2& _place)
    { return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_place), XMLoadFloat2(&_ship.flight.position)))); };
    if (isWorking && m_story.caller == CallerState::Floating && distanceTo(m_callerPlace) < CALLER_REACH_UNITS)
    {
      if (Work(TAKE_SECONDS))
      {
        m_story.caller = CallerState::Aboard;
        m_story.Learn(Word::Caller);
      }
      return;
    }
    if (isWorking && m_story.power == Power::Emergency && distanceTo(BREAKER_PLACE) < WORK_REACH_UNITS)
    {
      if (Work(TAKE_SECONDS))
      {
        m_story.power = Power::BreakerAboard;
      }
      return;
    }
    if (isWorking && HasWreckAtHome(m_story) && m_story.secondShip.NeedsIce() && distanceTo(ICE_PLACE) < ICE_REACH_UNITS)
    {
      m_story.secondShip.isIceAboard = Work(CUT_SECONDS);
      return;
    }
    if (!_isCrewBusy && StepCable(_ship, isPressed, isWorking))
    {
      return;
    }
    if (const StoryStep now = StepOf(m_story);
        (now == StoryStep::Open || now == StoryStep::FindWarren) && _knowsWhatToLookFor && distanceTo(WARREN_PLACE) < WARREN_SEEN_UNITS)
    {
      m_story.trail = Trail::WarrenSeen; // Also for whoever found it without following anybody.
    }
    const auto isBeforeIt = [&](const XMFLOAT2& _wall) { return distanceTo(_wall) < WALL_SEEN_UNITS; };
    if (m_story.trail == Trail::WarrenSeen && WarrenPartAt(_ship.flight.position) != WarrenPart::Outside &&
        std::ranges::any_of(WALL_PLACES, isBeforeIt))
    {
      m_story.trail = Trail::WallSeen;
    }
    const StoryStep step = StepOf(m_story);
    if (isWorking && step == StoryStep::TakeKey && distanceTo(KEY_PLACE) < WORK_REACH_UNITS)
    {
      m_story.trail = Work(TAKE_SECONDS) ? Trail::KeyAboard : m_story.trail;
      return;
    }
    if (isWorking && step == StoryStep::Arrive && IsAtDock(_ship.flight))
    {
      m_story.power = Work(GENERATOR_SECONDS) ? Power::Emergency : m_story.power;
      return;
    }
    // In red light there is nothing to see inside, and whoever has a Raider at the door stays out.
    if (isWorking && step != StoryStep::FindBreaker && step != StoryStep::FirstRaider && IsAtDock(_ship.flight))
    {
      if (Work(DOCK_SECONDS))
      {
        m_story.power = Power::Full;                                                           // The breaker goes in at once.
        m_story.trail = m_story.trail == Trail::KeyAboard ? Trail::StoresOpen : m_story.trail; // And Ines runs to the door.
        if (m_story.trail == Trail::CourierTowed && m_courier.state != CourierState::Nowhere &&
            distanceTo(m_courier.position) < HARBOR_UNITS)
        {
          m_story.trail = Trail::CourierHome;
          m_courier.state = CourierState::Nowhere;
        }
        if (m_story.secondShip.isIceAboard)
        {
          m_story.secondShip.isIceAboard = false;
          Finish(RamSection::Fuel);
        }
        m_isDocked = true;
        _ship.flight.velocity = {};
        _ship.burstSeconds = 0.0F;
      }
      return;
    }
    m_workFraction = 0.0F;
  }

  bool StoryRun::StepCable(const CombatShip& _ship, bool _isPressed, bool _isWorking) noexcept
  {
    const XMVECTOR here = XMLoadFloat2(&_ship.flight.position);
    const auto distanceTo = [&](const XMFLOAT2& _place)
    { return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_place), here))); };
    if (m_courier.state == CourierState::Towed)
    {
      const bool letsGo = _isPressed && distanceTo(DOCK_PLACE) > HARBOR_UNITS;
      if (letsGo)
      {
        LetGo();
        m_isKeyUsed = true;
      }
      return letsGo;
    }
    const bool isReached = m_courier.state == CourierState::Adrift && distanceTo(m_courier.position) < WORK_REACH_UNITS;
    if (!isReached || m_story.trail < Trail::ListRead || !_isWorking || m_isKeyUsed)
    {
      return false;
    }
    if (m_story.trail == Trail::ListRead)
    {
      if (Work(LOOK_SECONDS))
      {
        m_story.trail = Trail::LetterFound;
        m_isKeyUsed = true;
      }
      return true;
    }
    if (Work(HITCH_SECONDS))
    {
      m_story.trail = Trail::CourierTowed;
      m_courier.state = CourierState::Towed;
      m_isKeyUsed = true;
    }
    return true;
  }

  void StoryRun::LetGo() noexcept
  {
    m_courier.state = m_courier.state == CourierState::Towed ? CourierState::Adrift : m_courier.state;
  }

  void StoryRun::StepCourier(CombatShip& _ship, std::span<const Rock> _rocks) noexcept
  {
    if (m_courier.state == CourierState::Towed)
    {
      Tow(m_courier, _ship.flight.position, _rocks);
    }
    else if (m_courier.state == CourierState::Leaving)
    {
      constexpr float FASTEST_UNITS_PER_SECOND = 120.0F;
      constexpr float FASTER_PER_SECOND = 10.0F; // So slowly that there is time to look after it.
      const float speed = std::min(FASTEST_UNITS_PER_SECOND, FASTER_PER_SECOND * m_leavingSeconds);
      const XMVECTOR step = XMVectorScale(XMLoadFloat2(&EARTH_DIRECTION), speed * TICK_SECONDS);
      XMStoreFloat2(&m_courier.position, XMVectorAdd(XMLoadFloat2(&m_courier.position), step));
      m_leavingSeconds += TICK_SECONDS;
      m_courier.state = m_leavingSeconds < LEAVING_SECONDS ? CourierState::Leaving : CourierState::Nowhere;
    }
    _ship.isTowing = m_courier.state == CourierState::Towed;
  }

  void StoryRun::StepInStation(const StoryCommand& _command) noexcept
  {
    switch (_command.action)
    {
    case StoryAction::Leave:
      m_isDocked = false;
      return;
    case StoryAction::Look:
      if (static_cast<std::size_t>(_command.word) < THING_COUNT && m_story.power == Power::Full) // In red light nobody can tell what it is.
      {
        m_story.Learn(_command.word);
      }
      return;
    case StoryAction::Ask:
      if (m_story.Knows(_command.word))
      {
        m_story.Ask(_command.person, _command.word);
      }
      return;
    case StoryAction::Give:
      Give(_command.person);
      return;
    case StoryAction::GoOn:
      GoOn();
      return;
    case StoryAction::Fly:
      if (SecondShip& ram = m_story.secondShip; ram.IsWhole())
      {
        ram.hasChosen = ram.hasChosen || _command.ship != OwnShip::Wren;
        ram.flown = _command.ship;
      }
      return;
    default:
      return;
    }
  }

  void StoryRun::GoOn() noexcept
  {
    const StoryStep step = StepOf(m_story);
    if (step == StoryStep::SeeBeds)
    {
      m_story.Learn(Word::MadeBeds);
      m_isDocked = false;
    }
    else if (step == StoryStep::ComeHome)
    {
      m_story.hasReadLog = true;
      m_isDocked = false;
    }
    else if (step == StoryStep::ReadList)
    {
      m_story.trail = Trail::ListRead; // There is still something to do inside: the find from the stores.
    }
    else if (step == StoryStep::SendCourier)
    {
      // It is on its way out already, and the commander sees it go.
      constexpr XMFLOAT2 DOOR{70.0F, -45.0F};
      m_story.trail = Trail::CourierSent;
      m_courier = {.state = CourierState::Leaving, .position = DOOR};
      m_leavingSeconds = 0.0F;
      m_isDocked = false;
    }
    else if (HasWreckAtHome(m_story))
    {
      m_story.secondShip.isLookedAt = true; // And the list of what it needs stays on the screen.
    }
  }

  void StoryRun::Give(Person _person) noexcept
  {
    if (StepOf(m_story) != StoryStep::GiveCaller || (_person != Person::Suri && _person != Person::Renn))
    {
      return;
    }
    m_story.caller = _person == Person::Suri ? CallerState::WithSuri : CallerState::WithRenn;
    // Whoever gets it, Suri plays the first line that night.
    m_story.lineCount = 1;
    m_story.Learn(Word::FirstLine);
  }

  void StoryRun::Fulfil(Person _person) noexcept
  {
    if (_person == Person::Marrow)
    {
      m_story.Learn(Word::Still);
    }
    m_story.isCallerShared = m_story.isCallerShared || _person == Person::Ines;
  }

  void StoryRun::DestroyRaider() noexcept
  {
    m_story.raiderCount = std::min<std::uint8_t>(m_story.raiderCount + 1, MOST_RAIDERS);
  }

  void StoryRun::LoseRaider() noexcept
  {
    m_story.trail = m_story.hasReadLog ? std::max(m_story.trail, Trail::RaiderGotAway) : m_story.trail;
  }

  bool StoryRun::BreakWall() noexcept
  {
    if (!HasWall(m_story) || m_story.trail < Trail::WarrenSeen)
    {
      return false;
    }
    m_story.trail = Trail::WallBroken;
    return true;
  }

  void StoryRun::LeaveCaller(const XMFLOAT2& _place) noexcept
  {
    if (m_story.caller == CallerState::Nowhere)
    {
      m_story.caller = CallerState::Floating;
      m_callerPlace = _place;
    }
  }

  void StoryRun::Listen(std::span<const float> _distancesUnits, bool _isSilent) noexcept
  {
    m_hearing = Hearing::Nothing;
    m_listenFraction = 0.0F;
    for (std::size_t i = 0; i < std::min(_distancesUnits.size(), VOICE_COUNT); ++i)
    {
      float& seconds = m_listenSeconds[i];
      const bool canLearn = m_story.IsHeard() && m_story.lineCount < LINE_COUNT;
      if (seconds < 0.0F || !canLearn || _distancesUnits[i] > AUDIBLE_UNITS)
      {
        seconds = std::min(seconds, 0.0F);
        continue;
      }
      if (_distancesUnits[i] > HEARD_UNITS || !_isSilent)
      {
        seconds = 0.0F;
        m_hearing = std::max(m_hearing, _distancesUnits[i] > HEARD_UNITS ? Hearing::Far : Hearing::Disturbed);
        continue;
      }
      seconds += TICK_SECONDS;
      m_hearing = Hearing::Listening;
      m_listenFraction = std::max(m_listenFraction, std::min(seconds / LISTEN_SECONDS, 1.0F));
      if (seconds >= LISTEN_SECONDS)
      {
        seconds = -1.0F;
        ++m_story.lineCount;
      }
    }
  }

  bool StoryRun::Call() noexcept
  {
    if (!m_story.IsCalling() || m_callSeconds > 0.0F)
    {
      return false;
    }
    m_callSeconds = CALL_AGAIN_SECONDS;
    return true;
  }

} // namespace Game
