#include "pch.h"

#include "Raider.h"

#include "Abilities.h"
#include "Solids.h"
#include "Warren.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    constexpr float WARM_AFTER_THRUST_SECONDS = 2.0F;
    constexpr float WARM_AFTER_SHOT_SECONDS = 4.0F;
    constexpr float ARRIVED_UNITS = 40.0F;

    constexpr float CHARGE_RANGE_UNITS = 200.0F;
    constexpr float CHARGE_ARC_RADIANS = 0.3F;
    constexpr float CHARGE_UNITS_PER_SECOND = 330.0F;
    constexpr float CHARGE_PAST_UNITS = 45.0F; // Beyond where the target was. Further, and whoever fights it only turns around.
    constexpr float CHARGE_LEAST_UNITS = 110.0F;
    constexpr float DAZED_AFTER_CHARGE_SECONDS = 2.2F;
    constexpr float DAZED_AFTER_ROCK_SECONDS = 3.0F;
    constexpr float ROCK_DAMAGE = 16.0F;
    // It first watches. Whoever leaves its sight before the time is up was never there.
    constexpr float NOTICE_SECONDS = 4.0F;
    constexpr float NOTICE_FACTOR = 2.0F; // So much sooner when the ship is hot, or when it already heard something.
    constexpr float DOUBT_FACTOR = 0.5F;  // It forgets slower than it notices.
    constexpr float FORGET_SECONDS = 10.0F;
    constexpr float RECOVER_PER_SECOND = 0.03F; // Of its whole hull, when it is after nobody. Whoever flies home and back pays for that.
    constexpr std::array<XMFLOAT2, 4> ROUND{{{0.0F, 0.0F}, {90.0F, 0.0F}, {90.0F, 90.0F}, {0.0F, 90.0F}}}; // Around its post.
    constexpr float POST_ROCK_UNITS = 60.0F;

    // It aims, then the aim stands still and the mark appears. From that moment on nothing about the attack changes.
    constexpr float AIM_SECONDS = 0.4F;
    static_assert(AIM_SECONDS + MARKED_SECONDS == RAM_CAST_SECONDS);
    constexpr float DAZED_BY_JAM_SECONDS = 3.0F;

    constexpr float LURKER_RANGE_UNITS = 200.0F;
    constexpr float LURKER_CLOSE_UNITS = 140.0F; // Where it stays to fight, well within the reach of the ship's cannon.
    constexpr float LURKER_ARC_RADIANS = 0.3F;
    constexpr float REST_SECONDS = 1.6F; // Between two attacks, in place.
    constexpr float WAIT_SECONDS = 4.0F; // For somebody who just went behind a rock. Two that both go around it never meet.
    constexpr float WAIT_UNITS = 200.0F;
    constexpr float MOVE_ON_SECONDS = 12.0F;

    // Badly damaged it runs, once, and slowly enough to be caught. Then it turns around and fights on.
    constexpr float FLEE_BELOW_HULL = 0.25F;
    constexpr float FLEE_SECONDS = 6.0F;
    constexpr float FLEE_UNITS_PER_SECOND = 70.0F;

    // When somebody wants to see where it hides, it runs sooner and as fast as it can, or nobody could let it go in time.
    constexpr float RUN_HOME_BELOW_HULL = 0.4F;
    constexpr float RUN_HOME_UNITS_PER_SECOND = 125.0F; // Slower than the Wren, so it can be followed.

    constexpr float SHOT_INTERVAL_SECONDS = 0.09F;
    constexpr int SHOTS_PER_VOLLEY = 5;
    constexpr float BOLT_REACH_UNITS = 380.0F;
    constexpr float BOLT_HALF_WIDTH_UNITS = 2.0F;
    constexpr float DAZED_AFTER_VOLLEY_SECONDS = 1.8F;
    constexpr float SLOW_AIM_FACTOR = 2.0F;           // Time to read what E does, and to press it.
    constexpr float HIDING_ROCK_RADIUS_UNITS = 15.0F; // Smaller ones hide nothing.
    constexpr float HIDING_GAP_UNITS = 20.0F;

    FlightTuning TuningOf(RaiderKind _kind) noexcept
    {
      FlightTuning tuning;
      tuning.gripPerSecond = 3.0F;
      tuning.maxSpeedUnitsPerSecond =
        _kind == RaiderKind::Ram ? 105.0F : 135.0F; // Both slower than the Wren, so leaving is always possible.
      tuning.turnRadiansPerSecond = _kind == RaiderKind::Ram ? 1.6F : 2.6F;
      return tuning;
    }

    float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
    }

    FlightInput TurnOnly(float _turnRadians) noexcept
    {
      FlightInput input;
      input.brake = true;
      input.turn = TurnFor(_turnRadians);
      return input;
    }

    /// Where to aim so that a bolt or a charge meets the target.
    XMVECTOR LeadOf(const ShipState& _ship, const RaiderSenses& _senses, float _speedUnitsPerSecond) noexcept
    {
      const XMVECTOR here = XMLoadFloat2(&_ship.position);
      const XMVECTOR target = XMLoadFloat2(&_senses.targetPosition);
      const float seconds = DistanceBetween(here, target) / _speedUnitsPerSecond;
      return XMVectorSubtract(XMVectorMultiplyAdd(XMLoadFloat2(&_senses.targetVelocity), XMVectorReplicate(seconds), target), here);
    }

  } // namespace

  Raider::Raider(RaiderKind _kind, const XMFLOAT2& _position, std::uint8_t _level)
    : m_kind(_kind),
      m_level(_level),
      m_tuning(TuningOf(_kind)),
      m_fullHull(FullHullOf(_kind, _level)),
      m_hull(m_fullHull)
  {
    m_ship.position = _position;
    m_ship.headingRadians = XM_PI;
    for (std::size_t i = 0; i < ROUND.size(); ++i)
    {
      XMStoreFloat2(&m_round[i], XMVectorAdd(XMLoadFloat2(&_position), XMLoadFloat2(&ROUND[i])));
    }
  }

  void Raider::Guard(const XMFLOAT2& _post, const XMFLOAT2& _other) noexcept
  {
    m_round = {_post, _other, _post, _other};
    m_patrolIndex = 0;
    m_isGuard = true;
    m_isRunningHome = false;
    m_hasRock = false;
    m_hasMemory = false;
    m_hasHeard = false;
    m_hasCalled = false;
    m_noticeFraction = 0.0F;
    Enter(Mode::Search);
  }

  void Raider::Patrol(const XMFLOAT2& _first, const XMFLOAT2& _second) noexcept
  {
    Guard(_first, _second);
    m_isPatrolling = true;
  }

  FlightInput Raider::Steer(const XMFLOAT2& _goal, std::span<const Rock> _rocks) const noexcept
  {
    const XMVECTOR here = XMLoadFloat2(&m_ship.position);
    const bool isBlocked = FindRockBetween(here, XMLoadFloat2(&_goal), _rocks) != nullptr;
    const XMFLOAT2 next = isBlocked ? NextOnWay(m_ship.position, _goal) : _goal;
    if (!_rocks.empty() && _rocks.back().isHull)
    {
      const XMFLOAT2 around = NextAroundHulls(m_ship.position, next);
      if (around.x != next.x || around.y != next.y)
      {
        // This way keeps clear of the hull already. Keeping away from every part of it as well could turn it back.
        const auto firstHull = std::ranges::find(_rocks, true, &Rock::isHull);
        return SteerTowards(m_ship, XMLoadFloat2(&around), {_rocks.begin(), firstHull});
      }
    }
    // Rocks on both sides would push it back and forth, so along a way it goes straight.
    const bool isOnWay =
      WarrenPartAt(m_ship.position) != WarrenPart::Outside && FindRockBetween(here, XMLoadFloat2(&next), _rocks) == nullptr;
    return SteerTowards(m_ship, XMLoadFloat2(&next), isOnWay ? std::span<const Rock>{} : _rocks);
  }

  float Raider::HullFraction() const noexcept
  {
    return std::max(m_hull, 0.0F) / m_fullHull;
  }

  void Raider::Hurt(float _damage, const XMFLOAT2& _shooter) noexcept
  {
    m_hull -= _damage;
    m_sinceHitSeconds = 0.0F;
    m_memory = _shooter;
    m_hasMemory = true;
    m_noticeFraction = 1.0F;
    m_unseenSeconds = 0.0F;
  }

  void Raider::Hear(const XMFLOAT2& _place) noexcept
  {
    m_memory = _place;
    m_hasMemory = true;
    m_hasHeard = true;
  }

  void Raider::Rouse(const XMFLOAT2& _place) noexcept
  {
    Hear(_place);
    m_noticeFraction = 1.0F;
  }

  void Raider::Call(bool _isHeard) noexcept
  {
    constexpr float SHOWN_SECONDS = 2.0F;
    m_hasCalled = true;
    m_callSeconds = _isHeard ? SHOWN_SECONDS : m_callSeconds;
  }

  void Raider::Daze(float _seconds) noexcept
  {
    m_mode = Mode::Dazed;
    m_modeSeconds = _seconds;
    XMStoreFloat2(&m_ship.velocity, XMVectorScale(XMLoadFloat2(&m_ship.velocity), 0.2F));
  }

  bool Raider::Jam(float _openFactor) noexcept
  {
    const bool isInTime = m_mode == Mode::WindUp;
    if (isInTime)
    {
      Daze(DAZED_BY_JAM_SECONDS * _openFactor);
    }
    return isInTime;
  }

  void Raider::Ignite(float _damagePerSecond) noexcept
  {
    m_burnDamagePerSecond = _damagePerSecond;
    m_burnSeconds = BURN_SECONDS;
  }

  float Raider::WindUpSeconds() const noexcept
  {
    return HasGuidedBolts() ? LURKER_CAST_SECONDS * (m_isSlow ? SLOW_AIM_FACTOR : 1.0F) : AIM_SECONDS + MARKED_SECONDS;
  }

  bool Raider::IsAimFixed() const noexcept
  {
    return m_mode == Mode::WindUp && m_modeSeconds >= AIM_SECONDS && !HasGuidedBolts();
  }

  float Raider::CastFraction() const noexcept
  {
    return m_mode == Mode::WindUp ? std::min(m_modeSeconds / WindUpSeconds(), 1.0F) : 0.0F;
  }

  void XM_CALLCONV Raider::Push(FXMVECTOR _velocity) noexcept
  {
    if (!IsAttacking())
    {
      XMStoreFloat2(&m_ship.velocity, XMVectorAdd(XMLoadFloat2(&m_ship.velocity), _velocity));
    }
  }

  void Raider::MakeRoom(std::span<const Body> _others, std::span<const Rock> _solids) noexcept
  {
    if (!IsAttacking())
    {
      KeepOff(m_ship, m_ship.position, RADIUS_UNITS, _others, _solids);
    }
  }

  std::optional<DangerMark> Raider::Danger(std::span<const Rock> _rocks) const noexcept
  {
    const bool isMarked = IsAimFixed();
    if (HasGuidedBolts() || (!isMarked && m_mode != Mode::Charge && m_mode != Mode::Volley))
    {
      return std::nullopt;
    }
    const bool isRam = m_kind == RaiderKind::Ram;
    const XMVECTOR here = XMLoadFloat2(&m_ship.position);
    const XMVECTOR nose = DirectionOf(m_ship.headingRadians);
    DangerMark mark;
    mark.from = m_ship.position;
    mark.headingRadians = m_ship.headingRadians;
    mark.halfWidthUnits = isRam ? RADIUS_UNITS : BOLT_HALF_WIDTH_UNITS;
    mark.progress = isMarked ? std::min((m_modeSeconds - AIM_SECONDS) / MARKED_SECONDS, 1.0F) : 1.0F;
    const float reach =
      isRam ? m_chargeUnits - (m_mode == Mode::Charge ? m_modeSeconds * CHARGE_UNITS_PER_SECOND : 0.0F) : BOLT_REACH_UNITS;
    mark.lengthUnits = ReachUntilRock(here, nose, isRam ? RADIUS_UNITS : 0.0F, reach, _rocks) + (isRam ? RADIUS_UNITS : 0.0F);
    return mark;
  }

  void Raider::Enter(Mode _mode) noexcept
  {
    m_mode = _mode;
    m_modeSeconds = 0.0F;
  }

  XMFLOAT2 Raider::PatrolPlace() const noexcept
  {
    return m_round[m_patrolIndex];
  }

  bool Raider::StepNotice(const RaiderSenses& _senses) noexcept
  {
    m_unseenSeconds = _senses.isTargetSeen ? 0.0F : m_unseenSeconds + TICK_SECONDS;
    if (IsRoused())
    {
      if (m_unseenSeconds > FORGET_SECONDS && !IsAttacking() && !IsOpen())
      {
        m_noticeFraction = 0.0F;
        m_hasMemory = false;
        m_hasHeard = false;
        m_hasCalled = false;
        m_hasRock = false;
        Enter(Mode::Search);
      }
      return false;
    }
    const float factor = _senses.isTargetHot || m_hasHeard ? NOTICE_FACTOR : 1.0F;
    const float step = TICK_SECONDS / NOTICE_SECONDS * (_senses.isTargetSeen ? factor : -DOUBT_FACTOR);
    m_noticeFraction = std::clamp(m_noticeFraction + step, 0.0F, 1.0F);
    return _senses.isTargetSeen && !IsRoused();
  }

  bool Raider::Step(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack)
  {
    const bool isWatching = StepNotice(_senses);
    if (_senses.isTargetSeen && !isWatching)
    {
      m_memory = _senses.targetPosition;
      m_hasMemory = true;
    }
    m_warmSeconds = std::max(0.0F, m_warmSeconds - TICK_SECONDS);
    m_sinceHitSeconds += TICK_SECONDS;
    m_warmSeconds = m_isGuard ? std::max(m_warmSeconds, TICK_SECONDS) : m_warmSeconds; // It is at home and hides from nobody.
    m_callSeconds = std::max(0.0F, m_callSeconds - TICK_SECONDS);
    if (m_burnSeconds > 0.0F)
    {
      // What burns is warm, so it cannot hide.
      m_burnSeconds = std::max(0.0F, m_burnSeconds - TICK_SECONDS);
      m_hull -= m_burnDamagePerSecond * TICK_SECONDS;
      m_warmSeconds = std::max(m_warmSeconds, TICK_SECONDS);
    }
    else if (IsAlive() && !IsRoused() && m_mode != Mode::Flee)
    {
      Mend(m_fullHull * RECOVER_PER_SECOND * TICK_SECONDS);
    }

    bool fires = false;
    FlightInput input;
    const bool runsFromDaze = m_mode == Mode::Dazed && _senses.hidingPlace.has_value() && WantsToFlee(_senses);
    if (m_mode == Mode::Dazed && !runsFromDaze)
    {
      m_modeSeconds -= TICK_SECONDS;
      if (m_modeSeconds <= 0.0F)
      {
        Enter(m_kind == RaiderKind::Ram ? Mode::Search : Mode::Attack);
      }
    }
    else if (isWatching)
    {
      const XMVECTOR here = XMLoadFloat2(&m_ship.position);
      input = TurnOnly(TurnTowards(m_ship.headingRadians, XMVectorSubtract(XMLoadFloat2(&_senses.targetPosition), here)));
    }
    else if (m_mode == Mode::WindUp)
    {
      input = StepWindUp(_senses);
    }
    else if (m_mode == Mode::Flee || WantsToFlee(_senses))
    {
      input = StepFlee(_senses, _rocks);
    }
    else if (WaitsForTarget(_senses))
    {
      const XMVECTOR here = XMLoadFloat2(&m_ship.position);
      input = TurnOnly(TurnTowards(m_ship.headingRadians, XMVectorSubtract(XMLoadFloat2(&m_memory), here)));
    }
    else
    {
      input = m_kind == RaiderKind::Ram ? StepRam(_senses, _rocks, _mayAttack) : StepLurker(_senses, _rocks, _mayAttack, fires);
    }
    const XMFLOAT2 before = m_ship.position;
    if (m_mode == Mode::Charge)
    {
      // A charge is a straight line. Whoever steps aside is safe, and the rocks are not.
      const XMVECTOR velocity = XMVectorScale(DirectionOf(m_ship.headingRadians), CHARGE_UNITS_PER_SECOND);
      XMStoreFloat2(&m_ship.velocity, velocity);
      XMStoreFloat2(&m_ship.position, XMVectorMultiplyAdd(velocity, XMVectorReplicate(TICK_SECONDS), XMLoadFloat2(&m_ship.position)));
      m_ship.isThrusting = true;
    }
    else if (m_mode == Mode::Volley || IsAimFixed())
    {
      m_ship.velocity = {};
      m_ship.turnRateRadiansPerSecond = 0.0F;
      m_ship.isThrusting = false;
    }
    else
    {
      FlightTuning tuning = m_tuning;
      if (m_mode == Mode::Flee)
      {
        tuning.maxSpeedUnitsPerSecond = m_isRunningHome ? RUN_HOME_UNITS_PER_SECOND : FLEE_UNITS_PER_SECOND;
      }
      StepFlight(m_ship, input, tuning, TICK_SECONDS);
    }
    const bool hasTouchedRock = PushOutOfRocks(m_ship, before, RADIUS_UNITS, _rocks);
    if (hasTouchedRock && m_mode == Mode::Charge)
    {
      m_hull -= ROCK_DAMAGE * LevelFactor(m_level);
      Daze(DAZED_AFTER_ROCK_SECONDS);
    }

    if (m_ship.isThrusting)
    {
      m_warmSeconds = std::max(m_warmSeconds, WARM_AFTER_THRUST_SECONDS);
    }
    if (fires || (HasGuidedBolts() && m_mode == Mode::WindUp))
    {
      m_warmSeconds = WARM_AFTER_SHOT_SECONDS; // While it prepares as well, or nobody could see it coming.
    }
    return fires;
  }

  bool Raider::WantsToFlee(const RaiderSenses& _senses) const noexcept
  {
    if (_senses.hidingPlace.has_value())
    {
      return m_mode != Mode::Flee && !m_isGuard && !IsAttacking() && HullFraction() < RUN_HOME_BELOW_HULL;
    }
    return !m_hasFled && !IsAttacking() && HullFraction() < FLEE_BELOW_HULL;
  }

  bool Raider::WaitsForTarget(const RaiderSenses& _senses) const noexcept
  {
    const bool isFree = m_mode == Mode::Search || m_mode == Mode::Attack;
    return isFree && !_senses.isTargetSeen && IsRoused() && m_hasMemory && m_unseenSeconds < WAIT_SECONDS &&
           DistanceBetween(XMLoadFloat2(&m_ship.position), XMLoadFloat2(&m_memory)) < WAIT_UNITS;
  }

  FlightInput Raider::StepFlee(const RaiderSenses& _senses, std::span<const Rock> _rocks) noexcept
  {
    if (m_mode != Mode::Flee)
    {
      m_hasFled = true;
      m_isRunningHome = _senses.hidingPlace.has_value();
      m_burnSeconds = m_isRunningHome ? 0.0F : m_burnSeconds; // The fire must not decide whether it gets away.
      Enter(Mode::Flee);
    }
    if (m_isRunningHome)
    {
      if (_senses.hidingPlace.has_value())
      {
        return Steer(*_senses.hidingPlace, _rocks);
      }
      m_isRunningHome = false; // Nobody needs to see that any more.
    }
    m_modeSeconds += TICK_SECONDS;
    if (m_modeSeconds >= FLEE_SECONDS)
    {
      Enter(m_kind == RaiderKind::Ram ? Mode::Search : Mode::Attack);
      return {};
    }
    if (_senses.helperPosition.has_value())
    {
      return SteerTowards(m_ship, XMLoadFloat2(&*_senses.helperPosition), _rocks);
    }
    constexpr float AHEAD_UNITS = 200.0F;
    const XMVECTOR here = XMLoadFloat2(&m_ship.position);
    const XMVECTOR away = XMVector2Normalize(XMVectorSubtract(here, XMLoadFloat2(&m_memory)));
    return SteerTowards(m_ship, XMVectorMultiplyAdd(away, XMVectorReplicate(AHEAD_UNITS), here), _rocks);
  }

  FlightInput Raider::StepWindUp(const RaiderSenses& _senses) noexcept
  {
    const bool isRam = m_kind == RaiderKind::Ram;
    m_modeSeconds += TICK_SECONDS;
    if (HasGuidedBolts() && !_senses.isTargetSeen)
    {
      // Out of sight behind a rock, or too cold to be seen: there is nothing to aim at, so it has to start again.
      Enter(Mode::Attack);
      return {};
    }
    if (m_modeSeconds >= WindUpSeconds())
    {
      m_shotsLeft = SHOTS_PER_VOLLEY;
      m_shotSeconds = 0.0F;
      Enter(isRam ? Mode::Charge : Mode::Volley);
      return {};
    }
    if (IsAimFixed() || !_senses.isTargetSeen)
    {
      return TurnOnly(0.0F);
    }
    // Until the mark appears, and from then on it does not change.
    m_chargeUnits = std::max(CHARGE_LEAST_UNITS,
                             DistanceBetween(XMLoadFloat2(&m_ship.position), XMLoadFloat2(&_senses.targetPosition)) + CHARGE_PAST_UNITS);
    const float speed = isRam ? CHARGE_UNITS_PER_SECOND : BOLT_UNITS_PER_SECOND;
    return TurnOnly(TurnTowards(m_ship.headingRadians, LeadOf(m_ship, _senses, speed)));
  }

  FlightInput Raider::StepRam(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack) noexcept
  {
    const XMVECTOR here = XMLoadFloat2(&m_ship.position);
    if (m_mode == Mode::Charge)
    {
      m_modeSeconds += TICK_SECONDS;
      if (m_modeSeconds * CHARGE_UNITS_PER_SECOND >= m_chargeUnits)
      {
        Daze(DAZED_AFTER_CHARGE_SECONDS);
      }
      return {};
    }

    if (_senses.isTargetSeen)
    {
      const XMVECTOR target = XMLoadFloat2(&_senses.targetPosition);
      const float turn = TurnTowards(m_ship.headingRadians, XMVectorSubtract(target, here));
      if (DistanceBetween(here, target) < CHARGE_RANGE_UNITS && std::abs(turn) < CHARGE_ARC_RADIANS)
      {
        if (_mayAttack)
        {
          Enter(Mode::WindUp);
        }
        return TurnOnly(turn);
      }
      if (DistanceBetween(here, target) < CHARGE_RANGE_UNITS)
      {
        return TurnOnly(turn); // On the spot. Flying on, it would circle a target that is near and never point at it.
      }
      return Steer(_senses.targetPosition, _rocks);
    }
    const XMFLOAT2 goal = m_hasMemory ? m_memory : PatrolPlace();
    if (DistanceBetween(here, XMLoadFloat2(&goal)) < ARRIVED_UNITS)
    {
      m_patrolIndex = m_hasMemory ? m_patrolIndex : (m_patrolIndex + 1) % ROUND.size();
      m_hasMemory = false;
    }
    return Steer(goal, _rocks);
  }

  void Raider::ChooseRock(std::span<const Rock> _rocks) noexcept
  {
    // Near itself, and about a shot away from where it last knew the target. Never the same rock twice in a row.
    float bestScore = 0.0F;
    std::size_t best = _rocks.size();
    for (std::size_t i = 0; i < _rocks.size(); ++i)
    {
      if (_rocks[i].isHull || _rocks[i].radiusUnits < HIDING_ROCK_RADIUS_UNITS || (m_hasRock && i == m_rockIndex))
      {
        continue;
      }
      const XMVECTOR center = XMLoadFloat2(&_rocks[i].position);
      float score = DistanceBetween(center, XMLoadFloat2(&m_ship.position));
      const XMFLOAT2 interest = m_hasMemory ? m_memory : PatrolPlace();
      const float wantedUnits = !m_hasMemory ? POST_ROCK_UNITS : LURKER_RANGE_UNITS;
      score += std::abs(DistanceBetween(center, XMLoadFloat2(&interest)) - wantedUnits);
      if (best == _rocks.size() || score < bestScore)
      {
        best = i;
        bestScore = score;
      }
    }
    m_hasRock = best < _rocks.size();
    m_rockIndex = m_hasRock ? best : 0;
  }

  FlightInput Raider::StepBehindRock(std::span<const Rock> _rocks) const noexcept
  {
    if (m_isPatrolling)
    {
      return Steer(PatrolPlace(), _rocks);
    }
    if (m_isGuard)
    {
      // It waits beside its way, and looks along it.
      const XMVECTOR post = XMLoadFloat2(&m_round[0]);
      const XMVECTOR here = XMLoadFloat2(&m_ship.position);
      return DistanceBetween(here, post) > ARRIVED_UNITS
               ? Steer(m_round[0], _rocks)
               : TurnOnly(TurnTowards(m_ship.headingRadians, XMVectorSubtract(XMLoadFloat2(&m_round[1]), here)));
    }
    if (!m_hasRock)
    {
      return TurnOnly(0.0F);
    }
    // Behind means: with the rock between itself and where the target was last.
    const Rock& rock = _rocks[m_rockIndex];
    const XMVECTOR center = XMLoadFloat2(&rock.position);
    const XMVECTOR here = XMLoadFloat2(&m_ship.position);
    const XMVECTOR away = XMVector2Normalize(XMVectorSubtract(center, XMLoadFloat2(&m_memory)));
    const XMVECTOR spot = XMVectorMultiplyAdd(away, XMVectorReplicate(rock.radiusUnits + RADIUS_UNITS + HIDING_GAP_UNITS), center);
    constexpr float CLOSE_ENOUGH_UNITS = 22.0F;
    if (DistanceBetween(here, spot) < CLOSE_ENOUGH_UNITS)
    {
      return TurnOnly(TurnTowards(m_ship.headingRadians, XMVectorSubtract(XMLoadFloat2(&m_memory), here)));
    }
    return SteerTowards(m_ship, spot, _rocks);
  }

  FlightInput Raider::StepLurker(const RaiderSenses& _senses, std::span<const Rock> _rocks, bool _mayAttack, bool& _fires) noexcept
  {
    const XMVECTOR here = XMLoadFloat2(&m_ship.position);
    m_modeSeconds += TICK_SECONDS;
    m_shotSeconds = std::max(0.0F, m_shotSeconds - TICK_SECONDS);
    if (!m_hasRock)
    {
      ChooseRock(_rocks);
    }

    if (m_mode == Mode::Volley)
    {
      if (m_shotSeconds <= 0.0F)
      {
        _fires = true;
        m_shotSeconds = SHOT_INTERVAL_SECONDS;
        --m_shotsLeft;
      }
      if (m_shotsLeft == 0)
      {
        Daze(DAZED_AFTER_VOLLEY_SECONDS);
      }
      return {};
    }

    if (m_isPatrolling && DistanceBetween(here, XMLoadFloat2(&m_round[m_patrolIndex])) < ARRIVED_UNITS)
    {
      m_patrolIndex = (m_patrolIndex + 1) % ROUND.size();
    }
    if (m_mode != Mode::Attack)
    {
      if (_senses.isTargetSeen || m_hasMemory)
      {
        Enter(Mode::Attack);
      }
      else if (m_modeSeconds > MOVE_ON_SECONDS)
      {
        // Nobody came. It moves on, and is warm on the way, or a commander who waits as well would wait forever.
        m_patrolIndex = (m_patrolIndex + 1) % ROUND.size();
        ChooseRock(_rocks);
        Enter(Mode::Search);
      }
      return StepBehindRock(_rocks);
    }

    if (!_senses.isTargetSeen && DistanceBetween(here, XMLoadFloat2(&m_memory)) < ARRIVED_UNITS)
    {
      m_hasMemory = false; // Nobody is where it last saw somebody, so it goes back to its rocks.
      ChooseRock(_rocks);
      Enter(Mode::Search);
      return StepBehindRock(_rocks);
    }
    // It comes to its target and stays there. What decides the fight is what both do, and not who can still see whom.
    const float distance = DistanceBetween(here, XMLoadFloat2(&_senses.targetPosition));
    m_isClose = _senses.isTargetSeen && distance < (m_isClose ? LURKER_RANGE_UNITS : LURKER_CLOSE_UNITS);
    if (!m_isClose)
    {
      return Steer(m_memory, _rocks);
    }
    const float turn = TurnTowards(m_ship.headingRadians, LeadOf(m_ship, _senses, BOLT_UNITS_PER_SECOND));
    if (std::abs(turn) < LURKER_ARC_RADIANS && _mayAttack && m_modeSeconds > REST_SECONDS)
    {
      Enter(Mode::WindUp);
    }
    return TurnOnly(turn);
  }

} // namespace Game
