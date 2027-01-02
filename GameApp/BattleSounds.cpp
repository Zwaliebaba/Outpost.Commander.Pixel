#include "pch.h"

#include "BattleSounds.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    // Ages arrive in steps, and a correction from the server moves them a little. Within this, two ages are of the same thing.
    constexpr float SAME_AGE_SECONDS = 0.07F;

    // Each ship has its own engine sound.
    constexpr std::uint32_t OWN_ENGINE_KEY = 0;
    constexpr std::uint32_t FIRST_RAIDER_KEY = 1;
    constexpr std::uint32_t FIRST_FRIEND_KEY = 100;

    /// Everything flies at one level. The world grows to the lower right and to the lower left of the screen, seen from above, and that is
    /// the mirror image of the axes that the ears use.
    constexpr XMFLOAT3 InSpace(const XMFLOAT2& _place) noexcept
    {
      return {_place.x, 0.0F, -_place.y};
    }

    float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
    }

    /// Whether something happened again, by the time since it last did. That time grows, unless it started over.
    bool HasStartedOver(float _before, float _now, float _frameSeconds) noexcept
    {
      constexpr float SLACK_SECONDS = 0.05F; // A correction from the server can turn the time back by a few ticks.
      return _now < _before + std::min(_frameSeconds, SLACK_SECONDS) - SLACK_SECONDS;
    }

    /// Where a shot left the gun, if it flew straight.
    XMFLOAT2 OriginOf(const Shot& _shot) noexcept
    {
      XMFLOAT2 origin;
      XMStoreFloat2(
        &origin, XMVectorMultiplyAdd(XMLoadFloat2(&_shot.velocity), XMVectorReplicate(-_shot.ageSeconds), XMLoadFloat2(&_shot.position)));
      return origin;
    }

    SoundId SoundOf(ShotKind _kind) noexcept
    {
      constexpr std::array<SoundId, 4> SOUNDS{SoundId::CannonShot, SoundId::LanceShot, SoundId::BurnerLaunch, SoundId::RaiderShot};
      return SOUNDS[static_cast<std::size_t>(_kind)];
    }

  } // namespace

  std::span<const Neuron::SoundCue> BattleSounds::Listen(const BattleSnapshot& _state, float _frameSeconds)
  {
    m_cues.clear();
    AddLoops(_state);
    if (m_before.has_value())
    {
      AddOwnShip(_state, *m_before, _frameSeconds);
      AddShotsOfOthers(_state, *m_before, _frameSeconds);
      AddMarks(_state, *m_before);
      AddStation(_state, *m_before);
      AddVictory(_state, *m_before);
      AddBursts(_state, *m_before, _frameSeconds);
    }
    m_before = _state;
    return m_cues;
  }

  Neuron::SoundListener BattleSounds::ListenerOf(const BattleSnapshot& _state) noexcept
  {
    constexpr float DIAGONAL = 0.70710678F; // Up the screen is as much -X as -Y in the world.
    Neuron::SoundListener listener;
    listener.position = InSpace(_state.ship.flight.position);
    listener.front = InSpace({-DIAGONAL, -DIAGONAL});
    return listener;
  }

  void BattleSounds::Add(SoundId _sound, const XMFLOAT2& _place, float _volume, float _pitch, std::uint32_t _sourceKey)
  {
    m_cues.push_back({.soundIndex = static_cast<std::uint32_t>(_sound),
                      .position = InSpace(_place),
                      .volume = _volume,
                      .pitch = _pitch,
                      .sourceKey = _sourceKey});
  }

  void BattleSounds::AddLoops(const BattleSnapshot& _state)
  {
    constexpr float RAM_PITCH = 0.7F;
    constexpr float LURKER_PITCH = 1.35F;
    const CombatShip& ship = _state.ship;
    const bool isInside = _state.isDocked && _state.story.power == Power::Full;
    Add(isInside ? SoundId::StationInside : SoundId::SpaceBackground, ship.flight.position);
    if (_state.outcome != Outcome::Lost)
    {
      if (ship.flight.isThrusting)
      {
        Add(SoundId::Engine, ship.flight.position, 1.0F, ship.kind == OwnShip::Wren || ship.isPod ? 1.0F : RAM_PITCH, OWN_ENGINE_KEY);
      }
    }
    for (std::uint32_t i = 0; i < RAIDER_COUNT; ++i)
    {
      // Only what can be seen can be heard, or the ears would find what the scanner cannot.
      const Contact& contact = _state.contacts[i];
      if (contact.state == ContactState::Seen && contact.isThrusting)
      {
        Add(SoundId::Engine, contact.position, 1.0F, contact.kind == RaiderKind::Ram ? RAM_PITCH : LURKER_PITCH, FIRST_RAIDER_KEY + i);
      }
    }
    for (std::uint32_t i = 0; i < _state.friends.size(); ++i)
    {
      if (_state.friends[i].isThrusting)
      {
        Add(SoundId::Engine, _state.friends[i].position, 1.0F, 1.0F, FIRST_FRIEND_KEY + i);
      }
    }
  }

  void BattleSounds::AddOwnShip(const BattleSnapshot& _state, const BattleSnapshot& _before, float _frameSeconds)
  {
    // The ship itself says what it did, at once, because the client plays it on without waiting for the server.
    const CombatShip& ship = _state.ship;
    const CombatShip& before = _before.ship;
    const XMFLOAT2& here = ship.flight.position;
    if (HasStartedOver(before.sinceShotSeconds, ship.sinceShotSeconds, _frameSeconds))
    {
      const SoundId gun = ship.abilities.last == Ability::Lance ? SoundId::LanceShot : SoundId::CannonShot;
      Add(ship.abilities.last == Ability::Burner ? SoundId::BurnerLaunch : gun, here);
    }
    // Two that have no shot: they sound like the burst, one deep and one high.
    constexpr float STARTED_SECONDS = 1.0F; // A correction does not add this much.
    if (ship.abilities.ventSeconds > before.abilities.ventSeconds + STARTED_SECONDS)
    {
      Add(SoundId::Dodge, here, 1.0F, 0.6F);
    }
    if (ship.abilities.jamSeconds > before.abilities.jamSeconds + STARTED_SECONDS)
    {
      Add(SoundId::Dodge, here, 1.0F, 1.6F);
    }
    if (before.isPod && !ship.isPod)
    {
      Add(SoundId::Dodge, here, 1.0F, 0.4F); // The jump home.
    }
    bool isMovedAtHome = false; // One sound, also when one find makes place for another.
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const FindState now = _state.finds[i].state;
      const FindState then = _before.finds[i].state;
      if (now == FindState::Carried && then != now)
      {
        AddRecovered(here);
      }
      const bool wasAtHome = then == FindState::Stored || then == FindState::Fitted; // Bringing it home has the sound of coming home.
      const bool isAtHome = now == FindState::Stored || now == FindState::Fitted;
      isMovedAtHome = isMovedAtHome || (isAtHome && wasAtHome && then != now);
    }
    if (isMovedAtHome)
    {
      Add(SoundId::Fitted, here);
    }
    if (HasStartedOver(before.sinceBurstSeconds, ship.sinceBurstSeconds, _frameSeconds))
    {
      Add(SoundId::Dodge, here);
    }
    if (ship.isOverheated && !before.isOverheated)
    {
      Add(SoundId::Overheated, here);
    }
    if (HasStartedOver(before.sinceHurtSeconds, ship.sinceHurtSeconds, _frameSeconds))
    {
      // From the side that was hit, which the flash shows. It is moved away from the ship, or nobody could hear the side.
      constexpr float FLASH_REACH_UNITS = 40.0F;
      constexpr float AWAY_UNITS = 60.0F;
      XMFLOAT2 place = here;
      float youngest = std::numeric_limits<float>::max();
      for (const Burst& burst : _state.bursts)
      {
        const float distance = DistanceBetween(burst.position, here);
        if (distance > 1.0F && distance < FLASH_REACH_UNITS && burst.ageSeconds < youngest)
        {
          youngest = burst.ageSeconds;
          const XMVECTOR side = XMVector2Normalize(XMVectorSubtract(XMLoadFloat2(&burst.position), XMLoadFloat2(&here)));
          XMStoreFloat2(&place, XMVectorMultiplyAdd(side, XMVectorReplicate(AWAY_UNITS), XMLoadFloat2(&here)));
        }
      }
      Add(SoundId::ShipHit, place);
    }
  }

  void BattleSounds::AddRecovered(const XMFLOAT2& _place)
  {
    // The cable that locks, and the chime that says it is yours.
    Add(SoundId::Taken, _place);
    Add(SoundId::Recovered, _place);
  }

  void BattleSounds::AddShotsOfOthers(const BattleSnapshot& _state, const BattleSnapshot& _before, float _frameSeconds)
  {
    constexpr float SAME_ORIGIN_UNITS = 25.0F;
    constexpr float TOO_OLD_SECONDS = 0.6F; // It was fired far away and only now comes near.
    for (const Shot& shot : _state.shots)
    {
      const XMFLOAT2 origin = OriginOf(shot);
      const bool isOld = std::ranges::any_of(_before.shots,
                                             [&](const Shot& _old)
                                             {
                                               const float age = _old.ageSeconds + _frameSeconds;
                                               return _old.kind == shot.kind && std::abs(age - shot.ageSeconds) < SAME_AGE_SECONDS &&
                                                      (shot.kind == ShotKind::Burner || // It turns, so its origin is not known.
                                                       DistanceBetween(OriginOf(_old), origin) < SAME_ORIGIN_UNITS);
                                             });
      if (isOld || shot.ageSeconds > TOO_OLD_SECONDS)
      {
        continue;
      }
      // The own shots were heard already. A shot belongs to whichever ship is nearest to where it came from.
      const float ownDistance = DistanceBetween(origin, _state.ship.flight.position);
      const bool isOfFriend =
        std::ranges::any_of(_state.friends, [&](const Friend& _friend) { return DistanceBetween(origin, _friend.position) < ownDistance; });
      if (shot.kind == ShotKind::Raider || isOfFriend)
      {
        Add(SoundOf(shot.kind), origin);
      }
    }
  }

  void BattleSounds::AddStation(const BattleSnapshot& _state, const BattleSnapshot& _before)
  {
    // One step at a time, as it happens in play. A story that is read from its file, or begins again, makes no sound.
    const Power now = _state.story.power;
    const Power before = _before.story.power;
    const XMFLOAT2& here = _state.ship.flight.position;
    constexpr float NEARLY_DONE = 0.5F; // Of the work, from outside.
    const bool isWorkDone = _before.workFraction > NEARLY_DONE;
    if (now == Power::Emergency && before == Power::Dark && isWorkDone)
    {
      Add(SoundId::Generator, here);
    }
    if (now == Power::BreakerAboard && before == Power::Emergency && isWorkDone)
    {
      AddRecovered(here);
    }
    if (now == Power::Full && before == Power::BreakerAboard && _state.isDocked)
    {
      // The switch, and then a relay for every lamp that StationView lights.
      Add(SoundId::StationLights, here);
      Add(SoundId::StationWakes, here);
    }
    else if (_state.isDocked && !_before.isDocked)
    {
      Add(SoundId::HomeSafe, here);
    }
    const SecondShip& ram = _state.story.secondShip;
    const SecondShip& ramBefore = _before.story.secondShip;
    if (ram.isIceAboard && !ramBefore.isIceAboard && isWorkDone)
    {
      AddRecovered(here);
    }
    if (_state.isDocked && _before.isDocked)
    {
      if (ram.Has(RamSection::Fuel) && !ramBefore.Has(RamSection::Fuel))
      {
        Add(SoundId::Generator, here); // The workshop runs again.
      }
      if (ram.isDone != ramBefore.isDone || ram.flown != ramBefore.flown)
      {
        Add(SoundId::Fitted, here);
      }
    }
  }

  void BattleSounds::AddVictory(const BattleSnapshot& _state, const BattleSnapshot& _before)
  {
    // Only the first Raider, for which BattleView holds the camera too.
    if (!HasSalvage(_state.scenario) || StepOf(_state.story) > StoryStep::ComeHome)
    {
      return;
    }
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      if (_state.contacts[i].state == ContactState::Destroyed && _before.contacts[i].state == ContactState::Seen)
      {
        Add(SoundId::Victory, _state.ship.flight.position);
      }
    }
  }

  void BattleSounds::AddMarks(const BattleSnapshot& _state, const BattleSnapshot& _before)
  {
    constexpr float SAME_PLACE_UNITS = 40.0F;
    for (const DangerMark& mark : _state.marks)
    {
      const bool isOld = std::ranges::any_of(_before.marks, [&](const DangerMark& _old)
                                             { return DistanceBetween(_old.from, mark.from) < SAME_PLACE_UNITS; });
      if (!isOld)
      {
        Add(SoundId::AttackWarning, mark.from);
      }
    }
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      // A volley that follows the ship has no mark, so it is heard when it is being prepared.
      const Contact& contact = _state.contacts[i];
      if (contact.kind == RaiderKind::Lurker && contact.castFraction > 0.0F && _before.contacts[i].castFraction <= 0.0F)
      {
        Add(SoundId::AttackWarning, contact.position);
      }
    }
  }

  void BattleSounds::AddBursts(const BattleSnapshot& _state, const BattleSnapshot& _before, float _frameSeconds)
  {
    constexpr float SAME_PLACE_UNITS = 2.0F; // They do not move, but arrive in steps.
    constexpr float EXPLOSION_FROM_UNITS = 25.0F;
    constexpr float LOUDEST_IMPACT_UNITS = 18.0F;
    for (const Burst& burst : _state.bursts)
    {
      const bool isOld = std::ranges::any_of(_before.bursts,
                                             [&](const Burst& _old)
                                             {
                                               return DistanceBetween(_old.position, burst.position) < SAME_PLACE_UNITS &&
                                                      std::abs(_old.ageSeconds + _frameSeconds - burst.ageSeconds) < SAME_AGE_SECONDS;
                                             });
      if (!isOld)
      {
        const bool isExplosion = burst.radiusUnits >= EXPLOSION_FROM_UNITS;
        const float volume = isExplosion ? 1.0F : std::min(burst.radiusUnits / LOUDEST_IMPACT_UNITS, 1.0F);
        Add(isExplosion ? SoundId::Explosion : SoundId::Impact, burst.position, volume);
      }
    }
  }

} // namespace Game
