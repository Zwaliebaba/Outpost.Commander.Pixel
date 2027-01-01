#pragma once

#include "Abilities.h"
#include "Battle.h"
#include "Obstacles.h"
#include "RandomSequence.h"

#include <deque>
#include <initializer_list>
#include <vector>

namespace GameLogicTests
{

  inline float DistanceBetween(const DirectX::XMFLOAT2& _a, const DirectX::XMFLOAT2& _b)
  {
    return DirectX::XMVectorGetX(
      DirectX::XMVector2Length(DirectX::XMVectorSubtract(DirectX::XMLoadFloat2(&_a), DirectX::XMLoadFloat2(&_b))));
  }

  /// How far a place is from the middle line of a mark, to the right of it. Nothing when it is before or past the mark.
  inline std::optional<float> AsideOf(const Game::DangerMark& _mark, const DirectX::XMFLOAT2& _place, float _marginUnits)
  {
    const DirectX::XMVECTOR offset = DirectX::XMVectorSubtract(DirectX::XMLoadFloat2(&_place), DirectX::XMLoadFloat2(&_mark.from));
    const DirectX::XMVECTOR nose = Game::DirectionOf(_mark.headingRadians);
    const float along = DirectX::XMVectorGetX(DirectX::XMVector2Dot(offset, nose));
    if (along < -_marginUnits || along > _mark.lengthUnits + _marginUnits)
    {
      return std::nullopt;
    }
    return DirectX::XMVectorGetX(DirectX::XMVector2Dot(offset, DirectX::XMVector2Orthogonal(nose)));
  }

  /// The story of somebody who has just finished the first evening. Before that the finds stay out of sight.
  inline Game::Story StoryAfterTheEvening()
  {
    Game::Story story{.power = Game::Power::Full, .hasReadLog = true, .raiderCount = 1};
    story.Learn(Game::Word::MadeBeds);
    return story;
  }

  /// Turns the ship as a person with A and D does: a few times per second they decide to turn left, right or not at all.
  class TurningKeys
  {
  public:
    void Turn(Game::BattleCommand& _command, const Game::ShipState& _ship)
    {
      constexpr std::uint32_t DECIDE_TICKS = 18;
      constexpr float GOOD_ENOUGH_RADIANS = 0.12F;
      constexpr float KEY_TURN_RADIANS = 0.27F; // As GameApp/Helm.cpp does it.
      constexpr float RUN_OUT_SECONDS = 0.03F;
      const DirectX::XMVECTOR here = DirectX::XMLoadFloat2(&_ship.position);
      if (m_tick++ % DECIDE_TICKS == 0)
      {
        const DirectX::XMVECTOR wanted = DirectX::XMVectorSubtract(DirectX::XMLoadFloat2(&_command.aimPosition), here);
        const float turn = Game::TurnTowards(_ship.headingRadians, wanted);
        const float side = turn > 0.0F ? 1.0F : -1.0F;
        m_side = std::abs(turn) < GOOD_ENOUGH_RADIANS ? 0.0F : side;
      }
      if (m_side != 0.0F || !m_hasHeading)
      {
        m_hasHeading = true;
        m_headingRadians = _ship.headingRadians + _ship.turnRateRadiansPerSecond * RUN_OUT_SECONDS;
      }
      const float heading = m_side != 0.0F ? _ship.headingRadians + m_side * KEY_TURN_RADIANS : m_headingRadians;
      constexpr float FAR_UNITS = 1000.0F;
      DirectX::XMStoreFloat2(&_command.aimPosition,
                             DirectX::XMVectorMultiplyAdd(Game::DirectionOf(heading), DirectX::XMVectorReplicate(FAR_UNITS), here));
      _command.input.slideLeft = _command.input.slideLeft && _command.burst;
      _command.input.slideRight = _command.input.slideRight && _command.burst;
    }

  private:
    std::uint32_t m_tick = 0;
    float m_side = 0.0F;
    float m_headingRadians = 0.0F;
    bool m_hasHeading = false;
  };

