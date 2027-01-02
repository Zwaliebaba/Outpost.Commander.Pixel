#include "pch.h"

#include "CombatShip.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    // Every number of the ship and its guns. Starting values, meant to be changed while playing.
    // Of the shield and the hull at level 1. A stronger one fills up in the same time.
    constexpr float SHIELD_PER_SECOND = 5.0F;
    constexpr float SHIELD_PAUSE_SECONDS = 4.0F;
    // The crew patches the hull by itself, as long as nobody hits it.
    constexpr float PATCH_PAUSE_SECONDS = 6.0F;
    constexpr float PATCH_PER_SECOND = 2.5F;

    // Heat is the one limit on everything that fights. What the guns cost is in Abilities.cpp.
    constexpr float FULL_HEAT = 100.0F;
    constexpr float COLD_BELOW = 25.0F;
    constexpr float HOT_ABOVE = 70.0F;
    constexpr float RECOVERED_BELOW = 25.0F;

    // By the finds in the hold: from faster than everything to a little slower than a Ram. The burst stays as it is, or no mark could be left.
    constexpr std::array<float, HOLD_SIZE + 1> HOLD_SPEED{1.0F, 0.912F, 0.824F, 0.706F, 0.588F};

    constexpr float TOWING_SPEED = 0.34F;   // Slower than every Raider.
    constexpr float TOWING_TURNING = 0.45F; // Nobody steps aside with this behind them.

    // The Ram is heavy. Together with its plates and half a shield it loses about as many fights as the Wren (Design/27-A-Ship-From-Scrap.md).
    constexpr float RAM_SPEED = 0.8F;
    constexpr float RAM_TURNING = 0.75F;
    constexpr std::array<float, OWN_SHIP_COUNT> SHIELD_OF_SHIP{1.0F, 0.5F, 0.0F};

    constexpr float PLATE_TURNING = 0.75F;
    constexpr float AFTERBURNER_SPEED = 1.25F;
    constexpr float TOWING_HEAT = 55.0F; // Warm and not hot, so the Heat store still hides it.
    constexpr float TOWING_HEAT_PER_SECOND = 20.0F;
    constexpr float AFTERBURNER_HEAT_PER_SECOND = 5.0F; // While it burns. Cannot overheat a ship by itself.
    constexpr float DEEP_SHIELD = 40.0F;                // Not a factor: together with a high skill that would be worth more than a level.

    constexpr float BURST_LASTS_SECONDS = 0.2F;
    constexpr float BURST_AGAIN_SECONDS = 0.5F;
    constexpr float BURST_UNITS_PER_SECOND = 420.0F;
    constexpr float BURST_HEAT = 16.0F;

    void StartBurst(CombatShip& _ship, const FlightInput& _input) noexcept
    {
      const XMVECTOR nose = DirectionOf(_ship.flight.headingRadians);
      const float forward = (_input.thrust ? 1.0F : 0.0F) - (_input.brake || _input.reverse ? 1.0F : 0.0F);
      const float aside = (_input.slideRight ? 1.0F : 0.0F) - (_input.slideLeft ? 1.0F : 0.0F);
      // Without a direction it goes backwards, away from what the nose points at.
      const float along = forward == 0.0F && aside == 0.0F ? -1.0F : forward;
      const XMVECTOR wanted = XMVectorMultiplyAdd(nose, XMVectorReplicate(along), XMVectorScale(XMVector2Orthogonal(nose), aside));
      XMStoreFloat2(&_ship.burstVelocity, XMVectorScale(XMVector2Normalize(wanted), BURST_UNITS_PER_SECOND));
      _ship.burstSeconds = BURST_LASTS_SECONDS;
      _ship.sinceBurstSeconds = 0.0F;
      AddHeat(_ship, BURST_HEAT);
    }

  } // namespace

  FlightTuning TuningOf(const CombatShip& _ship) noexcept
  {
    FlightTuning tuning;
    const float speed = HOLD_SPEED[std::min(_ship.holdCount, HOLD_SIZE)] * (_ship.isTowing ? TOWING_SPEED : 1.0F) *
                        (_ship.kind == OwnShip::Wren ? 1.0F : RAM_SPEED);
    tuning.maxSpeedUnitsPerSecond *= speed * (_ship.fitted.Has(FindKind::Afterburner) ? AFTERBURNER_SPEED : 1.0F);
    tuning.reverseUnitsPerSecond *= speed;
    tuning.slideUnitsPerSecond *= speed;
    tuning.thrustUnitsPerSecondSquared *= speed;
    tuning.slideUnitsPerSecondSquared *= speed;
    tuning.turnRadiansPerSecond *= _ship.fitted.Has(FindKind::Plate) ? PLATE_TURNING : 1.0F;
    tuning.turnRadiansPerSecond *= _ship.isTowing ? TOWING_TURNING : 1.0F;
    tuning.turnRadiansPerSecond *= _ship.kind == OwnShip::Wren ? 1.0F : RAM_TURNING;
    return tuning;
  }

  void EjectPod(CombatShip& _ship) noexcept
  {
    const CombatShip lost = _ship;
    _ship = {};
    _ship.isPod = true;
    _ship.jumpSeconds = CombatShip::POD_JUMP_SECONDS;
    _ship.sector = lost.sector;
    _ship.flight.position = lost.flight.position;
    _ship.flight.headingRadians = lost.flight.headingRadians;
    XMStoreFloat2(&_ship.flight.velocity, XMVectorScale(DirectionOf(lost.flight.headingRadians), TuningOf(_ship).maxSpeedUnitsPerSecond));
    _ship.sinceHurtSeconds = lost.sinceHurtSeconds;
    _ship.sinceShotSeconds = lost.sinceShotSeconds; // Starting over, they would sound like a shot and a burst.
    _ship.sinceBurstSeconds = lost.sinceBurstSeconds;
    _ship.progress = lost.progress;
    _ship.hull = _ship.FullHull(); // Nothing hurts a pod.
    _ship.shield = _ship.FullShield();
  }

  float RepairWaitSeconds(const CombatShip& _ship) noexcept
  {
    return std::max(0.0F, REPAIR_QUIET_SECONDS - std::min(_ship.sinceShotSeconds, _ship.sinceHurtSeconds));
  }

  void AddHeat(CombatShip& _ship, float _heat) noexcept
  {
    _ship.heat = std::min(FULL_HEAT, _ship.heat + _heat);
    _ship.isOverheated = _ship.isOverheated || _ship.heat >= FULL_HEAT;
  }

  void Cool(CombatShip& _ship, float _heatPerSecond) noexcept
  {
    _ship.heat = std::max(0.0F, _ship.heat - _heatPerSecond * TICK_SECONDS);
    _ship.isOverheated = _ship.isOverheated && _ship.heat > RECOVERED_BELOW;
  }

  void StepShipFlight(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _solids,
                      std::span<const Body> _bodies) noexcept
  {
    constexpr float TOO_CLOSE_UNITS = 6.0F; // The place is the ship itself, which says nothing about a direction.
    FlightInput input = _command.input;
    // Without a key it stands still within a second. A fight needs a ship that keeps something in front of it.
    input.brake = input.brake || !(input.thrust || input.reverse || input.slideLeft || input.slideRight);
    if (_command.work)
    {
      input = {.brake = true};
    }
    const XMVECTOR toPlace = ShortestWay(XMLoadFloat2(&_ship.flight.position), XMLoadFloat2(&_command.aimPosition));
    const bool hasDirection = XMVectorGetX(XMVector2Length(toPlace)) > TOO_CLOSE_UNITS;
    input.turn = hasDirection ? TurnFor(TurnTowards(_ship.flight.headingRadians, toPlace)) : 0.0F;

    _ship.jumpSeconds = std::max(0.0F, _ship.jumpSeconds - TICK_SECONDS);
    _ship.sinceBurstSeconds += TICK_SECONDS;
    if (_command.burst && !_ship.isPod && !_ship.isTowing && _ship.sinceBurstSeconds >= BURST_AGAIN_SECONDS)
    {
      StartBurst(_ship, _command.input);
    }
    const XMFLOAT2 before = _ship.flight.position;
    StepFlight(_ship.flight, input, TuningOf(_ship), TICK_SECONDS);
    if (_ship.burstSeconds > 0.0F)
    {
      _ship.burstSeconds -= TICK_SECONDS;
      const XMVECTOR extra = XMVectorSubtract(XMLoadFloat2(&_ship.burstVelocity), XMLoadFloat2(&_ship.flight.velocity));
      XMStoreFloat2(&_ship.flight.position,
                    XMVectorMultiplyAdd(extra, XMVectorReplicate(TICK_SECONDS), XMLoadFloat2(&_ship.flight.position)));
      _ship.flight.velocity = _ship.burstVelocity;
    }
    PushOutOfRocks(_ship.flight, before, CombatShip::RADIUS_UNITS, _solids);
    KeepOff(_ship.flight, before, CombatShip::RADIUS_UNITS, _bodies, _solids);
    SettleIn(_ship.sector, _ship.flight.position);

    if (_ship.IsPulling(_command))
    {
      AddHeat(_ship, TOWING_HEAT_PER_SECOND * TICK_SECONDS);
    }
    if (input.thrust && _ship.fitted.Has(FindKind::Afterburner))
    {
      AddHeat(_ship, AFTERBURNER_HEAT_PER_SECOND * TICK_SECONDS);
    }

    _ship.sinceHurtSeconds += TICK_SECONDS;
    _ship.shield = std::min(_ship.shield, _ship.FullShield()); // Whatever was taken into the hold needs its part at once.
    if (_ship.sinceHurtSeconds > SHIELD_PAUSE_SECONDS && !_ship.fitted.Has(FindKind::DeepShield))
    {
      _ship.shield =
        std::min(_ship.FullShield(), _ship.shield + SHIELD_PER_SECOND * SkillFactor(_ship.progress, Skill::Shields) * TICK_SECONDS);
    }
    if (_ship.sinceHurtSeconds > PATCH_PAUSE_SECONDS)
    {
      _ship.hull = std::min(_ship.FullHull(), _ship.hull + PATCH_PER_SECOND * LevelFactor(_ship.progress.level) * TICK_SECONDS);
    }
  }

  Body BodyOf(const XMFLOAT2& _position, bool _isThrusting, bool _isInRegion) noexcept
  {
    const float fromDock = XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_position), XMLoadFloat2(&DOCK_PLACE))));
    return {.position = _position,
            .radiusUnits = CombatShip::RADIUS_UNITS,
            .isPushedAside = !_isThrusting && _isInRegion && fromDock < DOCK_RADIUS_UNITS + CombatShip::RADIUS_UNITS};
  }

  bool HasAnyKey(const BattleCommand& _command) noexcept
  {
    const FlightInput& input = _command.input;
    return _command.pressedAbility != Ability::None || _command.fire || _command.burst || _command.work || input.thrust || input.brake ||
           input.reverse || input.slideLeft || input.slideRight;
  }

  BattleCommand CommandInStation(const BattleCommand& _command, const ShipState& _ship) noexcept
  {
    BattleCommand command;
    XMStoreFloat2(&command.aimPosition, XMVectorAdd(XMLoadFloat2(&_ship.position), DirectionOf(_ship.headingRadians)));
    command.story = _command.story;
    command.changedFind = _command.changedFind;
    return command;
  }

  float CombatShip::FullHull() const noexcept
  {
    return FIRST_HULL * LevelFactor(progress.level);
  }

  float CombatShip::FullShield() const noexcept
  {
    return WholeShield() * ShieldLeft(holdCount);
  }

  float CombatShip::WholeShield() const noexcept
  {
    const float shieldOfWren =
      FIRST_SHIELD * SkillFactor(progress, Skill::Shields) + (fitted.Has(FindKind::DeepShield) ? DEEP_SHIELD : 0.0F);
    return shieldOfWren * SHIELD_OF_SHIP[static_cast<std::size_t>(kind)];
  }

  float CombatShip::HullFraction() const noexcept
  {
    return std::max(hull, 0.0F) / FullHull();
  }

  float CombatShip::ShieldFraction() const noexcept
  {
    const float whole = WholeShield();
    return whole > 0.0F ? shield / whole : 0.0F;
  }

  float CombatShip::HeatFraction() const noexcept
  {
    return heat / FULL_HEAT;
  }

  HeatState CombatShip::Heat() const noexcept
  {
    if (heat >= HOT_ABOVE)
    {
      return HeatState::Hot;
    }
    return heat < COLD_BELOW ? HeatState::Cold : HeatState::Warm;
  }

  float CombatShip::SeenFromUnits() const noexcept
  {
    constexpr std::array<float, 3> UNITS{SEEN_COLD_UNITS, SEEN_WARM_UNITS, SEEN_HOT_UNITS}; // By HeatState.
    constexpr float RADIATOR_SHOWS = 1.35F;                                                 // With the radiator on its back.
    return UNITS[static_cast<std::size_t>(ShownHeat())] * (fitted.Has(FindKind::Radiator) ? RADIATOR_SHOWS : 1.0F);
  }

  bool CombatShip::IsPulling(const BattleCommand& _command) const noexcept
  {
    return isTowing && _command.input.thrust && heat < TOWING_HEAT;
  }

  HeatState CombatShip::ShownHeat() const noexcept
  {
    const HeatState real = Heat();
    return real == HeatState::Warm && fitted.Has(FindKind::HeatStore) ? HeatState::Cold : real;
  }

  bool CombatShip::IsStill() const noexcept
  {
    constexpr float STILL_BELOW = 20.0F; // Units per second.
    return XMVectorGetX(XMVector2Length(XMLoadFloat2(&flight.velocity))) < STILL_BELOW;
  }

} // namespace Game
