#include "pch.h"

#include "TargetTexts.h"

#include "AbilityTexts.h"
#include "GameTexts.h"

#include <array>
#include <span>

using namespace Neuron;

namespace Game
{

  using Tone = TargetText::Tone;

  namespace
  {

    std::string_view OddsText(Odds _odds) noexcept
    {
      constexpr std::array<TextId, 5> IDS{TextId::OddsLeave, TextId::OddsBad, TextId::OddsEven, TextId::OddsGood, TextId::OddsEasy};
      return _odds == Odds::Unknown ? std::string_view{} : TextOf(IDS[static_cast<std::size_t>(_odds) - 1]);
    }

    Tone ToneOf(Odds _odds) noexcept
    {
      if (_odds <= Odds::Bad)
      {
        return Tone::Danger;
      }
      return _odds == Odds::Even ? Tone::Plain : Tone::Good;
    }

    /// The traits that are known, such as "Warm, under power".
    std::string TraitsText(const Contact& _contact)
    {
      constexpr std::array<TextId, 2> HEATS{TextId::TraitCold, TextId::TraitWarm};
      constexpr std::array<TextId, 4> MOTIONS{TextId::TraitStill, TextId::TraitDrifting, TextId::TraitTurning, TextId::TraitUnderPower};
      constexpr std::array<TextId, 1> MATERIALS{TextId::TraitMetallic};
      constexpr std::array<TextId, 2> RHYTHMS{TextId::TraitSteady, TextId::TraitIrregular};
      std::string text;
      // The first of each kind of trait is that nobody knows it.
      const auto add = [&text](std::span<const TextId> _ids, std::size_t _trait)
      {
        if (_trait > 0)
        {
          text += text.empty() ? "" : ", ";
          text += TextOf(_ids[_trait - 1]);
        }
      };
      add(HEATS, static_cast<std::size_t>(_contact.heat));
      add(MOTIONS, static_cast<std::size_t>(_contact.motion));
      add(MATERIALS, static_cast<std::size_t>(_contact.material));
      add(RHYTHMS, static_cast<std::size_t>(_contact.rhythm));
      return Capitalized(text);
    }

    void AddLook(TargetText& _text, const Contact& _contact, bool _isConsidering)
    {
      if (_isConsidering)
      {
        _text.lookFraction = _contact.considerFraction;
        _text.lines.push_back({std::string(TextOf(TextId::TargetLooking)), Tone::Quiet});
      }
      else
      {
        _text.lines.push_back({std::string(TextOf(TextId::TargetLook)), Tone::Quiet});
      }
    }

    /// Why the cannon fires, or why not. Otherwise silence looks like a defect.
    TargetText::Line DescribeAttack(const BattleSnapshot& _state, std::uint8_t _index, bool _isAttacking)
    {
      if (!_isAttacking)
      {
        return {std::string(TextOf(TextId::TargetAttack)), Tone::Quiet};
      }
      const AbilityReadiness readiness = ReadinessOf(Ability::Cannon, _state, _index, {});
      switch (readiness.targetBlock)
      {
      case Silence::NothingSelected:
      case Silence::OutOfSight:
      case Silence::BehindRock:
        return {std::string(TextOf(TextId::TargetOutOfSight)), Tone::Danger};
      case Silence::TooFar:
        return {std::string(TextOf(TextId::TargetTooFar)), Tone::Danger};
      case Silence::BesideNose:
        return {std::string(TextOf(TextId::TargetTurn)), Tone::Danger};
      default:
        break;
      }
      if (readiness.isHeatSlowed)
      {
        return {std::string(TextOf(TextId::TargetHeatSlowed)), Tone::Danger};
      }
      if (readiness.delay != AbilityDelay::None)
      {
        return {std::string(TextOf(readiness.delay == AbilityDelay::Shared ? TextId::TargetSharedCooldown : TextId::TargetReloading)),
                Tone::Quiet};
      }
      return {std::string(TextOf(TextId::TargetFires)), Tone::Good};
    }

    /// Whether this one can bring another. Nobody is told that it cannot, unless there is another one to be afraid of.
    std::optional<TargetText::Line> DescribeCall(const BattleSnapshot& _state, std::size_t _index)
    {
      const Contact& contact = _state.contacts[_index];
      if (contact.state != ContactState::Seen || contact.isFleeing)
      {
        return std::nullopt;
      }
      if (contact.wouldBringOthers)
      {
        return TargetText::Line{std::string(TextOf(TextId::TargetWouldCall)), Tone::Danger};
      }
      const auto isIdle = [](const Contact& _contact)
      { return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed && _contact.noticeFraction < 1.0F; };
      const bool isAnotherThere = std::ranges::count_if(_state.contacts, isIdle) > 1;
      return isAnotherThere && isIdle(contact) ? std::optional(TargetText::Line{std::string(TextOf(TextId::TargetIsAlone)), Tone::Good})
                                               : std::nullopt;
    }

