#pragma once

#include "BattleMessages.h"
#include "Story.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace Game
{

  // Everything that is said on the first evening (Design/11-Station.md). The words are in Assets/Texts, and what is said when is here.

  struct PersonText
  {
    std::string_view name;
    std::string_view work;
    std::string_view greeting;
  };
  struct WordText
  {
    std::string_view name;
    std::string_view note; // Empty when it is not a fact.
    std::array<std::string_view, PERSON_COUNT> answers;
  };
  /// A word of a Raider, with what stands behind it, and how much Raider speech it takes to make it out.
  struct HeardWord
  {
    std::string text;
    std::string after;
    int speech = 0;
  };

  [[nodiscard]] std::string_view NameOf(Person _person) noexcept;
  [[nodiscard]] std::string_view NameOf(Room _room) noexcept;
  [[nodiscard]] std::string_view NameOf(Word _word) noexcept;
  /// What somebody does on board.
  [[nodiscard]] std::string_view WorkOf(Person _person) noexcept;

  /// What somebody says about something. Everybody has an answer to every word, and not all of them are true.
  [[nodiscard]] std::string_view AnswerOf(Person _person, Word _word) noexcept;
  /// What somebody says when you turn to them.
  [[nodiscard]] std::string_view GreetingOf(Person _person) noexcept;
  /// Somebody has the parts that they wanted.
  [[nodiscard]] std::string_view PaidText(Person _person) noexcept;
  /// What you see when you go into a room, or stand in front of its door.
  [[nodiscard]] std::string_view SightOf(Room _room, const Story& _story) noexcept;

  /// One thing that is said in the station. Without a speaker it is what the commander sees.
  struct Spoken
  {
    std::optional<Person> speaker;
    std::string_view text;
  };
  /// Looking closer at a thing in a room. One person says what it means, and the others can be asked.
  [[nodiscard]] std::span<const Spoken> ClueOf(Word _thing) noexcept;
  /// What is said one after the other at the beginning of a step, and each time that the commander comes in.
  [[nodiscard]] std::span<const Spoken> SceneOf(StoryStep _step) noexcept;
  /// Suri or Renn, with the caller in their hands. Whoever gets it, Suri plays the first line.
  [[nodiscard]] std::span<const Spoken> GivingScene(Person _receiver) noexcept;
  /// After that, when something from the wreck is in storage and nothing is on the ship.
  [[nodiscard]] std::span<const Spoken> UnloadedScene() noexcept;

  /// What keeps a room shut, in two or three words.
  [[nodiscard]] std::string_view WhyShut(Room _room) noexcept;

  /// Something from the wreck is not at home and not on the ship.
  [[nodiscard]] bool IsAnyOutside(const BattleSnapshot& _state) noexcept;
  /// The commander owns something from the wreck, and it is safe.
  [[nodiscard]] bool IsAnyAtHome(const BattleSnapshot& _state) noexcept;
  /// Something from the wreck is at home, and nothing is on the ship.
  [[nodiscard]] bool HasOnlyStored(const BattleSnapshot& _state) noexcept;
  /// The Heat store lies at home while the courier waits for the cable. With it on, no Raider sees how hot towing makes the ship.
  [[nodiscard]] bool IsHeatStoreAtHome(const BattleSnapshot& _state) noexcept;
  /// The same when it is on the Wren, and the other ship flies. Nothing that somebody found fits that one.
  [[nodiscard]] bool IsHeatStoreNotAboard(const BattleSnapshot& _state) noexcept;

  /// What the commander wants to know now. It stays in sight, inside and outside.
  [[nodiscard]] std::string_view QuestionOf(const Story& _story) noexcept;
  /// Outside, where it also says so when there is no more story yet.
  [[nodiscard]] std::string_view QuestionOf(const BattleSnapshot& _state) noexcept;
  /// What to do next, for inside the station. Never empty. It stands behind "Your task".
  [[nodiscard]] std::string StationGoal(const BattleSnapshot& _state);
  /// What Suri writes down about a word. Empty when that is not a fact.
  [[nodiscard]] std::string_view NoteOf(Word _word) noexcept;

  /// One line of the Raiders as Suri writes it down. What she cannot make out yet is a row of waves as long as the word.
  [[nodiscard]] std::string RaiderLine(std::size_t _index, int _speech);

  /// The one line that says what to do next. Empty when the story has nothing to ask at the moment.
  [[nodiscard]] std::string StoryQuest(const BattleSnapshot& _state);
  /// One thing that has to be so before Suri can hear a Raider. The text says that it is, or what to do about it.
  struct Condition
  {
    std::string_view text;
    bool isMet = false;
  };
  /// Close, still, cold and unseen, in the order in which the commander does it.
  [[nodiscard]] std::array<Condition, 4> ListeningConditions(const BattleSnapshot& _state) noexcept;
  /// The first time as soon as a Raider is found, and later only where there is something to hear. Never in a fight.
  [[nodiscard]] bool ShowsListening(const BattleSnapshot& _state) noexcept;

  /// What the key F would do here for the story. Empty when it does nothing.
  [[nodiscard]] std::string_view StoryPrompt(const BattleSnapshot& _state) noexcept;
  /// What the crew says outside. Empty when there is nothing to say.
  [[nodiscard]] std::string_view StoryCallout(const BattleSnapshot& _state) noexcept;

} // namespace Game