  /// How a pilot uses the action bar. They all fly the same, so whatever is different comes from the keys.
  enum class KeyStyle : std::uint8_t
  {
    Chooses,    // By what the target does, by its own heat, and by how well the gunner has aimed.
    PressesAll, // Every key, all the time.
    OnlyAttack, // Switches the cannon on and leaves the rest alone.
    Sequence,   // Always the best order, without looking. What a macro would do.
    NeverJams   // Chooses, but leaves that key alone.
  };

  /// A commander who sees only the snapshot, sees it late, and flies with the keys. If it can win, the fight can be won, and by what a client
  /// is told.
  class Pilot
  {
  public:
    explicit Pilot(KeyStyle _style = KeyStyle::Chooses, std::uint32_t _seed = 1, float _reactionSeconds = 0.25F)
      : m_style(_style),
        m_reactionTicks(static_cast<std::size_t>(_reactionSeconds * static_cast<float>(Game::TICKS_PER_SECOND)))
    {
      Neuron::RandomSequence random(_seed);
      m_wantedUnits = random.Between(130.0F, 180.0F);
    }

    Game::BattleCommand Decide(const Game::BattleSnapshot& _now, std::span<const Game::Rock> _rocks)
    {
      m_seen.push_back(_now);
      if (m_seen.size() > m_reactionTicks + 1)
      {
        m_seen.pop_front();
      }
      const Game::BattleSnapshot& state = m_seen.front();
      Game::BattleCommand command;
      ChooseTarget(state);
      if (m_target == Game::RAIDER_COUNT)
      {
        constexpr std::array<DirectX::XMFLOAT2, 4> ROUTE{{{300.0F, -200.0F}, {300.0F, 300.0F}, {-200.0F, 300.0F}, {-250.0F, -150.0F}}};
        m_routeIndex =
          DistanceBetween(ROUTE[m_routeIndex], state.ship.flight.position) < 60.0F ? (m_routeIndex + 1) % ROUTE.size() : m_routeIndex;
        Go(command, state, DirectX::XMLoadFloat2(&ROUTE[m_routeIndex]), _rocks);
      }
      else
      {
        command.targetIndex = static_cast<std::uint8_t>(m_target);
        command.fire = true;
        Fly(command, state, _rocks);
        if (state.contacts[m_target].state == Game::ContactState::Seen)
        {
          PressKeys(command, state);
        }
      }
      Dodge(command, state);
      m_keys.Turn(command, _now.ship.flight); // The own ship answers at once.
      return command;
    }

    /// Flies to a place, around the rocks.
    static void Go(Game::BattleCommand& _command, const Game::BattleSnapshot& _state, DirectX::FXMVECTOR _goal,
                   std::span<const Game::Rock> _rocks)
    {
      const DirectX::XMVECTOR here = DirectX::XMLoadFloat2(&_state.ship.flight.position);
      const DirectX::XMVECTOR way = Game::DirectionAround(here, _goal, 13.0F, _rocks);
      DirectX::XMStoreFloat2(&_command.aimPosition, DirectX::XMVectorMultiplyAdd(way, DirectX::XMVectorReplicate(100.0F), here));
      _command.input.thrust = true;
    }

    /// Gets out of what is marked, whatever else it was doing.
    static void Dodge(Game::BattleCommand& _command, const Game::BattleSnapshot& _state)
    {
      constexpr float SAFE_UNITS = 13.0F + 5.0F;
      for (const Game::DangerMark& mark : _state.marks)
      {
        const std::optional<float> aside = AsideOf(mark, _state.ship.flight.position, SAFE_UNITS);
        if (!aside.has_value() || std::abs(*aside) > mark.halfWidthUnits + SAFE_UNITS)
        {
          continue;
        }
        // Out on the nearest side, with a burst. A and D only turn the ship, so without the burst there is no way to the side.
        DirectX::XMVECTOR out = DirectX::XMVector2Orthogonal(Game::DirectionOf(mark.headingRadians));
        out = *aside < 0.0F ? DirectX::XMVectorNegate(out) : out;
        const DirectX::XMVECTOR nose = Game::DirectionOf(_state.ship.flight.headingRadians);
        const float right = DirectX::XMVectorGetX(DirectX::XMVector2Dot(out, DirectX::XMVector2Orthogonal(nose)));
        const float forward = DirectX::XMVectorGetX(DirectX::XMVector2Dot(out, nose));
        _command.input.slideRight = right > 0.3F;
        _command.input.slideLeft = right < -0.3F;
        _command.input.thrust = forward > 0.3F;
        _command.input.brake = forward < -0.3F;
        _command.burst = true;
        return;
      }
    }

