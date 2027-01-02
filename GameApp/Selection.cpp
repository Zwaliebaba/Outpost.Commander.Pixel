#include "pch.h"

#include "Selection.h"

#include "FirstEvening.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    /// Where something is, or nothing when the commander does not know that it exists.
    std::optional<XMFLOAT2> PlaceOf(const BattleSnapshot& _state, SelectedKind _kind, std::size_t _index) noexcept
    {
      switch (_kind)
      {
      case SelectedKind::Raider:
      {
        const Contact& contact = _state.contacts[_index];
        const bool isThere = contact.state != ContactState::Unknown && contact.state != ContactState::Destroyed;
        return isThere ? std::optional{contact.position} : std::nullopt;
      }
      case SelectedKind::Find:
        return _state.finds[_index].state == FindState::Floating ? std::optional{PlaceFromShip(_state, _state.finds[_index].position)}
                                                                 : std::nullopt;
      case SelectedKind::Wreck:
        return HasSalvage(_state.scenario) ? std::optional{PlaceFromShip(_state, WRECK_PLACE)} : std::nullopt;
      case SelectedKind::Outpost:
        return HasSalvage(_state.scenario) ? std::optional{PlaceFromShip(_state, OUTPOST_PLACE)} : std::nullopt;
      case SelectedKind::DriftingWreck:
        return IsAtWrecks(_state) ? std::optional{PlaceFromShip(_state, DRIFTING_WRECK_PLACES[_index])} : std::nullopt;
      default:
        return std::nullopt;
      }
    }

  } // namespace

  void Selection::Select(SelectedKind _kind, std::size_t _index) noexcept
  {
    const bool isSame = m_kind == _kind && m_index == _index;
    m_isConsidering = m_isConsidering && isSame;
    m_showsDetails = m_showsDetails && isSame;
    m_kind = _kind;
    m_index = _index;
  }

  void Selection::SelectNearest(const BattleSnapshot& _state, const XMFLOAT2& _place) noexcept
  {
    struct Candidate
    {
      SelectedKind kind;
      std::size_t count;
      float reachUnits; // About its size on the screen, and generous for what moves or is small.
    };
    constexpr std::array<Candidate, 5> CANDIDATES{{
      {SelectedKind::Raider, RAIDER_COUNT, 45.0F},
      {SelectedKind::Find, FIND_COUNT, 30.0F},
      {SelectedKind::Wreck, 1, 55.0F},
      {SelectedKind::DriftingWreck, DRIFTING_WRECK_COUNT, 45.0F},
      {SelectedKind::Outpost, 1, 110.0F}, // Also from the middle of the dock, where the arrow points.
    }};
    SelectedKind bestKind = SelectedKind::Nothing;
    std::size_t bestIndex = 0;
    float best = 1.0F;
    for (const Candidate& candidate : CANDIDATES)
    {
      for (std::size_t i = 0; i < candidate.count; ++i)
      {
        const std::optional<XMFLOAT2> there = PlaceOf(_state, candidate.kind, i);
        if (!there.has_value())
        {
          continue;
        }
        const float distance = XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&*there), XMLoadFloat2(&_place))));
        if (distance / candidate.reachUnits < best)
        {
          best = distance / candidate.reachUnits;
          bestKind = candidate.kind;
          bestIndex = i;
        }
      }
    }
    Select(bestKind, bestIndex);
  }

  void Selection::SelectNext(const BattleSnapshot& _state, SelectedKind _kind, std::size_t _count) noexcept
  {
    const std::size_t start = m_kind == _kind ? m_index : _count - 1;
    for (std::size_t i = 1; i <= _count; ++i)
    {
      const std::size_t index = (start + i) % _count;
      if (PlaceOf(_state, _kind, index).has_value())
      {
        Select(_kind, index);
        return;
      }
    }
  }

  void Selection::SelectNearestRaider(const BattleSnapshot& _state) noexcept
  {
    constexpr float OUT_OF_SIGHT_UNITS = 10000.0F;
    const XMVECTOR here = XMLoadFloat2(&_state.ship.flight.position);
    float best = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const std::optional<XMFLOAT2> there = PlaceOf(_state, SelectedKind::Raider, i);
      if (!there.has_value())
      {
        continue;
      }
      const float distance = XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&*there), here))) +
                             (_state.contacts[i].state == ContactState::Seen ? 0.0F : OUT_OF_SIGHT_UNITS);
      if (distance < best)
      {
        best = distance;
        Select(SelectedKind::Raider, i);
      }
    }
  }

  void Selection::Step(const BattleSnapshot& _state, const SelectionInput& _input) noexcept
  {
    if (!Place(_state).has_value())
    {
      Clear();
    }
    if (_input.clickPlace.has_value())
    {
      SelectNearest(_state, *_input.clickPlace);
    }
    if (_input.wantsNext)
    {
      const bool isRaiderSeen = std::ranges::contains(_state.contacts, ContactState::Seen, &Contact::state);
      if (IsAtWrecks(_state) && !isRaiderSeen)
      {
        SelectNext(_state, SelectedKind::DriftingWreck, DRIFTING_WRECK_COUNT);
      }
      else
      {
        SelectNext(_state, SelectedKind::Raider, RAIDER_COUNT);
      }
    }
    if (_input.wantsNearest && m_kind != SelectedKind::Raider)
    {
      SelectNearestRaider(_state);
    }
    if (_input.wantsCloserLook && m_kind == SelectedKind::Raider)
    {
      m_isConsidering = true; // Closing the details does not stop the scanner.
      m_showsDetails = !m_showsDetails;
    }
  }

  std::uint8_t Selection::ContactIndex() const noexcept
  {
    return m_kind == SelectedKind::Raider ? static_cast<std::uint8_t>(m_index) : NO_TARGET;
  }

  std::optional<XMFLOAT2> Selection::Place(const BattleSnapshot& _state) const noexcept
  {
    return PlaceOf(_state, m_kind, m_index);
  }

} // namespace Game
