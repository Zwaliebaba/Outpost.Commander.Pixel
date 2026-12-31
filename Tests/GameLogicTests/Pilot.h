#pragma once

#include "Battle.h"
#include "Obstacles.h"

namespace GameLogicTests
{

inline float DistanceBetween(const DirectX::XMFLOAT2& _a, const DirectX::XMFLOAT2& _b)
{
  return DirectX::XMVectorGetX(DirectX::XMVector2Length(DirectX::XMVectorSubtract(DirectX::XMLoadFloat2(&_a), DirectX::XMLoadFloat2(&_b))));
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

/// A plain commander who sees only the snapshot. If it can win, the fight can be won, and by what a client is told.
class Pilot
{
public:
  Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
  {
    Game::BattleCommand command;
    const Game::Contact* target = nullptr;
    float bestScore = std::numeric_limits<float>::max();
    for (const Game::Contact& contact : _state.contacts)
    {
      const bool isKnown = contact.state != Game::ContactState::Unknown && contact.state != Game::ContactState::Destroyed;
      const float score = DistanceBetween(contact.position, _state.ship.flight.position) +
                          (contact.state == Game::ContactState::Seen ? 0.0F : 1000.0F) - (contact.isOpen ? 200.0F : 0.0F);
      if (isKnown && score < bestScore)
      {
        target = &contact;
        bestScore = score;
      }
    }
    if (target == nullptr)
    {
      constexpr std::array<DirectX::XMFLOAT2, 4> ROUTE{{{300.0F, -200.0F}, {300.0F, 300.0F}, {-200.0F, 300.0F}, {-250.0F, -150.0F}}};
      m_routeIndex =
        DistanceBetween(ROUTE[m_routeIndex], _state.ship.flight.position) < 60.0F ? (m_routeIndex + 1) % ROUTE.size() : m_routeIndex;
      Go(command, _state, DirectX::XMLoadFloat2(&ROUTE[m_routeIndex]), _rocks);
    }
    else if (target->state != Game::ContactState::Seen)
    {
      Go(command, _state, DirectX::XMLoadFloat2(&target->position), _rocks);
    }
    else
    {
      Fight(command, _state, *target, _rocks);
    }
    Dodge(command, _state);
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
      // Out on the nearest side, with the slide that goes there, and with a burst when there is little time.
      DirectX::XMVECTOR out = DirectX::XMVector2Orthogonal(Game::DirectionOf(mark.headingRadians));
      out = *aside < 0.0F ? DirectX::XMVectorNegate(out) : out;
      const DirectX::XMVECTOR nose = Game::DirectionOf(_state.ship.flight.headingRadians);
      const float right = DirectX::XMVectorGetX(DirectX::XMVector2Dot(out, DirectX::XMVector2Orthogonal(nose)));
      const float forward = DirectX::XMVectorGetX(DirectX::XMVector2Dot(out, nose));
      _command.input.slideRight = right > 0.3F;
      _command.input.slideLeft = right < -0.3F;
      _command.input.thrust = forward > 0.3F;
      _command.input.brake = forward < -0.3F;
      _command.burst = mark.progress > 0.3F;
      return;
    }
  }

private:
  void Fight(Game::BattleCommand& _command, const Game::BattleSnapshot& _state, const Game::Contact& _target,
             std::span<const Game::Rock> _rocks)
  {
    const DirectX::XMVECTOR here = DirectX::XMLoadFloat2(&_state.ship.flight.position);
    const DirectX::XMVECTOR there = DirectX::XMLoadFloat2(&_target.position);
    const float distance = DistanceBetween(_target.position, _state.ship.flight.position);
    if (Game::FindRockBetween(here, there, _rocks) != nullptr || distance > 260.0F)
    {
      Go(_command, _state, there, _rocks);
      return;
    }
    // Fire until it gets hot, then let it cool.
    m_isResting = _state.ship.HeatFraction() > (m_isResting ? 0.35F : 0.85F);
    _command.aimPosition = _target.position;
    _command.input.thrust = distance > 150.0F;
    _command.input.brake = distance < 90.0F;
    _command.useSlot = !_state.marks.empty();
    _command.chargeLance = _target.isOpen && _state.ship.LanceFraction() < 1.0F;
    _command.fire = !m_isResting;
  }

  std::size_t m_routeIndex = 0;
  bool m_isResting = false;
};

/// Fetches one find and brings it home, and only then goes to fight. On the way it runs, and gets out of what is marked.
class SalvagePilot
{
public:
  explicit SalvagePilot(Game::FindKind _wanted) noexcept
    : m_wanted(static_cast<std::size_t>(_wanted))
  {
  }

  Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
  {
    const Game::Find& find = _state.finds[m_wanted];
    if (find.state == Game::FindState::Fitted)
    {
      return m_pilot.Decide(_state, _rocks);
    }
    const bool isCarried = find.state == Game::FindState::Carried;
    const DirectX::XMFLOAT2 onTheWay = isCarried ? Game::DOCK_PLACE : find.position;
    const DirectX::XMFLOAT2 goal = find.state == Game::FindState::Unknown ? Game::FIND_PLACES[m_wanted] : onTheWay;
    Game::BattleCommand command;
    if (DistanceBetween(goal, _state.ship.flight.position) < (isCarried ? Game::DOCK_RADIUS_UNITS : Game::WORK_REACH_UNITS) * 0.7F)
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
    return command;
  }

private:
  std::size_t m_wanted;
  Pilot m_pilot;
};

} // namespace GameLogicTests
