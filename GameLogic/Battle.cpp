#include "pch.h"

#include "Battle.h"

#include "Abilities.h"
#include "Obstacles.h"
#include "Odds.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    // Every number of the fight. Starting values, meant to be changed while playing.
    constexpr float START_HEADING_RADIANS = -XM_PIDIV4; // To the right of the screen.
    // Beside each other. The first one is where a commander alone starts.
    constexpr std::array<XMFLOAT2, MAX_COMMANDERS> START_PLACES{{{0.0F, 0.0F}, {60.0F, 60.0F}, {60.0F, -60.0F}, {-60.0F, 60.0F}}};
    // Where a commander comes from who has never been here. The outpost comes into the picture on the way.
    constexpr XMFLOAT2 ARRIVAL_OFFSET{330.0F, 330.0F};
    constexpr float ARRIVAL_HEADING_RADIANS = -3.0F * XM_PIDIV4; // Up the screen, towards the dock.
    constexpr XMFLOAT2 RAM_START{360.0F, -240.0F};
    constexpr XMFLOAT2 CAMP_START{300.0F, -150.0F}; // Beside the Ram, on the way to the wreck. These two hear each other.
    // After the story the strong ones keep away from the station, so that nobody fights them from the dock.
    constexpr XMFLOAT2 FAR_CAMP_START{480.0F, -290.0F};
    constexpr XMFLOAT2 FAR_RAM_START{540.0F, -380.0F};
    constexpr XMFLOAT2 FAR_THIRD_START{-588.0F, -420.0F};
    constexpr XMFLOAT2 OTHER_START{-80.0F, 640.0F}; // For whoever would appear on the screen elsewhere.
    constexpr XMFLOAT2 LURKER_START{-190.0F, 330.0F};
    constexpr XMFLOAT2 SECOND_LURKER_START{-420.0F, -300.0F};

    constexpr float LANCE_PUSH_UNITS_PER_SECOND = 90.0F;
    constexpr float OPEN_FACTOR = 1.6F; // What a hit on an open Raider counts for.
    constexpr float SHOT_RADIUS_UNITS = 5.0F;

    constexpr float RAIDER_SHOT_DAMAGE = 6.0F; // It follows its target. This and the next are for level 1.
    constexpr float RAIDER_SHOT_SECONDS = 1.3F;
    constexpr float RAM_DAMAGE = 18.0F;
    constexpr float DAZED_AFTER_HIT_SECONDS = 1.5F;
    // Two attacks may overlap, but never begin together. Otherwise no answer is right.
    constexpr std::ptrdiff_t ATTACKERS_AT_ONCE = 2;
    constexpr float BETWEEN_ATTACKS_SECONDS = 0.8F;

    constexpr float TRACE_UNITS = 700.0F;
    constexpr float TRACE_CELL_UNITS = 80.0F; // How roughly a warm Raider is placed that nobody sees.

    constexpr float CALL_UNITS = 150.0F;   // So far a Raider hears another one, when no rock is in between.
    constexpr float HELPER_UNITS = 450.0F; // So far one that flees goes for help.

    constexpr float PATROL_AGAIN_SECONDS = 12.0F; // When both were destroyed, and nobody is left who could show the way.
    constexpr float MENDS_PER_SECOND = 8.0F;      // In the Warren, whoever got away.
    constexpr std::array<RaiderKind, WARREN_WAY_COUNT> GUARD_KINDS{RaiderKind::Ram, RaiderKind::Lurker};
    /// The same for everybody, so that somebody can come back stronger.
    constexpr std::array<std::uint8_t, WARREN_WAY_COUNT> GUARD_LEVELS{3, 4};
    constexpr std::uint8_t ROUSED_LEVEL = 5; // Of the one that hears the wall break.
    /// Where each guard waits, and the other end of its round. The Lurker only looks there. All of it is on this side of the wall.
    constexpr std::array<std::array<XMFLOAT2, 2>, WARREN_WAY_COUNT> GUARD_POSTS{{
      {WarrenPlace(-195.0F, -60.0F), WarrenPlace(-165.0F, 75.0F)},
      {WarrenPlace(165.0F, 95.0F), WarrenPlace(187.0F, -30.0F)},
    }};

    constexpr float SPARK_UNITS = 5.0F;
    constexpr float HIT_UNITS = 9.0F;
    constexpr float EXPLOSION_UNITS = 30.0F;
    constexpr float BURST_SECONDS = 0.5F;

    // What teaches a skill, and how often one Raider can. Otherwise the best way to learn would be a fight that never ends.
    struct Lesson
    {
      float practice;
      std::uint8_t timesPerRaider;
    };
    constexpr std::uint8_t ALWAYS = std::numeric_limits<std::uint8_t>::max();
    constexpr std::array<Lesson, SKILL_COUNT> LESSONS{{
      {4.0F, ALWAYS},  // Cannon: a hit.
      {12.0F, ALWAYS}, // Lance: fired with all the aim there is.
      {20.0F, 3},      // Burner: on a Raider that does not burn yet.
      {45.0F, 3},      // Vent: hot, but not too late.
      {10.0F, 10},     // Shields: being hit.
      {40.0F, 3},      // Jam: an attack that was stopped.
    }};
    constexpr float OPEN_PRACTICE_FACTOR = 1.5F; // For a hit on an open Raider.
    constexpr float VENT_FROM_HEAT = 0.6F;       // Colder, there is little to learn from it.
    constexpr float RAIDER_EXPERIENCE = 100.0F;

    float XM_CALLCONV DistanceBetween(FXMVECTOR _a, FXMVECTOR _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(_a, _b)));
    }

    constexpr float SCANNER_UNITS = 620.0F;
    constexpr float DOCK_REPAIR_PER_SECOND = 30.0F; // After the fight (RepairWaitSeconds).
    constexpr float DOCK_SHIELD_PER_SECOND = 30.0F; // Also a shield that does not fill by itself.
    constexpr float PLATE_FACTOR = 0.85F;           // On what hits a prow plate.
    constexpr float RAM_PLATES_FACTOR = 0.75F;      // The same for the plates of a Ram.
    constexpr float PLATE_HALF_ARC_RADIANS = 0.9F;
    constexpr float DOCK_QUIET_SECONDS = 1.5F; // Without a shot. Then nobody sees a ship at the dock.
    constexpr float AWAY_UNITS = 370.0F;       // Nobody ever appears on the screen.

    MotionTrait MotionOf(const ShipState& _ship) noexcept
    {
      constexpr float TURNING_RADIANS_PER_SECOND = 0.1F;
      constexpr float DRIFTING_UNITS_PER_SECOND = 4.0F;
      if (_ship.isThrusting)
      {
        return MotionTrait::UnderPower;
      }
      if (std::abs(_ship.turnRateRadiansPerSecond) > TURNING_RADIANS_PER_SECOND)
      {
        return MotionTrait::Turning;
      }
      const bool isDrifting = XMVectorGetX(XMVector2Length(XMLoadFloat2(&_ship.velocity))) > DRIFTING_UNITS_PER_SECOND;
      return isDrifting ? MotionTrait::Drifting : MotionTrait::Still;
    }

    bool IsHiddenAtDock(const CombatShip& _ship) noexcept
    {
      return IsAtDock(_ship.flight) && _ship.sinceShotSeconds > DOCK_QUIET_SECONDS;
    }

  } // namespace

  Battle::Battle(Scenario _scenario, std::optional<std::size_t> _onlyRaider, const LevelsAbove& _levelsAbove, const Sector& _sector)
    : m_sector(_sector),
      m_rocks(BuildRockField()),
      m_solids(HasSalvage(_scenario) ? BuildSolids(m_rocks) : m_rocks),
      m_solidsWithWall(HasSalvage(_scenario) ? BuildSolidsWithWall(m_rocks) : m_rocks),
      m_scenario(_scenario),
      m_onlyRaider(_onlyRaider),
      m_levelsAbove(_levelsAbove)
  {
    Restart();
  }

  std::optional<std::size_t> Battle::Join()
  {
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (!m_commanders[i].isPresent)
      {
        m_commanders[i] = {}; // A shot of somebody who left can still have hit something.
        m_commanders[i].isPresent = true;
        GiveNewShip(i);
        return i;
      }
    }
    return std::nullopt;
  }

  void Battle::Leave(std::size_t _index) noexcept
  {
    m_commanders[_index] = {};
  }

  bool Battle::IsInDanger(std::size_t _index) const noexcept
  {
    return IsOutside(_index) && std::ranges::any_of(m_raiders, [](const Raider& _raider)
                                                    { return _raider.IsAlive() && !_raider.IsIdle() && !_raider.IsFleeing(); });
  }

  void Battle::Introduce(std::size_t _index, const Progress& _progress, const Belongings& _belongings, const Story& _story)
  {
    m_commanders[_index].salvage = SalvageRun(_belongings);
    m_commanders[_index].parts = PartsRun(_belongings.parts);
    m_commanders[_index].story.Continue(_story);
    m_commanders[_index].wasStopped = false;
    m_commanders[_index].ship.progress = _progress;
    if (m_outcome == Outcome::Waiting)
    {
      Restart();
    }
    else
    {
      GiveNewShip(_index);
    }
  }

  std::uint8_t Battle::LevelOfRaider(std::size_t _raiderIndex) const noexcept
  {
    return static_cast<std::uint8_t>(std::max(1, m_lowestLevel + m_levelsAbove[(_raiderIndex + m_round) % RAIDER_COUNT]));
  }

  void Battle::GiveNewShip(std::size_t _index)
  {
    Commander& commander = m_commanders[_index];
    const Progress progress = commander.ship.progress; // Nothing that was learned is lost with a ship.
    commander.ship = {};
    commander.ship.progress = progress;
    commander.ship.kind = commander.story.Known().secondShip.flown;
    commander.salvage.Load(commander.ship);
    commander.ship.hull = commander.ship.FullHull();
    commander.ship.shield = commander.ship.FullShield();
    commander.ship.sector = m_sector;
    commander.ship.flight.position = START_PLACES[_index];
    commander.ship.flight.headingRadians = START_HEADING_RADIANS;
    commander.isLost = false;
    commander.isSeen = false;
    SpreadWord(commander);
  }

  void Battle::ForgetRaiders()
  {
    m_raiders.clear();
    m_shots.clear(); // Each of them belongs to a Raider.
    m_isFirstEvening = false;
    m_hasPatrol = false;
    m_withoutPatrolSeconds = 0.0F;
    m_guards = {};
    m_isPaid = {};
    m_sinceAttackSeconds = BETWEEN_ATTACKS_SECONDS;
    std::optional<std::uint8_t> lowest;
    for (const Commander& commander : m_commanders)
    {
      const std::uint8_t level = commander.ship.progress.level;
      lowest = commander.isPresent ? std::min(level, lowest.value_or(level)) : lowest;
    }
    m_lowestLevel = lowest.value_or(1);
    for (Commander& commander : m_commanders)
    {
      commander.tracks = {}; // Whatever it remembers of the Raiders is about other ones.
      commander.story.MeetNewRaiders();
    }
  }

  bool Battle::IsNobodyLooking() const noexcept
  {
    const auto isInside = [](const Commander& _commander) { return _commander.isPresent && _commander.story.IsDocked(); };
    return std::ranges::any_of(m_commanders, isInside) &&
           std::ranges::all_of(CampPlaces(), [&](const XMFLOAT2& _place) { return IsFarFromAll(_place); });
  }

  bool Battle::IsAnybodyCollecting() const noexcept
  {
    return std::ranges::any_of(m_commanders,
                               [](const Commander& _commander) { return _commander.isPresent && CollectsParts(_commander.story.Known()); });
  }

  bool Battle::IsRoundUsed() const noexcept
  {
    const auto isAnybodyOutside =
      std::ranges::any_of(m_commanders, [](const Commander& _commander) { return _commander.isPresent && !_commander.story.IsDocked(); });
    const auto isInPlay = [&](const Raider& _raider)
    { return _raider.IsAlive() && (!IsFarFromAll(_raider.Ship().position) || (isAnybodyOutside && !_raider.IsIdle())); };
    const auto isGuarded = [](const std::optional<std::size_t>& _guard) { return _guard.has_value(); };
    return std::ranges::none_of(m_raiders, isInPlay) &&
           (std::ranges::any_of(m_guards, isGuarded) || !std::ranges::all_of(m_raiders, &Raider::IsAlive));
  }

  bool Battle::IsAnybodyAfterGuards() const noexcept
  {
    constexpr float COMING_UNITS = 800.0F; // So far out that the guards are there before anybody can see their places.
    return std::ranges::any_of(m_commanders,
                               [&](const Commander& _commander)
                               {
                                 const Story& story = _commander.story.Known();
                                 return IsHere(_commander) && !_commander.story.IsDocked() &&
                                        (NeedsLenses(story) || StepOf(story) == StoryStep::BreakWall) &&
                                        DistanceBetween(XMLoadFloat2(&_commander.ship.flight.position), XMLoadFloat2(&WARREN_PLACE)) <
                                          COMING_UNITS;
                               });
  }

  void Battle::SendNewRaiders()
  {
    ForgetRaiders();
    if (IsReadyForCamp())
    {
      PlaceCamp();
    }
    m_outcome = Outcome::Fighting;
  }

  void Battle::Restart()
  {
    ForgetRaiders();
    if (!HasSalvage(m_scenario))
    {
      PlaceFighters();
    }
    else if (IsReadyForCamp() && !IsAnybodyAfterCourier())
    {
      PlaceCamp();
    }
    for (std::size_t i = 0; m_onlyRaider.has_value() && i < m_raiders.size(); ++i)
    {
      if (i != *m_onlyRaider)
      {
        m_raiders[i].Hurt(m_raiders[i].Hull(), {});
      }
    }
    m_bursts.clear();
    m_outcome = Outcome::Waiting;
    m_elapsedSeconds = 0.0F;
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (m_commanders[i].isPresent)
      {
        m_commanders[i].salvage.BeginRound();
        m_commanders[i].parts.Unload(); // What still floats waits where it is.
        m_commanders[i].story.BeginRound();
        GiveNewShip(i);
        if (HasSalvage(m_scenario) && m_commanders[i].story.Known().power == Power::Dark)
        {
          ShipState& flight = m_commanders[i].ship.flight;
          XMStoreFloat2(&flight.position, XMVectorAdd(XMLoadFloat2(&flight.position), XMLoadFloat2(&ARRIVAL_OFFSET)));
          flight.headingRadians = ARRIVAL_HEADING_RADIANS;
        }
      }
    }
  }

  bool Battle::IsFarFromAll(const XMFLOAT2& _place) const noexcept
  {
    const auto isNear = [&](const Commander& _commander)
    {
      return IsHere(_commander) && !_commander.story.IsDocked() &&
             DistanceBetween(XMLoadFloat2(&_place), XMLoadFloat2(&_commander.ship.flight.position)) < AWAY_UNITS;
    };
    return std::ranges::none_of(m_commanders, isNear);
  }

  XMFLOAT2 Battle::EntranceTo(const XMFLOAT2& _place) const noexcept
  {
    // So near that it is there before the next find is on board.
    constexpr float COMES_FROM_UNITS = 390.0F;
    constexpr float FREE_UNITS = 6.0F;
    constexpr int SIDE_COUNT = 24;
    const XMVECTOR there = XMLoadFloat2(&_place);
    const float homeRadians = TurnTowards(0.0F, XMVectorSubtract(XMLoadFloat2(&DOCK_PLACE), there));
    XMFLOAT2 entrance = RAM_START;
    for (int i = 0; i < SIDE_COUNT; ++i)
    {
      // First straight from home, and then further and further to either side.
      const int sidesAway = (i + 1) / 2;
      const float aside = static_cast<float>(sidesAway) * (i % 2 == 0 ? 1.0F : -1.0F) * XM_2PI / static_cast<float>(SIDE_COUNT);
      XMFLOAT2 candidate;
      XMStoreFloat2(&candidate, XMVectorMultiplyAdd(DirectionOf(homeRadians + aside), XMVectorReplicate(COMES_FROM_UNITS), there));
      const auto isInTheWay = [&](const Rock& _rock)
      {
        return DistanceBetween(XMLoadFloat2(&candidate), XMLoadFloat2(&_rock.position)) <
               _rock.radiusUnits + Raider::RADIUS_UNITS + FREE_UNITS;
      };
      if (IsFarFromAll(candidate) && std::ranges::none_of(m_solids, isInTheWay))
      {
        entrance = candidate;
        break;
      }
    }
    return entrance;
  }

  void Battle::CallRaider(const XMFLOAT2* _place)
  {
    const std::size_t index = m_raiders.size();
    if (index >= RAIDER_COUNT)
    {
      return;
    }
    constexpr std::array<XMFLOAT2, 4> POSTS{LURKER_START, FAR_RAM_START, FAR_THIRD_START, OTHER_START};
    XMFLOAT2 start = POSTS[index];
    if (_place != nullptr)
    {
      start = EntranceTo(*_place);
    }
    else if (!IsFarFromAll(start))
    {
      start = POSTS.back();
    }
    AddRaider(start);
    if (_place != nullptr)
    {
      m_raiders.back().Hear(*_place);
    }
  }

  void Battle::AddRaider(const XMFLOAT2& _start)
  {
    // The Lurker comes first, because it is the softer one. The strongest is the last, and has to be a Ram to be one.
    constexpr std::array<RaiderKind, RAIDER_COUNT> KINDS{RaiderKind::Lurker, RaiderKind::Ram, RaiderKind::Ram};
    const std::size_t index = m_raiders.size();
    // Who came to the outpost does not count. The first one at the wreck has to be a fight that a beginner can win.
    std::size_t place = m_isFirstEvening && index > 0 ? index - 1 : index;
    const auto isAtWall = [](const Commander& _commander)
    { return _commander.isPresent && StepOf(_commander.story.Known()) == StoryStep::BreakWall; };
    if (std::ranges::any_of(m_commanders, isAtWall))
    {
      place = std::min<std::size_t>(place, 1); // Whoever still needs the heavy ship has to get its parts from somebody they can beat.
    }
    m_raiders.emplace_back(KINDS[index], _start, static_cast<std::uint8_t>(std::max(1, m_lowestLevel + m_levelsAbove[place])));
  }

  bool Battle::IsReadyForCamp() const noexcept
  {
    const auto isReady = [](const Commander& _commander)
    { return !_commander.isPresent || (StepOf(_commander.story.Known()) >= StoryStep::Open && _commander.salvage.OwnsAny()); };
    return std::ranges::any_of(m_commanders, &Commander::isPresent) && std::ranges::all_of(m_commanders, isReady);
  }

  bool Battle::IsTracking(const Commander& _commander) noexcept
  {
    return _commander.isPresent && StepOf(_commander.story.Known()) == StoryStep::Open && _commander.salvage.OwnsAny();
  }

  bool Battle::IsAnybodyOnTrail() const noexcept
  {
    const auto isOnTrail = [](const Commander& _commander)
    {
      const StoryStep step = StepOf(_commander.story.Known());
      // At the wall the trail ends for a while, and the Raiders are the prey.
      return IsTracking(_commander) ||
             (_commander.isPresent && step > StoryStep::Open && step < StoryStep::SendCourier && step != StoryStep::BreakWall);
    };
    return std::ranges::any_of(m_commanders, isOnTrail);
  }

  bool Battle::IsAnybodyAfterCourier() const noexcept
  {
    const auto isAfterIt = [](const Commander& _commander)
    {
      const StoryStep step = StepOf(_commander.story.Known());
      return _commander.isPresent && step >= StoryStep::FindCourier && step <= StoryStep::BringCourier;
    };
    return std::ranges::any_of(m_commanders, isAfterIt);
  }

  std::optional<std::size_t> Battle::FreeRaider() const noexcept
  {
    if (m_raiders.size() < RAIDER_COUNT)
    {
      return m_raiders.size();
    }
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      const bool isGuard = std::ranges::contains(m_guards, std::optional{i});
      const Raider& raider = m_raiders[i];
      if (!isGuard && (raider.IsAlive() ? raider.IsIdle() && IsFarFromAll(raider.Ship().position) : m_isPaid[i]))
      {
        return i;
      }
    }
    return std::nullopt;
  }

  void Battle::Replace(std::size_t _index, const Raider& _raider)
  {
    if (_index == m_raiders.size())
    {
      m_raiders.push_back(_raider);
    }
    else
    {
      std::erase_if(m_shots, [&](const LiveShot& _live) { return _live.targetIndex == _index; });
      m_raiders[_index] = _raider;
    }
    m_isPaid[_index] = false;
    for (Commander& commander : m_commanders)
    {
      commander.tracks[_index] = {};
    }
  }

  void Battle::PostGuard(WarrenWay _way)
  {
    const auto way = static_cast<std::size_t>(_way);
    const std::optional<std::size_t> index = FreeRaider();
    if (m_guards[way].has_value() || !index.has_value() || !IsFarFromAll(GUARD_POSTS[way][0]) || !IsFarFromAll(GUARD_POSTS[way][1]))
    {
      return;
    }
    Raider guard(GUARD_KINDS[way], GUARD_POSTS[way][0], GUARD_LEVELS[way]);
    guard.Guard(GUARD_POSTS[way][0], GUARD_POSTS[way][1]);
    Replace(*index, guard);
    m_guards[way] = index;
  }

  void Battle::BreakWall(std::size_t _index)
  {
    Commander& commander = m_commanders[_index];
    const CombatShip& ship = commander.ship;
    if (ship.isPod || ship.kind == OwnShip::Wren || !IsAtWall(ship.flight.position, CombatShip::RADIUS_UNITS) ||
        !commander.story.BreakWall())
    {
      return;
    }
    for (const Rock& rock : BuildWall())
    {
      m_bursts.push_back({rock.position, EXPLOSION_UNITS, 0.0F});
    }
    // From the other way, past the key, comes somebody who wants to know what that was.
    const auto unitsTo = [&](const XMFLOAT2& _wall) { return DistanceBetween(XMLoadFloat2(&_wall), XMLoadFloat2(&ship.flight.position)); };
    const WarrenWay other = unitsTo(WALL_PLACES[0]) < unitsTo(WALL_PLACES[1]) ? WarrenWay::Right : WarrenWay::Left;
    const auto way = static_cast<std::size_t>(other);
    if (m_guards[way].has_value() && m_raiders[*m_guards[way]].IsAlive())
    {
      m_raiders[*m_guards[way]].Rouse(ship.flight.position);
      return;
    }
    // Nobody guards it any more, so somebody comes in from outside.
    const XMFLOAT2& entrance = WARREN_WAYS[way].front();
    const std::optional<std::size_t> index = FreeRaider();
    if (!index.has_value() || !IsFarFromAll(entrance))
    {
      return; // Everybody has something better to do, or a friend would see it appear.
    }
    Raider roused(GUARD_KINDS[way], entrance, ROUSED_LEVEL);
    roused.Guard(GUARD_POSTS[way][0], GUARD_POSTS[way][1]);
    roused.Hear(KEY_PLACE);
    Replace(*index, roused);
    m_guards[way] = index;
  }

  const std::vector<Rock>& Battle::SolidsForRaiders() const noexcept
  {
    const auto hasWall = [&](const Commander& _commander) { return IsHere(_commander) && HasWall(_commander.story.Known()); };
    return std::ranges::any_of(m_commanders, hasWall) ? m_solidsWithWall : m_solids;
  }

  void Battle::ArriveInWarren(std::size_t _raiderIndex) noexcept
  {
    Raider& raider = m_raiders[_raiderIndex];
    const auto way = static_cast<std::size_t>(raider.Kind() == RaiderKind::Ram ? WarrenWay::Left : WarrenWay::Right);
    raider.Guard(GUARD_POSTS[way][0], GUARD_POSTS[way][1]);
    for (Commander& commander : m_commanders)
    {
      if (IsTracking(commander))
      {
        commander.story.LoseRaider();
      }
    }
  }

  void Battle::SendPatrol()
  {
    ForgetRaiders();
    const std::array<XMFLOAT2, 2> places = CampPlaces();
    const bool isAnybodyNear = std::ranges::any_of(places, [&](const XMFLOAT2& _place) { return !IsFarFromAll(_place); });
    const XMFLOAT2 entrance = EntranceTo(places.front());
    PlaceCamp();
    for (std::size_t i = 0; isAnybodyNear && i < m_raiders.size(); ++i)
    {
      constexpr float BESIDE_UNITS = 50.0F;
      m_raiders[i].ComeFrom({entrance.x + static_cast<float>(i) * BESIDE_UNITS, entrance.y});
    }
    m_outcome = m_outcome == Outcome::Won ? Outcome::Fighting : m_outcome;
  }

  void Battle::StopCourier()
  {
    // As soon as the cable is on. So they are there before anybody can see them come.
    const auto isStopped = [](const Commander& _commander)
    { return _commander.isPresent && _commander.ship.isTowing && !_commander.wasStopped; };
    const auto towing = std::ranges::find_if(m_commanders, isStopped);
    const auto isInFight = [](const Commander& _commander) { return _commander.isPresent && _commander.isSeen; };
    if (towing == m_commanders.end() || std::ranges::any_of(m_commanders, isInFight))
    {
      return;
    }
    // One on each side of the way home. Who is seen as cold passes between them, and who glows does not.
    constexpr float ASIDE_UNITS = 180.0F;
    constexpr float FIRST_UNITS = 480.0F;
    constexpr float SECOND_UNITS = 300.0F;
    constexpr float FROM_UNITS = 560.0F;
    const XMVECTOR here = XMLoadFloat2(&towing->ship.flight.position);
    const XMVECTOR ahead = XMVector2Normalize(XMVectorSubtract(XMLoadFloat2(&DOCK_PLACE), here));
    ForgetRaiders();
    for (const auto& [kind, side] : {std::pair{RaiderKind::Ram, ASIDE_UNITS}, std::pair{RaiderKind::Lurker, -ASIDE_UNITS}})
    {
      const XMVECTOR beside = XMVectorMultiplyAdd(XMVector2Orthogonal(ahead), XMVectorReplicate(side), here);
      const auto placeAt = [&](float _units)
      {
        XMFLOAT2 place;
        XMStoreFloat2(&place, XMVectorMultiplyAdd(ahead, XMVectorReplicate(_units), beside));
        return place;
      };
      m_raiders.emplace_back(kind, placeAt(FROM_UNITS), static_cast<std::uint8_t>(std::max(1, m_lowestLevel + m_levelsAbove[0])));
      m_raiders.back().Patrol(placeAt(SECOND_UNITS), placeAt(FIRST_UNITS));
    }
    towing->wasStopped = true;
    m_outcome = m_outcome == Outcome::Won ? Outcome::Fighting : m_outcome;
  }

  void Battle::StepTrail()
  {
    StopCourier();
    // Whoever runs keeps its own way from now on.
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      const auto way = static_cast<std::size_t>(m_raiders[i].Kind() == RaiderKind::Ram ? WarrenWay::Left : WarrenWay::Right);
      const bool isMine = m_guards[way] == std::optional{i};
      if (!m_raiders[i].IsAlive() && isMine && m_raiders[i].IsRunningHome())
      {
        m_guards[way].reset(); // It did not get there, so somebody else does its work.
      }
      else if (m_raiders[i].IsAlive() && m_raiders[i].IsRunningHome())
      {
        m_guards[way] = i;
        if (WarrenPartAt(m_raiders[i].Ship().position) != WarrenPart::Outside)
        {
          ArriveInWarren(i);
        }
      }
      else if (isMine && m_raiders[i].IsAlive() && m_raiders[i].IsIdle())
      {
        m_raiders[i].Mend(MENDS_PER_SECOND * TICK_SECONDS);
      }
    }
    if (IsAnybodyAfterGuards())
    {
      PostGuard(WarrenWay::Left);
      PostGuard(WarrenWay::Right);
    }
    if (!IsAnybodyOnTrail())
    {
      StepPrey();
      return;
    }
    for (std::optional<std::size_t>& guard : m_guards)
    {
      if (guard.has_value() && !m_raiders[*guard].IsAlive() && IsNobodyLooking())
      {
        guard.reset(); // While the ship is in the station, somebody else takes its place.
      }
    }
    const auto looksForWarren = [](const Commander& _commander)
    {
      const StoryStep step = StepOf(_commander.story.Known());
      return _commander.isPresent && (step == StoryStep::FindWarren || step == StoryStep::FindWall || step == StoryStep::TakeKey);
    };
    if (std::ranges::any_of(m_commanders, looksForWarren))
    {
      for (Commander& commander : m_commanders)
      {
        if (IsTracking(commander))
        {
          commander.story.LoseRaider(); // A friend knows the way already, and no patrol comes while somebody looks for it.
        }
      }
    }
    const bool isAnybodyRunning =
      std::ranges::any_of(m_raiders, [](const Raider& _raider) { return _raider.IsAlive() && _raider.IsRunningHome(); });
    if (isAnybodyRunning || std::ranges::any_of(m_commanders, looksForWarren))
    {
      PostGuard(WarrenWay::Left);
      PostGuard(WarrenWay::Right);
      return;
    }
    bool isPatrolLeft = false;
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      isPatrolLeft = isPatrolLeft || (m_hasPatrol && m_raiders[i].IsAlive() && !std::ranges::contains(m_guards, std::optional{i}));
    }
    const auto isInFight = [](const Commander& _commander) { return _commander.isPresent && _commander.isSeen; };
    m_withoutPatrolSeconds = isPatrolLeft || std::ranges::any_of(m_commanders, isInFight) ? 0.0F : m_withoutPatrolSeconds + TICK_SECONDS;
    if (IsReadyForCamp() && std::ranges::any_of(m_commanders, IsTracking) &&
        m_withoutPatrolSeconds > (m_hasPatrol ? PATROL_AGAIN_SECONDS : 0.0F))
    {
      SendPatrol();
    }
  }

  void Battle::StepPrey()
  {
    // Whoever keeps watch stays there. So with the others gone, somebody who needs parts would wait for nobody.
    const auto isInFight = [](const Commander& _commander) { return _commander.isPresent && _commander.isSeen; };
    const auto isRepairing = [](const Commander& _commander)
    {
      const Story& story = _commander.story.Known();
      return _commander.isPresent && HasWreckAtHome(story) && story.secondShip.IsInWork();
    };
    bool isAnyoneLeft = std::ranges::any_of(m_commanders, isInFight) || std::ranges::none_of(m_commanders, isRepairing);
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      const bool isGuard = std::ranges::contains(m_guards, std::optional{i});
      isAnyoneLeft = isAnyoneLeft || (m_raiders[i].IsAlive() && (!isGuard || !IsFarFromAll(m_raiders[i].Ship().position)));
    }
    m_withoutPatrolSeconds = isAnyoneLeft ? 0.0F : m_withoutPatrolSeconds + TICK_SECONDS;
    if (m_withoutPatrolSeconds > PATROL_AGAIN_SECONDS)
    {
      SendPatrol();
    }
  }

  void Battle::PlaceCamp()
  {
    m_hasPatrol = true;
    for (const XMFLOAT2& place : CampPlaces())
    {
      AddRaider(place);
    }
  }

  std::array<XMFLOAT2, 2> Battle::CampPlaces() const noexcept
  {
    const auto isInStory = [](const Commander& _commander)
    {
      const StoryStep step = StepOf(_commander.story.Known());
      return _commander.isPresent && step != StoryStep::FindForty && step != StoryStep::BreakWall;
    };
    return std::ranges::any_of(m_commanders, isInStory) ? std::array{CAMP_START, RAM_START} : std::array{FAR_CAMP_START, FAR_RAM_START};
  }

  void Battle::PlaceFighters()
  {
    m_raiders.emplace_back(RaiderKind::Ram, RAM_START, LevelOfRaider(0));
    m_raiders.emplace_back(RaiderKind::Lurker, CAMP_START, LevelOfRaider(1));
    m_raiders.emplace_back(RaiderKind::Lurker, SECOND_LURKER_START, LevelOfRaider(2));
  }

  std::vector<Body> Battle::BodiesFor(std::size_t _index) const
  {
    std::vector<Body> bodies;
    const Commander& commander = m_commanders[_index];
    if (commander.ship.isPod || commander.story.IsDocked())
    {
      return bodies;
    }
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      const CombatShip& other = m_commanders[i].ship;
      if (i != _index && IsFlying(i) && !other.isPod && !m_commanders[i].story.IsDocked())
      {
        const XMFLOAT2 place = PlaceSeenFrom(commander.ship.sector, other.sector, other.flight.position);
        bodies.push_back(BodyOf(place, other.flight.isThrusting, HasSalvage(m_scenario) && IsHere(commander)));
      }
    }
    const Courier& courier = commander.story.SeenCourier(); // Everybody has their own.
    if (HasSalvage(m_scenario) && IsHere(commander) && courier.state == CourierState::Adrift)
    {
      bodies.push_back({.position = courier.position, .radiusUnits = COURIER_RADIUS_UNITS});
    }
    return bodies;
  }

  void Battle::Fly(std::size_t _index, const BattleCommand& _command)
  {
    Commander& commander = m_commanders[_index];
    StepShipFlight(commander.ship, _command, IsHere(commander) ? std::span<const Rock>(SolidsFor(commander)) : std::span<const Rock>{},
                   BodiesFor(_index));
  }

  void Battle::StepSalvage(std::size_t _index, const BattleCommand& _command)
  {
    Commander& commander = m_commanders[_index];
    if (!IsHere(commander))
    {
      commander.salvage.LetGo(); // Out there is nothing to take, and what is dropped would never be found again.
      return;
    }
    CombatShip& ship = commander.ship;
    const bool isInside = commander.story.IsDocked();
    if ((IsAtDock(ship.flight) || isInside) && RepairWaitSeconds(ship) <= 0.0F)
    {
      ship.hull = std::min(ship.FullHull(), ship.hull + DOCK_REPAIR_PER_SECOND * LevelFactor(ship.progress.level) * TICK_SECONDS);
      ship.shield = std::min(ship.FullShield(), ship.shield + DOCK_SHIELD_PER_SECOND * TICK_SECONDS);
    }
    if (isInside)
    {
      ship.kind = commander.story.Known().secondShip.flown;
      commander.salvage.StepInHangar(ship, _command);
    }
    else if (commander.salvage.Step(ship, _command, m_rocks, StepOf(commander.story.Known()) >= StoryStep::Open) ==
             SalvageEvent::TakenFromWreck)
    {
      CallRaider(&ship.flight.position);
    }
  }

  void Battle::StepParts(std::size_t _index, const BattleCommand& _command) noexcept
  {
    Commander& commander = m_commanders[_index];
    if (!IsHere(commander))
    {
      commander.parts.LetGo();
      return;
    }
    if (!commander.story.IsDocked())
    {
      commander.parts.Step(commander.ship, _command, commander.salvage.WorkFraction() > 0.0F);
    }
    else
    {
      commander.parts.TakeAt(DOCK_PLACE);
      commander.parts.Unload();
      const StoryCommand& wish = _command.story;
      if (wish.action == StoryAction::Pay && commander.parts.Pay(WantOf(commander.story.Known(), wish.person)))
      {
        commander.story.Fulfil(wish.person);
      }
      const SecondShip& ram = commander.story.Known().secondShip;
      for (std::size_t i = 0; ram.IsInWork() && i < RAM_SECTION_COUNT; ++i)
      {
        const auto section = static_cast<RamSection>(i);
        if (!ram.Has(section) && commander.parts.Pay(PartsFor(section)))
        {
          commander.story.Finish(section); // Whatever comes home goes straight in.
        }
      }
    }
    const bool hasCaller = StepOf(commander.story.Known()) == StoryStep::WithCaller; // Before that nobody has a use for them.
    if (hasCaller && commander.parts.Locker().Of(PartKind::Coil) + commander.parts.Stored().Of(PartKind::Coil) > 0)
    {
      commander.story.ShowCoils();
    }
  }

  void Battle::StepStory(std::size_t _index, const BattleCommand& _command)
  {
    Commander& commander = m_commanders[_index];
    std::array<float, RAIDER_COUNT> distances{};
    distances.fill(std::numeric_limits<float>::max());
    if (!IsHere(commander))
    {
      commander.story.Step(commander.ship, {}, false); // Only time passes.
      commander.story.Listen(distances, false);
      commander.story.LetGo(); // The cable does not reach into another sector.
      commander.story.StepCourier(commander.ship, {});
      return;
    }
    commander.story.Step(commander.ship, _command, commander.salvage.WorkFraction() > 0.0F, commander.salvage.OwnsAny());
    BreakWall(_index);
    commander.story.StepCourier(commander.ship, m_solids);
    if (commander.story.IsDocked() && commander.story.Known().trail >= Trail::ListRead)
    {
      commander.salvage.FindInStores(); // In the same tick as the list, so that nobody hears of one without the other.
    }

    // Raiders talk as long as they feel alone, and only a ship that lies cold and still can hear them.
    const XMVECTOR here = XMLoadFloat2(&commander.ship.flight.position);
    const bool isSilent = !commander.isSeen && commander.ship.Heat() == HeatState::Cold && commander.ship.IsStill();
    for (std::size_t i = 0; i < m_raiders.size() && !commander.story.IsDocked(); ++i)
    {
      const Raider& raider = m_raiders[i];
      if (raider.IsAlive() && raider.NoticeFraction() < 1.0F)
      {
        distances[i] = DistanceBetween(here, XMLoadFloat2(&raider.Ship().position));
      }
    }
    commander.story.Listen(distances, isSilent);

    // One that is fighting already has something better to do.
    const std::size_t target = _command.targetIndex;
    if (!_command.callsRaider || commander.story.IsDocked() || target >= m_raiders.size())
    {
      return;
    }
    Raider& raider = m_raiders[target];
    const ContactState state = commander.tracks[target].state;
    const bool isFound = state == ContactState::Seen || state == ContactState::Trace;
    const bool canHear = raider.IsAlive() && raider.NoticeFraction() < 1.0F && !raider.IsFleeing() &&
                         DistanceBetween(here, XMLoadFloat2(&raider.Ship().position)) < CALL_REACH_UNITS;
    if (isFound && canHear && commander.story.Call())
    {
      raider.Hear(commander.ship.flight.position);
    }
  }

  void Battle::SendCampAway()
  {
    const auto isBeginner = [](const Commander& _commander)
    { return _commander.isPresent && StepOf(_commander.story.Known()) < StoryStep::Open; };
    const auto isBusy = [](const Raider& _raider) { return _raider.IsAlive() && !_raider.IsIdle(); };
    if (m_hasPatrol && std::ranges::any_of(m_commanders, isBeginner) && std::ranges::none_of(m_raiders, isBusy))
    {
      ForgetRaiders();
    }
  }

  void Battle::BringFirstRaider(std::size_t _index)
  {
    const Commander& commander = m_commanders[_index];
    if (!IsFirstFight(commander) || commander.story.IsDocked() || !IsHere(commander))
    {
      return;
    }
    const XMFLOAT2& place = commander.ship.flight.position;
    const auto first = std::ranges::find_if(m_raiders, [](const Raider& _raider) { return _raider.IsAlive() && _raider.IsSlow(); });
    if (first == m_raiders.end())
    {
      // Others may be after somebody who was here before. They stay, and are too strong for a first fight.
      if (const std::optional<std::size_t> index = FreeRaider())
      {
        m_isFirstEvening = m_isFirstEvening || m_raiders.empty();
        Raider raider(RaiderKind::Lurker, EntranceTo(place), commander.ship.progress.level);
        raider.Hear(place);
        raider.AimSlowly();
        Replace(*index, raider);
        m_outcome = m_outcome == Outcome::Won ? Outcome::Fighting : m_outcome;
      }
    }
    else if (first->NoticeFraction() < 1.0F)
    {
      first->Hear(place); // It looks for whoever made that light, until it has found them.
    }
  }

  void Battle::AnswerRestart(std::size_t _index)
  {
    if (HasSalvage(m_scenario))
    {
      return; // Nobody calls Raiders with a key in the story. They come back by themselves, and a pod jumps home by itself.
    }
    bool isAnybodyFighting = false;
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      isAnybodyFighting = isAnybodyFighting || (i != _index && m_outcome == Outcome::Fighting && IsFlying(i));
    }
    // Nobody can end the fight of somebody else. Who lost a ship comes back in a new one.
    if (!isAnybodyFighting)
    {
      ++m_round;
      Restart();
    }
    else if (m_commanders[_index].isLost)
    {
      GiveNewShip(_index);
    }
  }

  void Battle::Step(std::span<const BattleCommand, MAX_COMMANDERS> _commands)
  {
    std::array<BattleCommand, MAX_COMMANDERS> commands{};
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      commands[i] = m_commanders[i].story.IsDocked() ? CommandInStation(_commands[i], m_commanders[i].ship.flight) : _commands[i];
    }
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (m_commanders[i].isPresent && commands[i].restart)
      {
        AnswerRestart(i);
      }
      if (m_commanders[i].isPresent && m_outcome == Outcome::Waiting && HasAnyKey(commands[i]))
      {
        m_outcome = Outcome::Fighting;
      }
    }
    StepBursts();
    const bool isOver = m_outcome == Outcome::Won || (m_outcome == Outcome::Fighting && IsAnybodyCollecting() && IsRoundUsed());
    if (HasSalvage(m_scenario) && isOver && IsNobodyLooking() && !IsAnybodyOnTrail())
    {
      SendNewRaiders();
    }
    if (m_outcome == Outcome::Won && !IsPlaying(m_scenario, m_outcome))
    {
      // The fight is over, but nobody lets go of the controls. A ship that stops at once would jump back for whoever is far away.
      for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
      {
        if (IsFlying(i))
        {
          Fly(i, commands[i]);
        }
      }
      StepShots();
    }
    if (!IsPlaying(m_scenario, m_outcome))
    {
      return;
    }

    m_elapsedSeconds += TICK_SECONDS;
    m_sinceAttackSeconds += TICK_SECONDS;
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (IsFlying(i))
      {
        Fly(i, commands[i]);
        m_commanders[i].isSeen = false;
      }
    }
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      if (m_raiders[i].IsAlive())
      {
        StepRaider(i);
      }
    }
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (m_commanders[i].isPresent)
      {
        SpreadWord(m_commanders[i]);
        UpdateTracks(m_commanders[i]);
      }
      if (IsFlying(i) && m_commanders[i].ship.isPod)
      {
        StepPod(i);
      }
      else if (IsFlying(i))
      {
        StepConsider(m_commanders[i], commands[i]);
        StepAbilities(i, commands[i]);
        if (m_scenario == Scenario::Salvage)
        {
          StepSalvage(i, commands[i]);
          StepParts(i, commands[i]);
          StepStory(i, commands[i]);
          BringFirstRaider(i);
        }
      }
    }
    // Nobody else comes on a first evening, also when somebody owns everything from an earlier story.
    const auto hasMore = [](const Commander& _commander)
    {
      const Story& story = _commander.story.Known();
      const bool waitsForFind =
        _commander.salvage.HasMoreInWreck() && !HasWreckAtHome(story); // After the courier the Raiders are the prey.
      return _commander.isPresent && (waitsForFind || StepOf(story) < StoryStep::Open);
    };
    if (m_scenario == Scenario::Salvage)
    {
      StepTrail();
      SendCampAway();
    }
    while (m_scenario == Scenario::Salvage && !IsAnybodyOnTrail() && m_raiders.size() < RAIDER_COUNT &&
           std::ranges::none_of(m_commanders, hasMore))
    {
      CallRaider(nullptr); // Nothing is left that could call it.
    }
    StepShots();
    GiveExperience();
    EndIfOver();
  }

  void Battle::StepPod(std::size_t _index)
  {
    constexpr float JUMP_UNITS = 12.0F;
    Commander& commander = m_commanders[_index];
    if (commander.ship.jumpSeconds > 0.0F)
    {
      return;
    }
    if (IsHere(commander))
    {
      m_bursts.push_back({commander.ship.flight.position, JUMP_UNITS, 0.0F});
    }
    GiveNewShip(_index);
    m_bursts.push_back({commander.ship.flight.position, JUMP_UNITS, 0.0F});
  }

  void Battle::LoseShip(std::size_t _index)
  {
    Commander& commander = m_commanders[_index];
    const XMFLOAT2 place = commander.ship.flight.position;
    m_bursts.push_back({place, EXPLOSION_UNITS, 0.0F});
    if (m_scenario != Scenario::Salvage)
    {
      commander.isLost = true;
      return;
    }
    commander.salvage.LoseShip(place, commander.ship.fitted);
    commander.parts.LoseShip(PlaceSeenFrom(m_sector, commander.ship.sector, place));
    commander.story.LetGo();
    commander.isSeen = false;
    EjectPod(commander.ship);
  }

  void Battle::EndIfOver()
  {
    bool isAnybodyFlying = false;
    bool isAnybodyLoaded = false; // What was found comes home first.
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (IsFlying(i) && m_commanders[i].ship.hull <= 0.0F)
      {
        LoseShip(i);
      }
      isAnybodyFlying = isAnybodyFlying || (IsFlying(i) && !m_commanders[i].ship.isPod);
      isAnybodyLoaded = isAnybodyLoaded || (IsFlying(i) && m_commanders[i].ship.holdCount > 0);
    }
    if (!isAnybodyFlying)
    {
      m_outcome = !HasSalvage(m_scenario) ? Outcome::Lost : m_outcome;
    }
    else if (m_outcome == Outcome::Fighting && m_raiders.size() == RAIDER_COUNT && std::ranges::none_of(m_raiders, &Raider::IsAlive) &&
             !isAnybodyLoaded)
    {
      m_outcome = Outcome::Won;
      for (Commander& commander : m_commanders)
      {
        if (commander.isPresent)
        {
          UpdateTracks(commander); // No tick follows that would tell the last one is gone.
        }
      }
    }
  }

  std::optional<AimTarget> Battle::SelectedTarget(const Commander& _commander, const BattleCommand& _command) const noexcept
  {
    const std::size_t index = _command.targetIndex;
    if (index >= m_raiders.size() || _commander.tracks[index].state != ContactState::Seen)
    {
      return std::nullopt;
    }
    return AimTarget{m_raiders[index].Ship().position, m_raiders[index].Ship().velocity};
  }

  void Battle::StepAbilities(std::size_t _index, const BattleCommand& _command)
  {
    Commander& commander = m_commanders[_index];
    const std::size_t targetIndex = _command.targetIndex;
    const std::optional<AimTarget> target = SelectedTarget(commander, _command);
    const CombatShip before = commander.ship;
    std::vector<FiredShot> firedShots;
    if (StepShipAbilities(commander.ship, _command, target, firedShots))
    {
      Raider& raider = m_raiders[targetIndex];
      if (raider.Jam(SkillFactor(commander.ship.progress, Skill::Jam)))
      {
        RewardJam(commander.ship);
        Practice(commander, targetIndex, Skill::Jam);
        m_bursts.push_back({raider.Ship().position, HIT_UNITS, 0.0F});
      }
      else if (raider.IsSlow())
      {
        constexpr float MISSED_JAM_SECONDS = 1.5F;
        commander.ship.abilities.jamSeconds = MISSED_JAM_SECONDS; // Whoever learns it may miss, and is ready for the next volley.
      }
    }
    for (const FiredShot& fired : firedShots)
    {
      m_shots.push_back({.shot = fired.shot, .damage = fired.damage, .targetIndex = targetIndex, .commanderIndex = _index});
    }
    if (target.has_value())
    {
      PracticeAbilities(commander, before, targetIndex);
    }
  }

  void Battle::PracticeAbilities(Commander& _commander, const CombatShip& _before, std::size_t _raiderIndex) const noexcept
  {
    const AbilityState& now = _commander.ship.abilities;
    if (now.sharedSeconds <= _before.abilities.sharedSeconds)
    {
      return; // Nothing was used in this tick.
    }
    if (now.last == Ability::Vent && !_before.isOverheated && _before.HeatFraction() > VENT_FROM_HEAT)
    {
      Practice(_commander, _raiderIndex, Skill::Vent);
    }
    if (now.last == Ability::Lance && _before.abilities.aimPoints == MAX_AIM_POINTS)
    {
      Practice(_commander, _raiderIndex, Skill::Lance);
    }
  }

  int Battle::LevelsAboveOf(std::size_t _raiderIndex, const Commander& _commander) const noexcept
  {
    return static_cast<int>(m_raiders[_raiderIndex].Level()) - static_cast<int>(_commander.ship.progress.level);
  }

  void Battle::Practice(Commander& _commander, std::size_t _raiderIndex, Skill _skill, float _factor) const noexcept
  {
    const Lesson& lesson = LESSONS[static_cast<std::size_t>(_skill)];
    std::uint8_t& timesLearned = _commander.tracks[_raiderIndex].lessons[static_cast<std::size_t>(_skill)];
    if (timesLearned >= lesson.timesPerRaider && lesson.timesPerRaider != ALWAYS)
    {
      return;
    }
    timesLearned = static_cast<std::uint8_t>(std::min<int>(timesLearned + 1, ALWAYS));
    AddPractice(_commander.ship.progress, _skill, lesson.practice * _factor * TeachingFactor(LevelsAboveOf(_raiderIndex, _commander)));
  }

  void Battle::GiveExperience()
  {
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      if (m_raiders[i].IsAlive() || m_isPaid[i])
      {
        continue;
      }
      m_isPaid[i] = true;
      for (Commander& commander : m_commanders)
      {
        // Whoever waits for the first one may go on, also when it flew into a rock or a friend was faster.
        if (commander.isPresent && HasSalvage(m_scenario) && (commander.tracks[i].hasHit || IsFirstFight(commander)))
        {
          commander.story.DestroyRaider();
        }
        if (commander.isPresent && commander.tracks[i].hasHit)
        {
          const float hullBefore = commander.ship.FullHull();
          AddExperience(commander.ship.progress, RAIDER_EXPERIENCE * TeachingFactor(LevelsAboveOf(i, commander)));
          commander.ship.hull += commander.ship.FullHull() - hullBefore; // What a new level adds is whole.
          if (HasSalvage(m_scenario) && CollectsParts(commander.story.Known()))
          {
            commander.parts.Leave(m_raiders[i].Ship().position,
                                  PartsCarriedBy(m_raiders[i].Kind(), std::ranges::contains(m_guards, std::optional{i})));
          }
        }
      }
    }
  }

  bool Battle::Sees(const Raider& _raider, const CombatShip& _ship) const noexcept
  {
    const XMVECTOR eye = XMLoadFloat2(&_raider.Ship().position);
    const XMVECTOR ship = XMLoadFloat2(&_ship.flight.position);
    return DistanceBetween(eye, ship) < _ship.SeenFromUnits() && FindRockBetween(eye, ship, m_rocks) == nullptr;
  }

  bool Battle::KnowsShip(std::size_t _raiderIndex, const Commander& _commander) const noexcept
  {
    return !_commander.ship.IsDisguised() || _commander.tracks[_raiderIndex].knowsShip;
  }

  void Battle::SpreadWord(Commander& _commander) const noexcept
  {
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      Track& track = _commander.tracks[i];
      if (_commander.story.IsDocked() || _commander.ship.isPod || !_commander.ship.IsDisguised())
      {
        track.wasBetrayed = false;
        track.knowsShip = false;
      }
      for (std::size_t other = 0; track.wasBetrayed && m_raiders[i].IsAlive() && other < m_raiders.size(); ++other)
      {
        const XMVECTOR here = XMLoadFloat2(&m_raiders[i].Ship().position);
        const bool isNear = DistanceBetween(here, XMLoadFloat2(&m_raiders[other].Ship().position)) < CALL_UNITS;
        _commander.tracks[other].knowsShip = _commander.tracks[other].knowsShip || isNear;
      }
    }
  }

  RaiderSenses Battle::LookAround(std::size_t _raiderIndex) noexcept
  {
    const Raider& raider = m_raiders[_raiderIndex];
    // It goes for the nearest ship that it sees.
    RaiderSenses senses;
    float bestDistance = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      const bool isHidden = m_scenario == Scenario::Salvage && IsHiddenAtDock(m_commanders[i].ship) && !IsFirstFight(m_commanders[i]);
      if (!IsOutside(i) || isHidden || !KnowsShip(_raiderIndex, m_commanders[i]) || !Sees(raider, m_commanders[i].ship))
      {
        continue;
      }
      m_commanders[i].isSeen = true;
      const ShipState& flight = m_commanders[i].ship.flight;
      const float distance = DistanceBetween(XMLoadFloat2(&flight.position), XMLoadFloat2(&raider.Ship().position));
      if (distance < bestDistance)
      {
        bestDistance = distance;
        senses = {.isTargetSeen = true,
                  .targetPosition = flight.position,
                  .targetVelocity = flight.velocity,
                  .isTargetHot = m_commanders[i].ship.Heat() == HeatState::Hot,
                  .commanderIndex = i};
      }
    }
    return senses;
  }

  bool Battle::Hears(const Raider& _listener, const Raider& _caller) const noexcept
  {
    const XMVECTOR there = XMLoadFloat2(&_listener.Ship().position);
    const XMVECTOR here = XMLoadFloat2(&_caller.Ship().position);
    return &_listener != &_caller && _listener.IsIdle() && DistanceBetween(here, there) < CALL_UNITS &&
           FindRockBetween(here, there, m_rocks) == nullptr;
  }

  bool Battle::WouldBringOthers(const Raider& _raider) const noexcept
  {
    return std::ranges::any_of(m_raiders, [&](const Raider& _other) { return Hears(_other, _raider); });
  }

  std::optional<XMFLOAT2> Battle::HelperOf(const Raider& _raider) const noexcept
  {
    std::optional<XMFLOAT2> nearest;
    float bestDistance = HELPER_UNITS;
    for (const Raider& other : m_raiders)
    {
      const float distance = DistanceBetween(XMLoadFloat2(&other.Ship().position), XMLoadFloat2(&_raider.Ship().position));
      if (&other != &_raider && other.IsIdle() && distance < bestDistance)
      {
        bestDistance = distance;
        nearest = other.Ship().position;
      }
    }
    return nearest;
  }

  void Battle::StepCall(std::size_t _raiderIndex) noexcept
  {
    Raider& caller = m_raiders[_raiderIndex];
    if (caller.IsRunningHome() || (!caller.WantsToCall() && !caller.IsFleeing()))
    {
      return;
    }
    bool isHeard = false;
    for (Raider& other : m_raiders)
    {
      if (Hears(other, caller))
      {
        other.Hear(caller.Memory());
        isHeard = true;
      }
    }
    caller.Call(isHeard);
  }

  void Battle::StepRaider(std::size_t _raiderIndex)
  {
    Raider& raider = m_raiders[_raiderIndex];
    RaiderSenses senses = LookAround(_raiderIndex);
    senses.helperPosition = HelperOf(raider);
    if (raider.IsRunningHome() || (HasSalvage(m_scenario) && m_hasPatrol && std::ranges::any_of(m_commanders, IsTracking)))
    {
      const auto way = static_cast<std::size_t>(raider.Kind() == RaiderKind::Ram ? WarrenWay::Left : WarrenWay::Right);
      senses.hidingPlace = GUARD_POSTS[way][0];
    }
    const auto attackerCount = std::ranges::count_if(m_raiders, [](const Raider& _r) { return _r.IsAlive() && _r.IsAttacking(); });
    const bool wasAttacking = raider.IsAttacking();
    const bool mayAttack = attackerCount < ATTACKERS_AT_ONCE && m_sinceAttackSeconds > BETWEEN_ATTACKS_SECONDS;
    const bool fires = raider.Step(senses, SolidsForRaiders(), mayAttack);
    KeepRaidersApart(_raiderIndex);
    m_sinceAttackSeconds = raider.IsAttacking() && !wasAttacking ? 0.0F : m_sinceAttackSeconds;
    if (fires)
    {
      const XMVECTOR nose = DirectionOf(raider.Ship().headingRadians);
      LiveShot live;
      live.targetIndex = _raiderIndex;
      live.shot.kind = ShotKind::Raider;
      live.preyIndex = senses.isTargetSeen ? senses.commanderIndex : MAX_COMMANDERS;
      XMStoreFloat2(&live.shot.position,
                    XMVectorMultiplyAdd(nose, XMVectorReplicate(Raider::RADIUS_UNITS), XMLoadFloat2(&raider.Ship().position)));
      XMStoreFloat2(&live.shot.velocity, XMVectorScale(nose, Raider::BOLT_UNITS_PER_SECOND));
      m_shots.push_back(live);
    }
    if (!raider.IsAlive()) // It burned down, or charged into a rock once too often.
    {
      m_bursts.push_back({raider.Ship().position, EXPLOSION_UNITS, 0.0F});
      return;
    }
    StepCall(_raiderIndex);

    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (IsOutside(i))
      {
        Collide(_raiderIndex, i);
      }
    }
  }

  void Battle::KeepRaidersApart(std::size_t _raiderIndex)
  {
    Raider& raider = m_raiders[_raiderIndex];
    std::vector<Body> others;
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      const Raider& other = m_raiders[i];
      const bool passesBy = raider.IsIdle() && (raider.Ship().isThrusting || other.Ship().isThrusting);
      if (i != _raiderIndex && other.IsAlive() && !passesBy)
      {
        others.push_back({.position = other.Ship().position, .radiusUnits = Raider::RADIUS_UNITS});
      }
    }
    raider.MakeRoom(others, SolidsForRaiders());
  }

  void Battle::Collide(std::size_t _raiderIndex, std::size_t _index)
  {
    Raider& raider = m_raiders[_raiderIndex];
    CombatShip& ship = m_commanders[_index].ship;
    constexpr float TOUCH_UNITS = CombatShip::RADIUS_UNITS + Raider::RADIUS_UNITS;
    const XMVECTOR there = XMLoadFloat2(&raider.Ship().position);
    const XMVECTOR here = XMLoadFloat2(&ship.flight.position);
    if (DistanceBetween(here, there) >= TOUCH_UNITS)
    {
      return;
    }
    const XMVECTOR away = XMVector2Normalize(XMVectorSubtract(here, there));
    ShoveTo(ship.flight, XMVectorMultiplyAdd(away, XMVectorReplicate(TOUCH_UNITS), there), CombatShip::RADIUS_UNITS,
            SolidsFor(m_commanders[_index]));
    if (raider.IsCharging())
    {
      constexpr float KNOCK_UNITS_PER_SECOND = 130.0F;
      XMStoreFloat2(&ship.flight.velocity, XMVectorScale(away, KNOCK_UNITS_PER_SECOND));
      HurtShip(_index, _raiderIndex, RAM_DAMAGE, raider.Ship().position);
      raider.Daze(DAZED_AFTER_HIT_SECONDS);
      m_bursts.push_back({ship.flight.position, HIT_UNITS, 0.0F});
    }
  }

  void Battle::HurtShip(std::size_t _index, std::size_t _raiderIndex, float _damage, const XMFLOAT2& _from) noexcept
  {
    Commander& commander = m_commanders[_index];
    CombatShip& ship = commander.ship;
    const XMVECTOR side = XMVectorSubtract(XMLoadFloat2(&_from), XMLoadFloat2(&ship.flight.position));
    const bool isInFront = std::abs(TurnTowards(ship.flight.headingRadians, side)) < PLATE_HALF_ARC_RADIANS;
    const bool hasPlate = ship.fitted.Has(FindKind::Plate);
    const float damage = _damage * LevelFactor(m_raiders[_raiderIndex].Level()) * DifferenceFactor(LevelsAboveOf(_raiderIndex, commander)) *
                         (isInFront && hasPlate ? PLATE_FACTOR : 1.0F) *
                         (isInFront && ship.kind != OwnShip::Wren ? RAM_PLATES_FACTOR : 1.0F);
    ship.sinceHurtSeconds = 0.0F;
    const float absorbed = ship.isTowing ? 0.0F : std::min(ship.shield, damage); // The cable takes all of its power.
    ship.shield -= absorbed;
    ship.hull -= damage - absorbed;
    Practice(commander, _raiderIndex, Skill::Shields);
  }

  void Battle::UpdateTracks(Commander& _commander) const noexcept
  {
    const XMVECTOR here = XMLoadFloat2(&_commander.ship.flight.position);
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      const Raider& raider = m_raiders[i];
      Track& track = _commander.tracks[i];
      bool& isUnderstood = _commander.understands[static_cast<std::size_t>(raider.Kind())];
      track.isSeeingYou = false;
      if (!raider.IsAlive())
      {
        isUnderstood = isUnderstood || track.isIdentified;
        track.state = ContactState::Destroyed;
        continue;
      }
      if (!IsHere(_commander))
      {
        track.state = track.hasPosition ? ContactState::LastKnown : ContactState::Unknown;
        continue;
      }
      const XMVECTOR there = XMLoadFloat2(&raider.Ship().position);
      const float distance = DistanceBetween(here, there);
      const Rock* rock = FindRockBetween(there, here, m_rocks); // The one next to the Raider, not the one next to the ship.
      // The focused scanner sees further along the nose, and there it makes no difference how cold something is.
      const bool isScanned =
        _commander.ship.fitted.Has(FindKind::Scanner) && distance < SCANNER_UNITS &&
        std::abs(TurnTowards(_commander.ship.flight.headingRadians, XMVectorSubtract(there, here))) < SCANNER_HALF_ARC_RADIANS;
      // Whoever is in a fight is not hiding, also when its engine is off for a moment.
      const bool isQuiet = raider.IsCold() && raider.NoticeFraction() < 1.0F;
      const bool isInSight =
        rock == nullptr && (isScanned || distance < (isQuiet ? CombatShip::SEEN_COLD_UNITS : CombatShip::SEEN_HOT_UNITS));
      if (isInSight)
      {
        track.state = ContactState::Seen;
        track.position = raider.Ship().position;
        track.isIdentified = true;
        track.hasPosition = true;
        track.isSeeingYou = !_commander.ship.isPod && KnowsShip(i, _commander) && Sees(raider, _commander.ship) &&
                            !(m_scenario == Scenario::Salvage && IsHiddenAtDock(_commander.ship) && !IsFirstFight(_commander));
        isUnderstood = isUnderstood || raider.IsOpen(); // It has just shown how it attacks.
        continue;
      }
      if (isScanned || (!raider.IsCold() && distance < TRACE_UNITS))
      {
        // Warm things show through rocks and from far away, but only roughly: as the rock they are behind, or as a place nearby.
        const XMVECTOR rough = XMVectorScale(XMVectorRound(XMVectorScale(there, 1.0F / TRACE_CELL_UNITS)), TRACE_CELL_UNITS);
        track.state = ContactState::Trace;
        track.traitCount = std::max<std::uint8_t>(track.traitCount, 1); // Its heat. That is how it was found.
        XMStoreFloat2(&track.position, rock != nullptr ? XMLoadFloat2(&rock->position) : rough);
        track.hasPosition = true;
        continue;
      }
      // Nothing now. The chart keeps the last place, until the commander can see that it is empty.
      const XMVECTOR last = XMLoadFloat2(&track.position);
      const bool isEmpty = DistanceBetween(here, last) < CombatShip::SEEN_COLD_UNITS && FindRockBetween(here, last, m_rocks) == nullptr;
      track.hasPosition = track.hasPosition && !isEmpty;
      track.state = track.hasPosition ? ContactState::LastKnown : ContactState::Unknown;
    }
  }

  void Battle::StepConsider(Commander& _commander, const BattleCommand& _command) const noexcept
  {
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      Track& track = _commander.tracks[i];
      if (!_command.isConsidering || _command.targetIndex != i)
      {
        track.considerSeconds = 0.0F;
        continue;
      }
      // By eye it learns how this kind fights, and without seeing it one trait after the other.
      bool& isUnderstood = _commander.understands[static_cast<std::size_t>(m_raiders[i].Kind())];
      const bool isSeen = track.state == ContactState::Seen;
      const bool isTrace = track.state == ContactState::Trace;
      if (!(isSeen && !isUnderstood) && !(isTrace && track.traitCount < TRAIT_COUNT))
      {
        continue;
      }
      track.considerSeconds += TICK_SECONDS;
      if (track.considerSeconds >= CONSIDER_SECONDS)
      {
        track.considerSeconds = 0.0F;
        isUnderstood = isUnderstood || isSeen;
        track.traitCount = static_cast<std::uint8_t>(track.traitCount + (isTrace ? 1 : 0));
      }
    }
  }

  void Battle::PointAtTarget(LiveShot& _live) const noexcept
  {
    std::optional<XMFLOAT2> goal;
    if (_live.shot.kind != ShotKind::Raider)
    {
      if (_live.targetIndex < m_raiders.size() && m_raiders[_live.targetIndex].IsAlive())
      {
        goal = m_raiders[_live.targetIndex].Ship().position;
      }
    }
    else if (_live.preyIndex < MAX_COMMANDERS && IsOutside(_live.preyIndex))
    {
      goal = m_commanders[_live.preyIndex].ship.flight.position;
    }
    if (goal.has_value())
    {
      const XMVECTOR direction = XMVector2Normalize(XMVectorSubtract(XMLoadFloat2(&*goal), XMLoadFloat2(&_live.shot.position)));
      const XMVECTOR speed = XMVector2Length(XMLoadFloat2(&_live.shot.velocity));
      XMStoreFloat2(&_live.shot.velocity, XMVectorMultiply(direction, speed));
    }
  }

  bool Battle::Hit(const LiveShot& _live)
  {
    const Shot& shot = _live.shot;
    const XMVECTOR position = XMLoadFloat2(&shot.position);
    for (const Rock& rock : m_rocks)
    {
      if (DistanceBetween(position, XMLoadFloat2(&rock.position)) < rock.radiusUnits)
      {
        m_bursts.push_back({shot.position, SPARK_UNITS, 0.0F});
        return true;
      }
    }
    if (shot.kind == ShotKind::Raider)
    {
      for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
      {
        if (IsOutside(i) && DistanceBetween(position, XMLoadFloat2(&m_commanders[i].ship.flight.position)) < CombatShip::RADIUS_UNITS)
        {
          XMFLOAT2 from;
          XMStoreFloat2(&from, XMVectorSubtract(position, XMLoadFloat2(&shot.velocity)));
          HurtShip(i, _live.targetIndex, RAIDER_SHOT_DAMAGE, from);
          m_bursts.push_back({shot.position, HIT_UNITS, 0.0F});
          return true;
        }
      }
      return false;
    }
    // The shots of a commander pass through other commanders: nobody can harm a friend.
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      if (HitRaider(_live, i))
      {
        return true;
      }
    }
    return false;
  }

  bool Battle::HitRaider(const LiveShot& _live, std::size_t _raiderIndex)
  {
    const Shot& shot = _live.shot;
    Raider& raider = m_raiders[_raiderIndex];
    const float distance = DistanceBetween(XMLoadFloat2(&shot.position), XMLoadFloat2(&raider.Ship().position));
    if (!raider.IsAlive() || distance >= Raider::RADIUS_UNITS + SHOT_RADIUS_UNITS)
    {
      return false;
    }
    Commander& owner = m_commanders[_live.commanderIndex];
    const float openFactor = raider.IsOpen() ? OPEN_FACTOR : 1.0F; // From every side the same. It keeps its front to whoever fights it.
    const float difference = DifferenceFactor(LevelsAboveOf(_raiderIndex, owner));
    const bool isHeavy = shot.kind != ShotKind::Cannon;
    m_bursts.push_back({shot.position, HIT_UNITS * (isHeavy ? 2.0F : 1.0F), 0.0F});
    owner.tracks[_raiderIndex].hasHit = true;
    owner.tracks[_raiderIndex].wasBetrayed = owner.ship.IsDisguised();
    if (shot.kind == ShotKind::Cannon)
    {
      Practice(owner, _raiderIndex, Skill::Cannon, raider.IsOpen() ? OPEN_PRACTICE_FACTOR : 1.0F);
    }
    if (shot.kind == ShotKind::Burner)
    {
      if (raider.BurnSeconds() <= 0.0F)
      {
        Practice(owner, _raiderIndex, Skill::Burner);
      }
      raider.Ignite(BURN_DAMAGE_PER_SECOND * SkillFactor(owner.ship.progress, Skill::Burner) / difference);
    }
    if (shot.kind == ShotKind::Lance)
    {
      raider.Push(XMVectorScale(XMVector2Normalize(XMLoadFloat2(&shot.velocity)), LANCE_PUSH_UNITS_PER_SECOND));
    }
    raider.Hurt(_live.damage * openFactor / difference, IsHere(owner) ? owner.ship.flight.position : shot.position);
    if (!raider.IsAlive())
    {
      m_bursts.push_back({raider.Ship().position, EXPLOSION_UNITS, 0.0F});
    }
    return true;
  }

  bool XM_CALLCONV Battle::IsNearAnybody(FXMVECTOR _place) const noexcept
  {
    for (const Commander& commander : m_commanders)
    {
      if (IsHere(commander) && DistanceBetween(_place, XMLoadFloat2(&commander.ship.flight.position)) < CombatShip::SHOT_REACH_UNITS)
      {
        return true;
      }
    }
    return false;
  }

  void Battle::StepShots()
  {
    std::erase_if(m_shots,
                  [&](LiveShot& _live)
                  {
                    PointAtTarget(_live);
                    Shot& shot = _live.shot;
                    const XMVECTOR step = XMVectorScale(XMLoadFloat2(&shot.velocity), TICK_SECONDS);
                    XMStoreFloat2(&shot.position, XMVectorAdd(XMLoadFloat2(&shot.position), step));
                    shot.ageSeconds += TICK_SECONDS;
                    const bool isOver = shot.kind == ShotKind::Raider && shot.ageSeconds > RAIDER_SHOT_SECONDS;
                    return isOver || Hit(_live) || !IsNearAnybody(XMLoadFloat2(&shot.position));
                  });
  }

  void Battle::StepBursts()
  {
    std::erase_if(m_bursts,
                  [](Burst& _burst)
                  {
                    _burst.ageSeconds += TICK_SECONDS;
                    return _burst.ageSeconds > BURST_SECONDS;
                  });
  }

  BattleSnapshot Battle::Snapshot(std::size_t _index) const
  {
    BattleSnapshot snapshot;
    const Commander& commander = m_commanders[_index];
    snapshot.scenario = m_scenario;
    snapshot.finds = commander.salvage.Finds();
    for (std::size_t i = 0; HasSalvage(m_scenario) && StepOf(commander.story.Known()) < StoryStep::Open && i < FIND_COUNT; ++i)
    {
      snapshot.finds[i] = IsInWreck(snapshot.finds[i], i) ? Find{} : snapshot.finds[i]; // One thing at a time.
    }
    snapshot.workFraction = std::max({commander.salvage.WorkFraction(), commander.parts.WorkFraction(), commander.story.WorkFraction()});
    snapshot.hangarVisits = commander.salvage.HangarVisits();
    snapshot.locker = commander.parts.Locker();
    snapshot.storedParts = commander.parts.Stored();
    snapshot.piles.assign(commander.parts.Piles().begin(), commander.parts.Piles().end());
    snapshot.story = commander.story.Known();
    snapshot.isDocked = commander.story.IsDocked();
    snapshot.callerPlace = commander.story.CallerPlace();
    snapshot.courier = commander.story.SeenCourier();
    snapshot.callSeconds = commander.story.CallSeconds();
    snapshot.hearing = commander.story.Heard();
    snapshot.listenFraction = commander.story.ListenFraction();
    snapshot.outcome = m_outcome == Outcome::Fighting && commander.isLost ? Outcome::Lost : m_outcome;
    snapshot.elapsedSeconds = m_elapsedSeconds;
    snapshot.region = m_sector;
    snapshot.ship = commander.ship;
    snapshot.isSeen = commander.isSeen;
    for (std::size_t i = 0; i < MAX_COMMANDERS; ++i)
    {
      if (i != _index && IsFlying(i) && !m_commanders[i].story.IsDocked()) // Also far outside the region.
      {
        const CombatShip& ship = m_commanders[i].ship;
        snapshot.friends.push_back({.position = PlaceSeenFrom(commander.ship.sector, ship.sector, ship.flight.position),
                                    .velocity = ship.flight.velocity,
                                    .headingRadians = ship.flight.headingRadians,
                                    .hullFraction = ship.HullFraction(),
                                    .isThrusting = ship.flight.isThrusting,
                                    .isPod = ship.isPod,
                                    .kind = ship.kind,
                                    .fitted = ship.fitted});
      }
    }
    for (std::size_t i = 0; i < m_raiders.size(); ++i)
    {
      const Track& track = commander.tracks[i];
      Contact& contact = snapshot.contacts[i];
      contact.state = track.state;
      if (track.isIdentified || track.state == ContactState::Destroyed)
      {
        contact.kind = m_raiders[i].Kind();
        contact.level = m_raiders[i].Level();
      }
      if (track.isIdentified && HasSalvage(m_scenario) && CollectsParts(commander.story.Known()))
      {
        contact.cargo = PartsCarriedBy(m_raiders[i].Kind(), std::ranges::contains(m_guards, std::optional{i}));
      }
      if (track.state != ContactState::Unknown)
      {
        contact.position = PlaceFromShip(snapshot, track.position);
      }
      const Raider& raider = m_raiders[i];
      contact.considerFraction = track.considerSeconds / CONSIDER_SECONDS;
      contact.isUnderstood = track.isIdentified && commander.understands[static_cast<std::size_t>(raider.Kind())];
      if (track.state == ContactState::Trace)
      {
        // As it is now. Of something that is gone nobody knows how warm it is or how it moves.
        contact.heat = raider.IsCold() ? HeatTrait::Cold : HeatTrait::Warm;
        contact.motion = track.traitCount > 1 ? MotionOf(raider.Ship()) : MotionTrait::Unknown;
      }
      contact.material = track.traitCount > 2 ? MaterialTrait::Metallic : MaterialTrait::Unknown;
      if (track.traitCount > 3)
      {
        contact.rhythm = raider.Kind() == RaiderKind::Ram ? RhythmTrait::Irregular : RhythmTrait::Steady;
      }
      // Its engine glows, and it goes one way. Who loses it out of sight still knows that.
      contact.isRunningHome = raider.IsRunningHome() && (track.state == ContactState::Trace || track.state == ContactState::LastKnown);
      if (track.state == ContactState::Seen)
      {
        contact.isSeeingYou = track.isSeeingYou;
        contact.isFooled = !KnowsShip(i, commander);
        contact.noticeFraction = raider.NoticeFraction();
        contact.odds = contact.isUnderstood ? OddsAgainst(raider, commander.ship) : Odds::Unknown;
        contact.velocity = raider.Ship().velocity;
        contact.headingRadians = raider.Ship().headingRadians;
        contact.hullFraction = raider.HullFraction();
        contact.isCalling = raider.IsCalling();
        contact.wouldBringOthers = WouldBringOthers(raider);
        contact.isThrusting = raider.Ship().isThrusting;
        contact.isOpen = raider.IsOpen();
        contact.isFleeing = raider.IsFleeing();
        contact.isRunningHome = raider.IsRunningHome();
        contact.sinceHitSeconds = raider.SinceHitSeconds();
        contact.castFraction = raider.CastFraction();
        contact.burnSeconds = raider.BurnSeconds();
      }
    }
    if (!IsHere(commander))
    {
      return snapshot;
    }
    for (const Raider& raider : m_raiders)
    {
      // Also of a Raider that is out of sight. What hits you must have been announced.
      const std::optional<DangerMark> mark = raider.IsAlive() ? raider.Danger(m_solids) : std::nullopt;
      if (mark.has_value())
      {
        snapshot.marks.push_back(*mark);
      }
    }
    for (const LiveShot& live : m_shots)
    {
      const XMVECTOR offset = XMVectorSubtract(XMLoadFloat2(&live.shot.position), XMLoadFloat2(&commander.ship.flight.position));
      if (XMVectorGetX(XMVector2Length(offset)) < CombatShip::SHOT_REACH_UNITS)
      {
        snapshot.shots.push_back(live.shot);
      }
    }
    snapshot.bursts = m_bursts;
    return snapshot;
  }

} // namespace Game
