#pragma once

#include "BattleMessages.h"
#include "Story.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace Game
{

// Everything that is said on the first evening (Design/11-Station.md).

[[nodiscard]] std::string_view NameOf(Person _person) noexcept;
[[nodiscard]] std::string_view NameOf(Room _room) noexcept;
[[nodiscard]] std::string_view NameOf(Word _word) noexcept;
/// What somebody does on board.
[[nodiscard]] std::string_view WorkOf(Person _person) noexcept;

/// What somebody says about something. Everybody has an answer to every word, and not all of them are true.
[[nodiscard]] std::string_view AnswerOf(Person _person, Word _word) noexcept;
/// What somebody says when you turn to them.
[[nodiscard]] std::string_view GreetingOf(Person _person, Power _power) noexcept;
/// The moment when the breaker goes in.
[[nodiscard]] std::string_view RepairText() noexcept;
/// Suri or Renn, with the caller in their hands.
[[nodiscard]] std::string_view ThanksOf(Person _receiver) noexcept;
/// Somebody has the parts that they wanted.
[[nodiscard]] std::string_view PaidText(Person _person) noexcept;
/// What you see when you go into a room, or stand in front of its door.
[[nodiscard]] std::string_view SightOf(Room _room, const Story& _story) noexcept;
/// What you see when you look closer at a thing in a room.
[[nodiscard]] std::string_view SightOf(Word _thing) noexcept;
/// Coming in through the hangar.
[[nodiscard]] std::string_view WelcomeText(const Story& _story) noexcept;
/// What Suri writes down about a word. Empty when that is not a fact.
[[nodiscard]] std::string_view NoteOf(Word _word) noexcept;

/// One line of the Raiders as Suri writes it down. What she cannot make out yet is a row of waves as long as the word.
[[nodiscard]] std::string RaiderLine(std::size_t _index, int _speech);

/// The one line that says what to do next. Empty when the story has nothing to ask at the moment.
[[nodiscard]] std::string_view StoryQuest(const BattleSnapshot& _state) noexcept;
/// What the key F would do here for the story. Empty when it does nothing.
[[nodiscard]] std::string_view StoryPrompt(const BattleSnapshot& _state) noexcept;
/// What the crew says outside. Empty when there is nothing to say.
[[nodiscard]] std::string_view StoryCallout(const BattleSnapshot& _state) noexcept;

} // namespace Game
