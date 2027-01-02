#include "pch.h"

#include "FightLog.h"

#include "Obstacles.h"
#include "PartsTexts.h"
#include "ProgressText.h"
#include "SalvageTexts.h"
#include "SkillTexts.h"
#include "StoryTexts.h"

#include <format>

using namespace DirectX;

namespace Game
{

  namespace
  {

    std::string_view NameOf(Silence _silence) noexcept
    {
      constexpr std::array<std::string_view, SILENCE_COUNT> NAMES{
        "ready",        "reloading", "reloading, overheated", "nothing selected", "attack is off", "behind a rock",
        "out of sight", "too far",   "beside the nose"};
      return NAMES[static_cast<std::size_t>(_silence)];
    }

    std::string_view NameOf(ContactState _state) noexcept
    {
      constexpr std::array<std::string_view, 5> NAMES{"unknown", "trace", "last known place", "in sight", "destroyed"};
      return NAMES[static_cast<std::size_t>(_state)];
    }

    std::string_view NameOf(Outcome _outcome) noexcept
    {
      constexpr std::array<std::string_view, 4> NAMES{"waiting for the first key", "fighting", "won", "lost"};
      return NAMES[static_cast<std::size_t>(_outcome)];
    }

    /// With its number, because there are two Lurkers.
    std::string NameOf(const BattleSnapshot& _state, std::size_t _index)
    {
      constexpr std::array<std::string_view, RAIDER_KIND_COUNT> KINDS{"Something", "Ram", "Lurker"};
      return std::format("{} {}", KINDS[static_cast<std::size_t>(_state.contacts[_index].kind)], _index + 1);
    }

