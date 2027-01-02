#pragma once

#include "Newcomer.h"
#include "Obstacles.h"
#include "Story.h"
#include "Warren.h"

namespace GameLogicTests
{

  /// Somebody who plays the first evening for the first time. Flies and fights like the Newcomer, goes where the next thing is, holds F there,
  /// and in the station clicks on. Whoever has the caller also looks at everything there, and asks everybody.
  class EveningPlayer
  {
  public:
    explicit EveningPlayer(std::uint32_t _seed, Game::Person _receiver = Game::Person::Suri)
      : m_newcomer(_seed + 11, 0.4F + 0.5F * static_cast<float>(_seed * 37 % 101) / 100.0F, true),
        m_receiver(_receiver)
    {
    }

    Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      Game::BattleCommand command = Choose(_state, _rocks);
      m_unsticker.Step(command, _state.ship.flight);
      return command;
    }

  private:
    Game::BattleCommand Choose(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      if (_state.isDocked)
      {
        Game::BattleCommand command;
        constexpr std::uint32_t CLICK_TICKS = Game::TICKS_PER_SECOND;
        if (m_tick++ % CLICK_TICKS == 0)
        {
          command.story = Click(_state);
        }
        return command;
      }
      // Nobody follows a trace through the walls of the Warren. Whoever is there comes into sight on the way.
      const DirectX::XMFLOAT2& here = _state.ship.flight.position;
      const auto isThere = [&](const Game::Contact& _contact)
      {
        constexpr float NEAR_WARREN_UNITS = 500.0F;
        const bool isAtWarren = DistanceBetween(_contact.position, Game::WARREN_PLACE) < NEAR_WARREN_UNITS ||
                                DistanceBetween(here, Game::WARREN_PLACE) < NEAR_WARREN_UNITS;
        constexpr float NEAR_UNITS = 150.0F; // From further away somebody is often seen over rocks that stop a ship.
        const bool isReached = Game::UnitsFromWarren(_contact.position) > Game::WARREN_UNITS || _contact.noticeFraction >= 1.0F ||
                               DistanceBetween(_contact.position, here) < NEAR_UNITS;
        return (_contact.state == Game::ContactState::Seen && isReached) || (_contact.state == Game::ContactState::Trace && !isAtWarren);
      };
      const Game::StoryStep step = Game::StepOf(_state.story);
      if (std::ranges::any_of(_state.contacts, isThere))
      {
        return m_newcomer.Decide(_state, _rocks);
      }
      if (step == Game::StoryStep::FirstRaider)
      {
        return {}; // It comes by itself.
      }
      if (!_state.piles.empty())
      {
        return GoAndHold(_state, _state.piles.back().position, Game::CALLER_REACH_UNITS, _rocks);
      }
      if (step == Game::StoryStep::FindBreaker)
      {
        return GoAndHold(_state, Game::BREAKER_PLACE, Game::WORK_REACH_UNITS, _rocks);
      }
      if (step == Game::StoryStep::Open || (step == Game::StoryStep::WithCaller && !CanPay(_state)))
      {
        return BringMore(_state, _rocks);
      }
      return GoAndHold(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
    }

    /// After the evening: what is on board and at home is enough for somebody who wants it.
    [[nodiscard]] static bool CanPay(const Game::BattleSnapshot& _state) noexcept
    {
      Game::Parts all = _state.storedParts;
      all.Add(_state.locker);
      const auto isEnough = [&](Game::Person _person)
      {
        const Game::Parts wanted = Game::WantOf(_state.story, _person);
        return !wanted.IsEmpty() && all.Has(wanted);
      };
      return isEnough(Game::Person::Ines) || isEnough(Game::Person::Marrow);
    }

    /// Takes one find after another, because each of them calls a Raider, and goes inside when there is nobody left.
    Game::BattleCommand BringMore(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      if (_state.ship.holdCount > 0)
      {
        return GoAndHold(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
      }
      if (_state.outcome == Game::Outcome::Won)
      {
        return GoAndHold(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks); // New ones come while nobody looks.
      }
      Game::Parts all = _state.storedParts;
      all.Add(_state.locker);
      if (Game::NeedsLenses(_state.story) && all.Of(Game::PartKind::Coil) > 1 && all.Of(Game::PartKind::Lens) == 0)
      {
        return GoAndHold(_state, Game::KEY_PLACE, Game::WORK_REACH_UNITS, _rocks); // Only the guards of the Warren have one.
      }
      for (std::size_t i = 0; i < Game::FIND_COUNT; ++i)
      {
        if (_state.finds[i].state == Game::FindState::Unknown || _state.finds[i].state == Game::FindState::Floating)
        {
          const bool isKnown = _state.finds[i].state == Game::FindState::Floating;
          return GoAndHold(_state, isKnown ? _state.finds[i].position : Game::FIND_PLACES[i], Game::WORK_REACH_UNITS, _rocks);
        }
      }
      return m_newcomer.Decide(_state, _rocks);
    }

    Game::BattleCommand GoAndHold(const Game::BattleSnapshot& _state, const DirectX::XMFLOAT2& _place, float _reachUnits,
                                  std::span<const Game::Rock> _rocks)
    {
      Game::BattleCommand command;
      const bool isNear = DistanceBetween(_place, _state.ship.flight.position) < _reachUnits * 0.8F;
      // In a straight line from or to the Warren there is only rock.
      const DirectX::XMFLOAT2& here = _state.ship.flight.position;
      const bool isBlocked = Game::FindRockBetween(DirectX::XMLoadFloat2(&here), DirectX::XMLoadFloat2(&_place), _rocks) != nullptr;
      const DirectX::XMFLOAT2 next = isBlocked ? Game::NextOnWay(here, _place) : _place;
      const bool isOnWay = Game::WarrenPartAt(here) != Game::WarrenPart::Outside &&
                           Game::FindRockBetween(DirectX::XMLoadFloat2(&here), DirectX::XMLoadFloat2(&next), _rocks) == nullptr;
      m_newcomer.Fly(command, _state.ship.flight, next, isNear, isOnWay ? std::span<const Game::Rock>{} : _rocks);
      command.work = isNear;
      return command;
    }

    [[nodiscard]] Game::StoryCommand Click(const Game::BattleSnapshot& _state) const noexcept
    {
      const Game::Story& story = _state.story;
      const Game::StoryStep step = Game::StepOf(story);
      if (step < Game::StoryStep::GiveCaller)
      {
        const bool isEvening = step < Game::StoryStep::Open;
        return {.action = isEvening ? Game::StoryAction::GoOn : Game::StoryAction::Leave, .person = {}, .word = {}};
      }
      for (std::size_t word = 0; word < Game::WORD_COUNT; ++word)
      {
        const Game::Word asked = static_cast<Game::Word>(word);
        if (!story.Knows(asked) && word < Game::THING_COUNT)
        {
          return {.action = Game::StoryAction::Look, .person = {}, .word = asked};
        }
        for (std::size_t person = 0; person < Game::PERSON_COUNT && story.Knows(asked); ++person)
        {
          if (!story.HasAsked(static_cast<Game::Person>(person), asked))
          {
            return {.action = Game::StoryAction::Ask, .person = static_cast<Game::Person>(person), .word = asked};
          }
        }
      }
      if (story.caller == Game::CallerState::Aboard)
      {
        return {.action = Game::StoryAction::Give, .person = m_receiver, .word = {}};
      }
      // Whoever can be paid. Suri's friend pays Ines first, and Renn's friend Marrow.
      const bool isInesFirst = m_receiver == Game::Person::Suri;
      for (const Game::Person person : {isInesFirst ? Game::Person::Ines : Game::Person::Marrow, Game::Person::Ines, Game::Person::Marrow})
      {
        const Game::Parts wanted = Game::WantOf(story, person);
        if (!wanted.IsEmpty() && _state.storedParts.Has(wanted))
        {
          return {.action = Game::StoryAction::Pay, .person = person, .word = {}};
        }
      }
      return {.action = Game::StoryAction::Leave, .person = {}, .word = {}};
    }

    Newcomer m_newcomer;
    Unsticker m_unsticker;
    Game::Person m_receiver;
    std::uint32_t m_tick = 0;
  };

} // namespace GameLogicTests
