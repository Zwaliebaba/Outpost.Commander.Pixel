#include "pch.h"

#include "GameTexts.h"

#include "BinaryFile.h"
#include "StoryTexts.h"

#include <stdexcept>

namespace Game
{

  namespace
  {

    GameTexts g_texts; // Used by the thread that draws, and by no other.

    // In the order of TextId.
    constexpr auto LINE_IDS = std::to_array<std::string_view>({
      "advice.select",        "advice.attack",       "advice.behindRock",  "advice.outOfSight",
      "advice.tooFar",        "advice.turnLeft",     "advice.turnRight",   "level.same",
      "level.above",          "level.below",         "level.farBelow",     "quest.takeAnother",
      "quest.bringHome",      "quest.destroy",       "quest.fetchLost",    "quest.searchWreck",
      "quest.findSignal",     "prompt.unload",       "prompt.needsLight",  "prompt.take",
      "prompt.holdFull",      "callout.volleyHide",  "callout.volleyJam",  "callout.volleyOther",
      "callout.unload",       "callout.holdFull",    "callout.quietAgain", "callout.firstRaider",
      "callout.secondRaider", "callout.thirdRaider", "callout.lightFirst", "callout.touchCallsRaider",
      "callout.sixThings",    "callout.signal",
    });
    static_assert(LINE_IDS.size() == TEXT_COUNT && static_cast<std::size_t>(TextId::CalloutSignal) + 1 == TEXT_COUNT);

    void TakeSkills(GameTexts& _texts)
    {
      struct Row
      {
        std::string_view id;
        Person person;
      };
      constexpr std::array<Row, SKILL_COUNT> ROWS{{{"cannon", Person::Renn},
                                                   {"lance", Person::Renn},
                                                   {"burner", Person::Renn},
                                                   {"vent", Person::Ines},
                                                   {"shields", Person::Ines},
                                                   {"jam", Person::Suri}}};
      for (std::size_t i = 0; i < SKILL_COUNT; ++i)
      {
        const auto take = [&](std::string_view _what) { return _texts.table.Take(std::format("skill.{}.{}", ROWS[i].id, _what)); };
        _texts.skills[i] = {.name = take("name"), .person = NameOf(ROWS[i].person), .gain = take("gain"), .practice = take("practice")};
      }
    }

    void TakeAbilities(GameTexts& _texts)
    {
      struct Row
      {
        std::string_view key;
        std::string_view id;
      };
      constexpr std::array<Row, ABILITY_COUNT> ROWS{{{"1", "attack"}, {"2", "lance"}, {"3", "burner"}, {"4", "vent"}, {"E", "jam"}}};
      for (std::size_t i = 0; i < ABILITY_COUNT; ++i)
      {
        _texts.abilities[i + 1] = {.key = ROWS[i].key, .name = _texts.table.Take(std::format("ability.{}", ROWS[i].id))};
      }
    }

    void TakeFinds(GameTexts& _texts)
    {
      constexpr std::array<std::string_view, FIND_COUNT> IDS{"scanner", "plate", "shortCannon", "radiator", "deepShield", "afterburner"};
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const auto take = [&](std::string_view _what) { return _texts.table.Take(std::format("find.{}.{}", IDS[i], _what)); };
        _texts.finds[i] = {.name = take("name"),
                           .gain = take("gain"),
                           .cost = take("cost"),
                           .goodFor = take("goodFor"),
                           .badFor = take("badFor"),
                           .advice = take("advice")};
      }
      constexpr std::array<std::string_view, FIT_PLACE_COUNT> PLACES{"fitPlace.nose", "fitPlace.spine", "fitPlace.stern"};
      std::ranges::transform(PLACES, _texts.fitPlaces.begin(), [&](std::string_view _id) { return _texts.table.Take(_id); });
    }

  } // namespace

  GameTexts LoadGameTexts(const std::filesystem::path& _textFile)
  {
    const std::vector<std::byte> file = Neuron::ReadBinaryFile(_textFile);
    std::string json(file.size(), ' ');
    std::ranges::transform(file, json.begin(), [](std::byte _byte) { return static_cast<char>(_byte); });
    try
    {
      GameTexts texts{.table = Neuron::TextTable(json), .lines = {}, .skills = {}, .abilities = {}, .finds = {}, .fitPlaces = {}};
      std::ranges::transform(LINE_IDS, texts.lines.begin(), [&](std::string_view _id) { return texts.table.Take(_id); });
      TakeSkills(texts);
      TakeAbilities(texts);
      TakeFinds(texts);
      texts.table.RefuseUntaken();
      return texts;
    }
    catch (const std::runtime_error& error)
    {
      throw std::runtime_error(std::format("{}: {}", Neuron::FileNameOf(_textFile), error.what()));
    }
  }

  void UseTexts(GameTexts _texts)
  {
    g_texts = std::move(_texts);
  }

  const GameTexts& TextsInUse() noexcept
  {
    return g_texts;
  }

  std::string_view Say(TextId _id) noexcept
  {
    return g_texts.lines[static_cast<std::size_t>(_id)];
  }

} // namespace Game