    /// Where the target is, the way the cannon looks at it.
    std::string DescribeTarget(const BattleSnapshot& _state, std::uint8_t _index)
    {
      if (_index >= RAIDER_COUNT)
      {
        return "nothing";
      }
      const Contact& contact = _state.contacts[_index];
      const float units =
        XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&contact.position), XMLoadFloat2(&_state.ship.flight.position))));
      return std::format("{}, {}{}, {:.0f} units, {:+.0f} degrees", NameOf(_state, _index), NameOf(contact.state),
                         contact.wouldBringOthers ? ", another one would hear it" : "", units,
                         XMConvertToDegrees(TurnToContact(_state, _index)));
    }

  } // namespace

  FightLog::FightLog()
    : m_rocks(BuildRockField())
  {
    m_lines.emplace_back(std::format("The cannon reaches {:.0f} units, and {:.0f} degrees to either side of the nose. Left is negative.",
                                     GUN_REACH_UNITS, XMConvertToDegrees(GUN_HALF_ARC_RADIANS)));
  }

  void FightLog::Note(std::string_view _text)
  {
    m_lines.emplace_back(std::format("{:8.2f}  {}", m_seconds, _text));
  }

  std::vector<std::string> FightLog::TakeLines()
  {
    return std::exchange(m_lines, {});
  }

  void FightLog::Step(const BattleSnapshot& _state, const LogFrame& _frame)
  {
    m_seconds += _frame.frameSeconds;
    if (!_frame.pressed.empty())
    {
      Note(std::format("KEY      {}", _frame.pressed));
    }
    if (_state.outcome != m_before.outcome || _state.scenario != m_before.scenario)
    {
      Note(
        std::format("GAME     {}, {}", _state.scenario == Scenario::Salvage ? "with the wreck" : "only the fight", NameOf(_state.outcome)));
      if (m_before.outcome == Outcome::Fighting)
      {
        Summarize();
      }
    }
    if (_state.ship.isPod != m_before.ship.isPod)
    {
      Note(_state.ship.isPod ? "POD      the ship is lost, and the pod charges its jump" : "POD      jumped home. A new Wren");
      if (_state.ship.isPod)
      {
        Summarize();
      }
    }
    StepProgress(_state);
    StepFinds(_state);
    StepParts(_state);
    StepStory(_state);
    if (_frame.targetIndex != m_targetBefore)
    {
      Note(std::format("SELECT   {}", DescribeTarget(_state, _frame.targetIndex)));
    }
    if (_frame.isAttacking != m_wasAttacking)
    {
      Note(std::format("ATTACK   {}", _frame.isAttacking ? "on" : "off"));
    }
    if (_state.outcome == Outcome::Fighting)
    {
      if (m_before.outcome == Outcome::Fighting)
      {
        StepContacts(_state);
        StepShip(_state);
      }
      StepSilence(_state, _frame);
      m_untilStateSeconds -= _frame.frameSeconds;
      if (m_untilStateSeconds <= 0.0F)
      {
        AddState(_state, _frame);
        m_untilStateSeconds = 1.0F;
      }
    }
    m_before = _state;
    m_targetBefore = _frame.targetIndex;
    m_wasAttacking = _frame.isAttacking;
  }

  void FightLog::StepContacts(const BattleSnapshot& _state)
  {
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const Contact& now = _state.contacts[i];
      const Contact& before = m_before.contacts[i];
      if (now.state != before.state)
      {
        const std::string level = now.level > 0 ? std::format(", level {}", now.level) : "";
        Note(std::format("RAIDER   {}: {}{}", NameOf(_state, i), NameOf(now.state), level));
      }
      if (now.isRunningHome && !before.isRunningHome)
      {
        Note(std::format("RAIDER   {}: runs for home", NameOf(_state, i)));
      }
      if (now.state == ContactState::Seen && before.state == ContactState::Seen)
      {
        if (now.hullFraction < before.hullFraction && now.sinceHitSeconds < before.sinceHitSeconds)
        {
          // The front of a Ram stops most of a shot. Then the bar does not move by a pixel, and it looks as if nothing was hit.
          const float offNose =
            TurnTowards(now.headingRadians, XMVectorSubtract(XMLoadFloat2(&_state.ship.flight.position), XMLoadFloat2(&now.position)));
          Note(std::format("HIT      {}: hull {:.1f} of 100, lost {:.1f}. You are {:.0f} degrees off its nose{}", NameOf(_state, i),
                           now.hullFraction * 100.0F, (before.hullFraction - now.hullFraction) * 100.0F,
                           std::abs(XMConvertToDegrees(offNose)), now.isOpen ? ", and it is open" : ""));
        }
        if (now.noticeFraction >= 1.0F && before.noticeFraction < 1.0F)
        {
          Note(std::format("RAIDER   {}: attacks", NameOf(_state, i)));
        }
        if (now.isCalling && !before.isCalling)
        {
          Note(std::format("RAIDER   {}: calls, and another one hears it", NameOf(_state, i)));
        }
      }
    }
  }

  void FightLog::StepProgress(const BattleSnapshot& _state)
  {
    const Progress& now = _state.ship.progress;
    const Progress& before = m_before.ship.progress;
    if (now.level != before.level || now.experience != before.experience)
    {
      Note(std::format("LEVEL    {}, experience {:.0f} of {:.0f}", now.level, now.experience, ExperienceNeeded(now.level)));
    }
    for (std::size_t i = 0; i < SKILL_COUNT; ++i)
    {
      if (now.skills[i].points != before.skills[i].points)
      {
        Note(std::format("SKILL    {} {} of {}", RecordNameOf(static_cast<Skill>(i)), now.skills[i].points, SkillLimitAt(now.level)));
      }
    }
  }

  void FightLog::StepFinds(const BattleSnapshot& _state)
  {
    constexpr std::array<std::string_view, 5> NAMES{"back in the wreck", "floats", "in the hold", "in storage", "on the ship"};
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const FindState now = _state.finds[i].state;
      if (now != m_before.finds[i].state)
      {
        Note(std::format("FIND     {}: {}. {} in the hold", RecordNameOf(static_cast<FindKind>(i)), NAMES[static_cast<std::size_t>(now)],
                         _state.ship.holdCount));
      }
    }
  }

  void FightLog::StepParts(const BattleSnapshot& _state)
  {
    if (_state.piles.size() != m_before.piles.size())
    {
      std::string piles;
      for (const PartPile& pile : _state.piles)
      {
        piles += std::format("{}{} at {:.0f} {:.0f}", piles.empty() ? "" : ", ", TextOf(pile.parts), pile.position.x, pile.position.y);
      }
      Note(std::format("PARTS    floating: {}", piles.empty() ? "nothing" : piles));
    }
    if (_state.locker != m_before.locker || _state.storedParts != m_before.storedParts)
    {
      const auto orNothing = [](const Parts& _parts) { return _parts.IsEmpty() ? std::string("nothing") : TextOf(_parts); };
      Note(std::format("PARTS    in the locker: {}. At home: {}", orNothing(_state.locker), orNothing(_state.storedParts)));
    }
  }

  void FightLog::StepStory(const BattleSnapshot& _state)
  {
    const Story& now = _state.story;
    const Story& before = m_before.story;
    if (_state.isDocked != m_before.isDocked)
    {
      Note(std::format("STORY    {}", _state.isDocked ? "goes into the station" : "leaves the station"));
    }
    if (_state.ship.isTowing != m_before.ship.isTowing)
    {
      const XMFLOAT2& place = _state.courier.position;
      Note(std::format("COURIER  {} at {:.0f} {:.0f}", _state.ship.isTowing ? "on the cable" : "off the cable", place.x, place.y));
    }
    if (StepOf(now) != StepOf(before))
    {
      constexpr std::array<std::string_view, 20> STEPS{"arrive",
                                                       "find the breaker",
                                                       "bring the breaker home",
                                                       "see the beds",
                                                       "the first Raider",
                                                       "come home",
                                                       "open",
                                                       "find the Warren",
                                                       "go into the Warren",
                                                       "break the wall",
                                                       "take the key",
                                                       "bring the key home",
                                                       "read the list",
                                                       "find the courier",
                                                       "read the letter",
                                                       "bring the courier home",
                                                       "send the courier off",
                                                       "find the forty",
                                                       "give the caller away",
                                                       "with the caller"};
      static_assert(STEPS.size() == static_cast<std::size_t>(StoryStep::WithCaller) + 1);
      Note(std::format("STEP     {}", STEPS[static_cast<std::size_t>(StepOf(now))]));
    }
    if (now.power != before.power)
    {
      constexpr std::array<std::string_view, 4> POWERS{"dark", "emergency light", "the breaker is on board", "all lamps on"};
      Note(std::format("STORY    the station: {}", POWERS[static_cast<std::size_t>(now.power)]));
    }
    if (now.caller != before.caller)
    {
      constexpr std::array<std::string_view, 5> CALLERS{"nowhere", "left by a Raider", "on board", "given to Suri", "given to Renn"};
      Note(std::format("STORY    the caller: {}", CALLERS[static_cast<std::size_t>(now.caller)]));
    }
    if (now.isCallerShared && !before.isCallerShared)
    {
      Note("STORY    Ines laid a line: both have the caller");
    }
    if (now.raiderCount != before.raiderCount)
    {
      Note(std::format("STORY    Raiders destroyed: {} of {}", now.raiderCount, MOST_RAIDERS));
    }
    if (now.lineCount != before.lineCount)
    {
      Note(std::format("STORY    lines heard: {}", now.lineCount));
    }
    StepSecondShip(now.secondShip, before.secondShip);
    constexpr std::array<std::string_view, WORD_COUNT> WORDS{"The made beds", "The fire",       "The duty list", "The light switch",
                                                             "The caller",    "The first line", "The coils",     "The still"};
    constexpr std::array<std::string_view, PERSON_COUNT> PEOPLE{"Ines", "Renn", "Suri", "Marrow"};
    for (std::size_t word = 0; word < WORD_COUNT; ++word)
    {
      const Word about = static_cast<Word>(word);
      if (now.Knows(about) && !before.Knows(about))
      {
        Note(std::format("STORY    knows: {}", WORDS[word]));
      }
      for (std::size_t person = 0; person < PERSON_COUNT; ++person)
      {
        if (now.HasAsked(static_cast<Person>(person), about) && !before.HasAsked(static_cast<Person>(person), about))
        {
          Note(std::format("STORY    asks {} about: {}", PEOPLE[person], WORDS[word]));
        }
      }
    }
  }

  void FightLog::StepSecondShip(const SecondShip& _now, const SecondShip& _before)
  {
    if (_now.isLookedAt && !_before.isLookedAt)
    {
      Note("RAM      knows what it needs");
    }
    if (_now.isIceAboard && !_before.isIceAboard)
    {
      Note("RAM      ice on board");
    }
    constexpr std::array<std::string_view, RAM_SECTION_COUNT> SECTIONS{"fuel", "engine", "cooling", "eyes"};
    for (std::size_t i = 0; i < RAM_SECTION_COUNT; ++i)
    {
      if (_now.isDone[i] && !_before.isDone[i])
      {
        Note(std::format("RAM      has its {}", SECTIONS[i]));
      }
    }
    if (_now.flown != _before.flown || _now.hasChosen != _before.hasChosen)
    {
      constexpr std::array<std::string_view, OWN_SHIP_COUNT> SHIPS{"the Wren", "the Ram with our shield", "the Ram with their call sign"};
      Note(std::format("RAM      flies now: {}", SHIPS[static_cast<std::size_t>(_now.flown)]));
    }
  }

  void FightLog::StepShip(const BattleSnapshot& _state)
  {
    const CombatShip& ship = _state.ship;
    if (ship.sinceHurtSeconds < m_before.ship.sinceHurtSeconds && !ship.isPod)
    {
      Note(std::format("HURT     shield {:.0f}, hull {:.0f} of 100", ship.shield, ship.HullFraction() * 100.0F));
    }
    if (ship.sinceShotSeconds < m_before.ship.sinceShotSeconds)
    {
      const Ability gun = ship.abilities.last;
      constexpr std::array<std::string_view, ABILITY_COUNT + 1> ABILITIES{"", "Cannon", "Lance", "Burner", "Vent", "Jam"};
      m_shotCount += gun == Ability::Cannon ? 1 : 0;
      Note(std::format("FIRES    {}", ABILITIES[static_cast<std::size_t>(gun)]));
    }
  }

  void FightLog::StepSilence(const BattleSnapshot& _state, const LogFrame& _frame)
  {
    const Silence silence = WhySilent(_state, _frame.targetIndex, _frame.isAttacking, m_rocks);
    const auto isWaiting = [](Silence _s) { return _s == Silence::None || _s == Silence::Reloading || _s == Silence::Overheated; };
    if (silence != m_silence)
    {
      if (!isWaiting(silence) || !isWaiting(m_silence))
      {
        Note(isWaiting(silence)
               ? std::format("CANNON   can fire")
               : std::format("CANNON   silent: {}. Target: {}", NameOf(silence), DescribeTarget(_state, _frame.targetIndex)));
      }
      m_silence = silence;
      m_silenceSeconds = 0.0F;
      m_hasWarned = false;
    }
    m_silenceSeconds += _frame.frameSeconds;
    if (_frame.isAttacking)
    {
      m_spentSeconds[static_cast<std::size_t>(silence)] += _frame.frameSeconds;
    }
    // By everything that this side knows it has to fire. A slow connection explains some of it, but not this long.
    constexpr float UNEXPLAINED_SECONDS = 1.0F;
    if (silence == Silence::None && m_silenceSeconds > UNEXPLAINED_SECONDS && !m_hasWarned)
    {
      Note(
        std::format("CANNON   SILENT WITHOUT A REASON. The server does not agree. Target: {}", DescribeTarget(_state, _frame.targetIndex)));
      m_hasWarned = true;
    }
  }

  void FightLog::AddState(const BattleSnapshot& _state, const LogFrame& _frame)
  {
    const CombatShip& ship = _state.ship;
    Note(std::format(
      "STATE    at {:.0f} {:.0f}{}, nose {:.0f}, speed {:.0f}, shield {:.0f}, hull {:.0f}, heat {:.0f}{}, holds [{}], attack {}, "
      "cannon {}, target {}",
      ship.flight.position.x, ship.flight.position.y,
      IsInRegion(_state) ? std::string{} : std::format(" in sector {} {}", ship.sector.x, ship.sector.y),
      XMConvertToDegrees(ship.flight.headingRadians), XMVectorGetX(XMVector2Length(XMLoadFloat2(&ship.flight.velocity))), ship.shield,
      ship.HullFraction() * 100.0F, ship.HeatFraction() * 100.0F, ship.isOverheated ? " overheated" : "", _frame.held,
      _frame.isAttacking ? "on" : "off", NameOf(m_silence), DescribeTarget(_state, _frame.targetIndex)));
  }

  void FightLog::Summarize()
  {
    float total = 0.0F;
    for (const float seconds : m_spentSeconds)
    {
      total += seconds;
    }
    if (total <= 0.0F)
    {
      return;
    }
    std::string text = std::format("SUMMARY  attack on for {:.0f} seconds, {} shots of the cannon", total, m_shotCount);
    const auto shareOf = [&](Silence _silence) { return m_spentSeconds[static_cast<std::size_t>(_silence)] / total * 100.0F; };
    text += std::format(". In reach {:.0f}%", shareOf(Silence::None) + shareOf(Silence::Reloading) + shareOf(Silence::Overheated));
    for (const Silence silence : {Silence::BesideNose, Silence::TooFar, Silence::BehindRock, Silence::OutOfSight, Silence::NothingSelected})
    {
      text += std::format(", {} {:.0f}%", NameOf(silence), shareOf(silence));
    }
    Note(text);
    m_spentSeconds = {};
    m_shotCount = 0;
  }

} // namespace Game