    TargetText DescribeRaider(const Contact& _contact, int _level, bool _isConsidering)
    {
      TargetText text;
      const std::string name(_contact.kind == RaiderKind::Unknown ? TextOf(TextId::TargetSomething) : TextOf(_contact.kind).name);
      text.title =
        _contact.level > 0 ? FillText(TextOf(TextId::TargetLevel), {{"name", name}, {"level", std::to_string(_contact.level)}}) : name;
      if (_contact.state == ContactState::Seen)
      {
        text.hullFraction = _contact.hullFraction;
        text.isSeeingYou = _contact.isSeeingYou;
        // The eye says whether it sees you. Words are only for what lies between.
        if (const bool isSure = _contact.noticeFraction >= 1.0F; isSure != _contact.isSeeingYou)
        {
          text.lines.push_back({std::string(TextOf(isSure ? TextId::TargetLooksForYou : TextId::TargetWatchesYou)), Tone::Plain});
        }
        if (_contact.isUnderstood)
        {
          text.odds = _contact.odds;
          text.oddsLine = text.lines.size();
          text.lines.push_back({std::string(OddsText(_contact.odds)), ToneOf(_contact.odds)});
          text.lines.push_back({DescribeDifference(_contact.level, _level), Tone::Plain});
          text.lines.push_back({std::string(TextOf(_contact.kind).weakness), Tone::Plain});
        }
        else
        {
          text.lines.push_back({std::string(TextOf(TextId::TargetNeverFought)), Tone::Plain});
          text.lines.push_back({DescribeDifference(_contact.level, _level), Tone::Plain});
          AddLook(text, _contact, _isConsidering);
        }
        return text;
      }
      if (const std::string traits = TraitsText(_contact); !traits.empty())
      {
        text.lines.push_back({traits, Tone::Plain});
      }
      if (_contact.state == ContactState::LastKnown)
      {
        text.lines.push_back({std::string(TextOf(TextId::TargetLastKnown)), Tone::Quiet});
      }
      else if (_contact.rhythm == RhythmTrait::Unknown)
      {
        AddLook(text, _contact, _isConsidering);
      }
      else
      {
        text.lines.push_back({std::string(TextOf(TextId::TargetOnlyEyes)), Tone::Quiet});
      }
      return text;
    }

  } // namespace

  std::optional<TargetText> DescribeSelected(const BattleSnapshot& _state, const Selection& _selection, bool _isAttacking)
  {
    TargetText text;
    switch (_selection.Kind())
    {
    case SelectedKind::Raider:
      text = DescribeRaider(_state.contacts[_selection.Index()], _state.ship.progress.level, _selection.IsConsidering());
      if (_state.story.Knows(Word::Still) && HasSalvage(_state.scenario) && _state.contacts[_selection.Index()].kind != RaiderKind::Unknown)
      {
        const Parts cargo = PartsLeftBy(_selection.Index());
        text.lines.push_back({FillText(TextOf(TextId::TargetCarries), {{"parts", TextOf(cargo)}}), Tone::Plain});
      }
      if (std::optional<TargetText::Line> call = DescribeCall(_state, _selection.Index()); call.has_value())
      {
        text.lines.push_back(std::move(*call));
      }
      if (_isAttacking || _state.contacts[_selection.Index()].state == ContactState::Seen)
      {
        text.lines.push_back(DescribeAttack(_state, _selection.ContactIndex(), _isAttacking));
      }
      return text;
    case SelectedKind::Find:
    {
      const auto kind = static_cast<FindKind>(_selection.Index());
      text.title = TextOf(kind).name;
      const int room = HOLD_SIZE - _state.ship.holdCount;
      text.lines = {{std::string(TextOf(FitPlaceOf(kind)).goesOn), Tone::Plain},
                    {room > 0 ? FillText(TextOf(TextId::TargetHoldRoom), {{"count", std::to_string(room)}})
                              : std::string(TextOf(TextId::TargetHoldFull)),
                     Tone::Quiet}};
      return text;
    }
    case SelectedKind::Wreck:
    {
      const bool isKnown = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state != FindState::Unknown; });
      const auto leftCount = std::ranges::count(_state.finds, FindState::Floating, &Find::state);
      text.title = TextOf(isKnown ? TextId::TargetWreck : TextId::PlaceSignal);
      text.lines.push_back({std::string(TextOf(TextId::TargetWreckTraits)), Tone::Plain});
      text.lines.push_back(
        {isKnown ? FillText(TextOf(TextId::TargetFindsLeft), {{"count", std::to_string(leftCount)}, {"all", std::to_string(FIND_COUNT)}})
                 : std::string(TextOf(TextId::TargetOnlyEyes)),
         Tone::Quiet});
      return text;
    }
    case SelectedKind::Outpost:
      text.title = TextOf(TextId::TargetOutpost);
      text.lines = {{std::string(TextOf(TextId::TargetRepairs)), Tone::Good}, {std::string(TextOf(TextId::TargetKeeps)), Tone::Plain}};
      return text;
    default:
      return std::nullopt;
    }
  }

  const RaiderText& TextOf(RaiderKind _kind) noexcept
  {
    return TextsInUse().raiders[static_cast<std::size_t>(_kind)];
  }

} // namespace Game
