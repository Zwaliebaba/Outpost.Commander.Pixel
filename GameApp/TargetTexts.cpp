#include "pch.h"

#include "TargetTexts.h"

#include "Abilities.h"
#include "PartsTexts.h"
#include "SalvageTexts.h"
#include "SkillTexts.h"

#include <format>

namespace Game
{

  using Tone = TargetText::Tone;

  namespace
  {

    std::string_view OddsText(Odds _odds) noexcept
    {
      constexpr std::array<std::string_view, 6> TEXTS{"", "Leave now", "Bad odds", "Even fight", "Good odds", "Easy"};
      return TEXTS[static_cast<std::size_t>(_odds)];
    }

    Tone ToneOf(Odds _odds) noexcept
    {
      if (_odds <= Odds::Bad)
      {
        return Tone::Danger;
      }
      return _odds == Odds::Even ? Tone::Plain : Tone::Good;
    }

    std::string_view WeaknessOf(RaiderKind _kind) noexcept
    {
      return _kind == RaiderKind::Ram ? "Open after its charge" : "Lies open after its shots";
    }

    /// The traits that are known, such as "Warm, under power".
    std::string TraitsText(const Contact& _contact)
    {
      constexpr std::array<std::string_view, 3> HEATS{"", "cold", "warm"};
      constexpr std::array<std::string_view, 5> MOTIONS{"", "still", "drifting", "turning", "under power"};
      constexpr std::array<std::string_view, 2> MATERIALS{"", "metallic"};
      constexpr std::array<std::string_view, 3> RHYTHMS{"", "steady", "irregular"};
      std::string text;
      for (const std::string_view trait :
           {HEATS[static_cast<std::size_t>(_contact.heat)], MOTIONS[static_cast<std::size_t>(_contact.motion)],
            MATERIALS[static_cast<std::size_t>(_contact.material)], RHYTHMS[static_cast<std::size_t>(_contact.rhythm)]})
      {
        if (!trait.empty())
        {
          text += text.empty() ? "" : ", ";
          text += trait;
        }
      }
      if (!text.empty())
      {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
      }
      return text;
    }

    void AddLook(TargetText& _text, const Contact& _contact, bool _isConsidering)
    {
      if (_isConsidering)
      {
        _text.lookFraction = _contact.considerFraction;
        _text.lines.push_back({"Looking closer", Tone::Quiet});
      }
      else
      {
        _text.lines.push_back({"C: look closer", Tone::Quiet});
      }
    }

    /// Why the cannon fires, or why not. Otherwise silence looks like a defect.
    TargetText::Line DescribeAttack(const CombatShip& _ship, const Contact& _contact, bool _isAttacking)
    {
      if (!_isAttacking)
      {
        return {"1: attack", Tone::Quiet};
      }
      const bool isSeen = _contact.state == ContactState::Seen;
      switch (
        FindTargetProblem(_ship, Ability::Cannon, isSeen ? std::optional<AimTarget>{{_contact.position, _contact.velocity}} : std::nullopt))
      {
      case TargetProblem::NoTarget:
        return {"Out of sight, the guns wait", Tone::Danger};
      case TargetProblem::TooFar:
        return {"Too far for the guns", Tone::Danger};
      case TargetProblem::BesideNose:
        return {"Turn the nose towards it", Tone::Danger};
      default:
        return {"The guns fire", Tone::Good};
      }
    }

    TargetText DescribeRaider(const Contact& _contact, int _level, bool _isConsidering)
    {
      constexpr std::array<std::string_view, RAIDER_KIND_COUNT> NAMES{"Something", "Ram", "Lurker"};
      TargetText text;
      text.title = NAMES[static_cast<std::size_t>(_contact.kind)];
      text.title += _contact.level > 0 ? std::format(", level {}", _contact.level) : "";
      if (_contact.state == ContactState::Seen)
      {
        text.hullFraction = _contact.hullFraction;
        const bool isSure = _contact.noticeFraction >= 1.0F;
        const TargetText::Line seeing = isSure ? TargetText::Line{"Sees you", Tone::Danger} : TargetText::Line{"Watches you", Tone::Plain};
        const TargetText::Line blind =
          isSure ? TargetText::Line{"Looks for you", Tone::Plain} : TargetText::Line{"Has not seen you", Tone::Good};
        text.lines.push_back(_contact.isSeeingYou ? seeing : blind);
        if (_contact.isUnderstood)
        {
          text.odds = _contact.odds;
          text.lines.push_back({std::string(OddsText(_contact.odds)), ToneOf(_contact.odds)});
          text.lines.push_back({DescribeDifference(_contact.level, _level), Tone::Plain});
          text.lines.push_back({std::string(WeaknessOf(_contact.kind)), Tone::Plain});
        }
        else
        {
          text.lines.push_back({"Never fought one of these", Tone::Plain});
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
        text.lines.push_back({"It was here. Now nobody knows", Tone::Quiet});
      }
      else if (_contact.rhythm == RhythmTrait::Unknown)
      {
        AddLook(text, _contact, _isConsidering);
      }
      else
      {
        text.lines.push_back({"Only your eyes can tell more", Tone::Quiet});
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
        text.lines.push_back({std::format("Carries {}", TextOf(cargo)), Tone::Plain});
      }
      if (_isAttacking || _state.contacts[_selection.Index()].state == ContactState::Seen)
      {
        text.lines.push_back(DescribeAttack(_state.ship, _state.contacts[_selection.Index()], _isAttacking));
      }
      return text;
    case SelectedKind::Find:
    {
      const auto kind = static_cast<FindKind>(_selection.Index());
      text.title = TextOf(kind).name;
      const int room = HOLD_SIZE - _state.ship.holdCount;
      text.lines = {{std::format("Goes on the {}", NameOf(FitPlaceOf(kind))), Tone::Plain},
                    {room > 0 ? std::format("Your hold has room for {}", room) : "Your hold is full", Tone::Quiet}};
      return text;
    }
    case SelectedKind::Wreck:
    {
      const bool isKnown = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state != FindState::Unknown; });
      const auto leftCount = std::ranges::count(_state.finds, FindState::Floating, &Find::state);
      text.title = isKnown ? "Farshield wreck" : "Signal";
      text.lines.push_back({"Metallic, cold, still", Tone::Plain});
      text.lines.push_back(
        {isKnown ? std::format("{} of {} finds left", leftCount, FIND_COUNT) : "Only your eyes can tell more", Tone::Quiet});
      return text;
    }
    case SelectedKind::Outpost:
      text.title = "Your outpost";
      text.lines = {{"Repairs you while you lie still", Tone::Good}, {"Keeps and fits what you bring", Tone::Plain}};
      return text;
    default:
      return std::nullopt;
    }
  }

  std::string_view AdviceAgainst(RaiderKind _kind) noexcept
  {
    return _kind == RaiderKind::Ram ? "Renn: Out of the red. Then it lies open" : "Renn: Let it shoot. Then it lies open";
  }

} // namespace Game