  private:
    /// Stays with one Raider until it is destroyed. Only a volley that can be stopped is a reason to turn to another one.
    void ChooseTarget(const Game::BattleSnapshot& _state)
    {
      const auto isThere = [&](std::size_t _index)
      {
        const Game::ContactState state = _state.contacts[_index].state;
        return state != Game::ContactState::Unknown && state != Game::ContactState::Destroyed;
      };
      if (m_style == KeyStyle::Chooses && _state.ship.abilities.jamSeconds <= 0.0F)
      {
        for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
        {
          if (IsPreparingVolley(_state.contacts[i]) &&
              DistanceBetween(_state.contacts[i].position, _state.ship.flight.position) < Game::GUN_REACH_UNITS)
          {
            m_target = i;
            return;
          }
        }
      }
      if (m_target < Game::RAIDER_COUNT && isThere(m_target))
      {
        return;
      }
      m_target = Game::RAIDER_COUNT;
      float nearest = std::numeric_limits<float>::max();
      for (std::size_t i = 0; i < Game::RAIDER_COUNT; ++i)
      {
        const float distance = DistanceBetween(_state.contacts[i].position, _state.ship.flight.position);
        if (isThere(i) && distance < nearest)
        {
          nearest = distance;
          m_target = i;
        }
      }
    }

    [[nodiscard]] static bool IsPreparingVolley(const Game::Contact& _contact) noexcept
    {
      return _contact.state == Game::ContactState::Seen && _contact.kind == Game::RaiderKind::Lurker && _contact.castFraction > 0.0F;
    }

    void Fly(Game::BattleCommand& _command, const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks) const
    {
      const Game::Contact& target = _state.contacts[m_target];
      const float distance = DistanceBetween(target.position, _state.ship.flight.position);
      if (target.state != Game::ContactState::Seen || distance > Game::GUN_REACH_UNITS * 0.9F)
      {
        Go(_command, _state, DirectX::XMLoadFloat2(&target.position), _rocks);
        return;
      }
      _command.aimPosition = target.position;
      _command.input.thrust = distance > m_wantedUnits + 20.0F;
      _command.input.reverse = distance < m_wantedUnits - 20.0F;
    }

    void PressKeys(Game::BattleCommand& _command, const Game::BattleSnapshot& _state)
    {
      using Game::Ability;
      const Game::AbilityState& ready = _state.ship.abilities;
      const Game::Contact& target = _state.contacts[m_target];
      if (m_style == KeyStyle::OnlyAttack)
      {
        return;
      }
      if (m_style == KeyStyle::PressesAll)
      {
        constexpr std::array<Ability, 4> KEYS{Ability::Lance, Ability::Burner, Ability::Vent, Ability::Jam};
        _command.pressedAbility = KEYS[m_step++ % KEYS.size()];
        return;
      }
      if (m_style == KeyStyle::Sequence)
      {
        // Burner, lance, lance, vent, and Jam whenever it is ready. The order is all there is to know.
        constexpr std::array<Ability, 4> ORDER{Ability::Burner, Ability::Lance, Ability::Lance, Ability::Vent};
        const bool isUsed = ready.sharedSeconds > m_sharedBefore;
        m_step += isUsed ? 1U : 0U;
        m_sharedBefore = ready.sharedSeconds;
        const Ability next = ORDER[m_step % ORDER.size()];
        const bool isTime = next != Ability::Lance || ready.aimPoints == Game::MAX_AIM_POINTS;
        _command.pressedAbility = isTime && ready.sharedSeconds <= 0.0F ? next : Ability::Jam;
        return;
      }

      if (m_style == KeyStyle::Chooses && IsPreparingVolley(target) && ready.jamSeconds <= 0.0F)
      {
        _command.pressedAbility = Ability::Jam;
        return;
      }
      if (ready.sharedSeconds > 0.0F)
      {
        return;
      }
      const float heat = _state.ship.HeatFraction();
      if ((heat > 0.6F || (heat > 0.4F && _state.ship.shield < 20.0F)) && ready.ventSeconds <= 0.0F)
      {
        _command.pressedAbility = Ability::Vent;
      }
      else if (ready.aimPoints == Game::MAX_AIM_POINTS || (target.isOpen && ready.aimPoints > 1))
      {
        _command.pressedAbility = Ability::Lance;
      }
      else if (target.burnSeconds <= 0.0F && target.hullFraction > 0.2F && !target.isOpen)
      {
        _command.pressedAbility = Ability::Burner;
      }
    }

