#include "pch.h"

#include "GrowthLines.h"

#include "SkillTexts.h"

#include <format>
#include <utility>

namespace Game
{

  namespace
  {

    /// Since the very first level, so that it goes on over a new one.
    float TotalExperience(const Progress& _progress) noexcept
    {
      float total = _progress.experience;
      for (int level = 1; level < _progress.level; ++level)
      {
        total += ExperienceNeeded(level);
      }
      return total;
    }

  } // namespace

  void GrowthLines::Add(std::string _text, Tone _tone)
  {
    constexpr std::size_t MAX_LINES = 5;
    if (m_lines.size() >= MAX_LINES)
    {
      m_lines.erase(m_lines.begin());
    }
    m_lines.push_back({.text = std::move(_text), .tone = _tone});
  }

  void GrowthLines::Step(const BattleSnapshot& _state, float _frameSeconds)
  {
    constexpr float LINE_SECONDS = 9.0F;
    for (Line& line : m_lines)
    {
      line.ageSeconds += _frameSeconds;
    }
    std::erase_if(m_lines, [](const Line& _line) { return _line.ageSeconds > LINE_SECONDS; });
    m_headlineSeconds -= _frameSeconds;
    if (m_headlineSeconds <= 0.0F)
    {
      m_headline.clear();
    }

    const Progress& now = _state.ship.progress;
    const Progress& before = m_before.ship.progress;
    if (m_hasBefore)
    {
      for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
      {
        const Contact& contact = _state.contacts[i];
        if (contact.state == ContactState::Destroyed && m_before.contacts[i].state != ContactState::Destroyed && contact.level > 0)
        {
          Add(std::format("The {} of level {} is destroyed", contact.kind == RaiderKind::Ram ? "Ram" : "Lurker", contact.level),
              Tone::News);
        }
      }
      for (std::size_t i = 0; i < SKILL_COUNT; ++i)
      {
        if (now.skills[i].points > before.skills[i].points)
        {
          const std::string start = std::format("Better at {}: ", TextOf(static_cast<Skill>(i)).name);
          std::erase_if(m_lines,
                        [&start](const Line& _line) { return _line.text.starts_with(start); }); // Only the last word on each skill.
          const bool isAtLimit = now.skills[i].points >= SkillLimitAt(now.level);
          Add(std::format("{}{}{}", start, now.skills[i].points, isAtLimit ? ", the most at this level" : ""), Tone::Skill);
        }
      }
      const float gained = TotalExperience(now) - TotalExperience(before);
      if (gained >= 1.0F)
      {
        Add(std::format("Experience: {:.0f}", gained), Tone::Experience);
      }
      if (now.level > before.level)
      {
        constexpr float HEADLINE_SECONDS = 6.0F;
        m_headline = std::format("Level {}. The crew can learn more now", now.level);
        m_headlineSeconds = HEADLINE_SECONDS;
      }
    }
    m_before = _state;
    m_hasBefore = true;
  }

} // namespace Game
