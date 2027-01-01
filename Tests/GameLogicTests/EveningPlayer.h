#pragma once

#include "Newcomer.h"
#include "Story.h"

namespace GameLogicTests
{

  /// Somebody who plays the first evening for the first time. Flies and fights like the Newcomer, goes where the next thing is, holds F there,
  /// and in the station clicks on one thing after another until everything has been seen and asked.
  class EveningPlayer
  {
  public:
    EveningPlayer(std::uint32_t _seed, Game::Person _receiver, bool _isHasty = false)
      : m_newcomer(_seed + 11, 0.4F + 0.5F * static_cast<float>(_seed * 37 % 101) / 100.0F, true),
        m_receiver(_receiver),
        m_isHasty(_isHasty)
    {
    }

    Game::BattleCommand Decide(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      if (_state.outcome == Game::Outcome::Lost)
      {
        return {.input = {}, .aimPosition = {}, .restart = true};
      }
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
      const auto isThere = [](const Game::Contact& _contact)
      { return _contact.state == Game::ContactState::Seen || _contact.state == Game::ContactState::Trace; };
      const Game::Story& story = _state.story;
      const bool isRunning = story.power != Game::Power::Dark;
      if (isRunning && std::ranges::any_of(_state.contacts, isThere))
      {
        return m_newcomer.Decide(_state, _rocks);
      }
      if (isRunning && !_state.piles.empty())
      {
        return GoAndHold(_state, _state.piles.back().position, Game::CALLER_REACH_UNITS, _rocks);
      }
      if (isRunning && story.caller == Game::CallerState::Floating)
      {
        return GoAndHold(_state, _state.callerPlace, Game::CALLER_REACH_UNITS, _rocks);
      }
      if (story.power == Game::Power::Emergency)
      {
        return GoAndHold(_state, Game::BREAKER_PLACE, Game::WORK_REACH_UNITS, _rocks);
      }
      const bool hasFind = std::ranges::any_of(_state.finds, [](const Game::Find& _f) { return _f.state >= Game::FindState::Carried; });
      if (story.raiderCount > 0 && story.caller == Game::CallerState::Nowhere)
      {
        return BringMore(_state, _rocks);
      }
      if (story.power == Game::Power::Full && story.caller == Game::CallerState::Nowhere && !hasFind)
      {
        return GoAndHold(_state, Game::FIND_PLACES[0], Game::WORK_REACH_UNITS, _rocks);
      }
      if (story.IsGiven() && !CanPay(_state))
      {
        return BringMore(_state, _rocks);
      }
      return GoAndHold(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
    }

  private:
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

    /// Takes one find after another, because each of them calls a Raider, and plays another round when there is nobody left.
    Game::BattleCommand BringMore(const Game::BattleSnapshot& _state, std::span<const Game::Rock> _rocks)
    {
      if (_state.ship.holdCount > 0)
      {
        return GoAndHold(_state, Game::DOCK_PLACE, Game::DOCK_RADIUS_UNITS, _rocks);
      }
      if (_state.outcome == Game::Outcome::Won)
      {
        return {.input = {}, .aimPosition = {}, .restart = true};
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
      m_newcomer.Fly(command, _state.ship.flight, _place, isNear, _rocks);
      command.work = isNear;
      return command;
    }

    [[nodiscard]] Game::StoryCommand Click(const Game::BattleSnapshot& _state) const noexcept
    {
      const Game::Story& story = _state.story;
      if (story.power == Game::Power::BreakerAboard)
      {
        return {.action = Game::StoryAction::Repair, .person = {}, .word = {}};
      }
      const bool hasFind = std::ranges::any_of(_state.finds, [](const Game::Find& _f) { return _f.state >= Game::FindState::Carried; });
      if (story.power != Game::Power::Full || (m_isHasty && story.caller == Game::CallerState::Nowhere && !hasFind))
      {
        return {.action = Game::StoryAction::Leave, .person = {}, .word = {}};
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
    Game::Person m_receiver;
    bool m_isHasty; // Flies out as soon as the lamps are on, and looks around only when there is no way around it.
    std::uint32_t m_tick = 0;
  };

} // namespace GameLogicTests