    KeyStyle m_style;
    std::size_t m_reactionTicks;
    std::deque<Game::BattleSnapshot> m_seen;
    TurningKeys m_keys;
    std::size_t m_routeIndex = 0;
    std::size_t m_target = Game::RAIDER_COUNT;
    float m_wantedUnits = 150.0F;
    std::size_t m_step = 0;
    float m_sharedBefore = 0.0F;
  };

  /// Fetches some finds in one flight, brings them home, puts them on, and only then goes to fight. On the way it runs, and gets out of what
  /// is marked.
  class SalvagePilot
  {
  public:
    explicit SalvagePilot(std::initializer_list<Game::FindKind> _wanted)
      : m_wanted(_wanted)
    {
    }

    Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      if (_state.isDocked)
      {
        const std::optional<Game::FindKind> toFit = ToFit(_state);
        Game::BattleCommand command;
        command.changedFind = toFit.has_value() ? static_cast<std::uint8_t>(*toFit) : Game::NO_FIND;
        command.story.action = toFit.has_value() ? Game::StoryAction::None : Game::StoryAction::Leave;
        return command;
      }
      const auto stateOf = [&](Game::FindKind _kind) { return _state.finds[static_cast<std::size_t>(_kind)].state; };
      const auto isOutside = [&](Game::FindKind _kind)
      { return stateOf(_kind) == Game::FindState::Unknown || stateOf(_kind) == Game::FindState::Floating; };
      Game::BattleCommand command;
      DirectX::XMFLOAT2 goal = Game::DOCK_PLACE;
      float reachUnits = Game::DOCK_RADIUS_UNITS;
      if (const auto next = std::ranges::find_if(m_wanted, isOutside); next != m_wanted.end() && _state.ship.holdCount < Game::HOLD_SIZE)
      {
        const Game::Find& find = _state.finds[static_cast<std::size_t>(*next)];
        goal = find.state == Game::FindState::Unknown ? Game::FIND_PLACES[static_cast<std::size_t>(*next)] : find.position;
        reachUnits = Game::WORK_REACH_UNITS;
      }
      else if (_state.ship.holdCount == 0 && !ToFit(_state).has_value())
      {
        return m_pilot.Decide(_state, _rocks);
      }
      if (DistanceBetween(goal, _state.ship.flight.position) < reachUnits * 0.7F)
      {
        command.work = true;
        command.aimPosition = goal;
      }
      else
      {
        Pilot::Go(command, _state, DirectX::XMLoadFloat2(&goal), _rocks);
      }
      const bool isWorking = command.work;
      Pilot::Dodge(command, _state);
      command.work = isWorking && !command.burst;
      m_keys.Turn(command, _state.ship.flight);
      return command;
    }

  private:
    /// What lies in storage while its place on the ship is empty.
    [[nodiscard]] std::optional<Game::FindKind> ToFit(const Game::BattleSnapshot& _state) const
    {
      const auto isForAnEmptyPlace = [&](Game::FindKind _kind)
      {
        return _state.finds[static_cast<std::size_t>(_kind)].state == Game::FindState::Stored &&
               !_state.ship.fitted.At(Game::FitPlaceOf(_kind)).has_value();
      };
      const auto toFit = std::ranges::find_if(m_wanted, isForAnEmptyPlace);
      return toFit != m_wanted.end() ? std::optional{*toFit} : std::nullopt;
    }

    std::vector<Game::FindKind> m_wanted;
    TurningKeys m_keys;
    Pilot m_pilot;
  };

} // namespace GameLogicTests
