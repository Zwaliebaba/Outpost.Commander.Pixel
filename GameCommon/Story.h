#pragma once

#include "Parts.h"
#include "SecondShip.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace Game
{

  /// Who is on board from the first evening (Design/11-Station.md).
  enum class Person : std::uint8_t
  {
    Ines,
    Renn,
    Suri,
    Marrow
  };
  inline constexpr std::size_t PERSON_COUNT = 4;

  /// The rooms of the station. What is behind a shut door waits for something from outside.
  enum class Room : std::uint8_t
  {
    Hangar,
    Quarters,
    Stores,
    CommandersRooms,
    RadioRoom
  };
  inline constexpr std::size_t ROOM_COUNT = 5;

  /// What runs in the station. It only ever goes up.
  enum class Power : std::uint8_t
  {
    Dark,
    Emergency,     // The generator runs, and only the red lamps in the hangar are on. The breaker is burnt through.
    BreakerAboard, // Another one is on the ship, or stands in the hangar.
    Full
  };

  /// What you can ask people about. The first four are things that stand in a room, and looking at one teaches its word.
  enum class Word : std::uint8_t
  {
    MadeBeds,
    Fire,
    DutyList,
    LightSwitch,
    Caller,
    FirstLine, // Of the Raiders, as Suri heard it.
    Coils,
    Still // Behind Marrow's crates. It is known from the moment that it runs.
  };
  inline constexpr std::size_t WORD_COUNT = 8;
  inline constexpr std::size_t THING_COUNT = 4;

  /// How far the story is (Design/22-Simple-Start.md). Each step asks for one thing, and what comes later stays out of sight.
  enum class StoryStep : std::uint8_t
  {
    Arrive,       // To the dark outpost, and start the generator.
    FindBreaker,  // Red light.
    BringBreaker, // It is on board.
    SeeBeds,      // All lamps are on. Forty beds, and all of them made.
    FirstRaider,  // It has seen the light, and comes to the outpost.
    ComeHome,     // It is gone, and the door of Commander Halden is open.
    Open,         // The first evening is over. As soon as a find is home: let a Raider get away, and see where it hides.
    FindWarren,   // One of them got away. The commander knows in which direction it went.
    FindWall,     // The commander has seen the Warren, and goes in.
    BreakWall,    // A wall of rocks is around the key of Commander Halden, and only a Ram breaks it. At home stands the wreck of one.
    TakeKey,      // The wall is open.
    BringKey,     // It is on board.
    ReadList,     // The stores are open, and a list stands in there.
    FindCourier,  // The next question. It is one of three wrecks, on the way to Earth.
    ReadLetter,   // The commander has looked inside, and holds the letter of Commander Halden.
    BringCourier, // On the cable, or where somebody let it go.
    SendCourier,  // It stands in the hangar, and flies again.
    FindForty,    // The next question. Nothing in the game answers it yet.
    GiveCaller,   // The caller is on board, and only Suri or Renn can have it. No Raider leaves one yet: it comes with the next question.
    WithCaller
  };

  /// How far the commander is with the question where the crew was taken (Design/23-Where-To.md, Design/26-The-Courier.md,
  /// Design/29-Five-Hours.md). It only ever goes up, and a lost ship takes nothing of it away.
  enum class Trail : std::uint8_t
  {
    None,
    RaiderGotAway,
    WarrenSeen,
    WallSeen,
    WallBroken, // For this commander alone. Everybody has their own wall.
    KeyAboard,
    StoresOpen,
    ListRead,
    LetterFound,
    CourierTowed,
    CourierHome,
    CourierSent
  };

  /// The box that Raiders talk with.
  enum class CallerState : std::uint8_t
  {
    Nowhere, // No Raider has left one yet, or it was left behind.
    Floating,
    Aboard,
    WithSuri, // She listens with it.
    WithRenn  // He speaks with it.
  };

  /// What Suri hears with the caller at the moment, from the least to the most.
  enum class Hearing : std::uint8_t
  {
    Nothing,
    Far,       // One of them talks, but the ship is not near enough to make out words.
    Disturbed, // Near enough, but the ship moves, is warm, or was seen.
    Listening
  };

  /// How many different lines there are to hear. They always come in the same order.
  inline constexpr std::uint8_t LINE_COUNT = 6;

  /// So many destroyed Raiders are counted. They count over all rounds.
  inline constexpr std::uint8_t MOST_RAIDERS = 3;

  /// What one commander knows and has done. It outlives the ship and the round, and nobody else can change it.
  struct Story
  {
    Power power = Power::Dark;
    bool hasReadLog = false; // Of Commander Halden. That ends the first evening.
    Trail trail = Trail::None;
    CallerState caller = CallerState::Nowhere;
    std::uint8_t raiderCount = 0;                   // How many Raiders are destroyed, up to MOST_RAIDERS.
    bool isCallerShared = false;                    // Ines laid a line, so whoever did not get it has it too.
    std::uint8_t lineCount = 0;                     // How many lines of the Raiders Suri has written down.
    std::uint8_t words = 0;                         // One bit for each Word.
    std::array<std::uint8_t, PERSON_COUNT> asked{}; // For each Person, one bit for each Word.
    SecondShip secondShip{};

    [[nodiscard]] bool Knows(Word _word) const noexcept;
    void Learn(Word _word) noexcept;
    [[nodiscard]] bool HasAsked(Person _person, Word _word) const noexcept;
    void Ask(Person _person, Word _word) noexcept;

    /// Somebody has the caller.
    [[nodiscard]] bool IsGiven() const noexcept;
    /// Suri can listen with it.
    [[nodiscard]] bool IsHeard() const noexcept;
    /// Renn can call with it.
    [[nodiscard]] bool IsCalling() const noexcept;

    [[nodiscard]] bool operator==(const Story&) const = default;
  };

  /// Follows from what is known and done, so nobody has to remember it.
  [[nodiscard]] StoryStep StepOf(const Story& _story) noexcept;

  /// The parts that somebody would like to have, and told you so when you asked about the coils. Empty when they want nothing now.
  [[nodiscard]] Parts WantOf(const Story& _story, Person _person) noexcept;

  /// The drone has brought the wreck of a Ram, for whoever stood before the wall. Who passed the key before there was a wall gets it once
  /// the courier is gone.
  [[nodiscard]] bool HasWreckAtHome(const Story& _story) noexcept;
  /// The wall around the key still stands for this commander.
  [[nodiscard]] bool HasWall(const Story& _story) noexcept;

  /// The commander has a use for what Raiders carry.
  [[nodiscard]] bool CollectsParts(const Story& _story) noexcept;
  /// The same for what only the guards of the Warren carry. So long there are guards.
  [[nodiscard]] bool NeedsLenses(const Story& _story) noexcept;

  /// How well Suri understands Raiders. Only a line that she never heard before teaches her something.
  [[nodiscard]] int RaiderSpeech(const Story& _story) noexcept;

  [[nodiscard]] bool IsShut(Room _room, const Story& _story = {}) noexcept;
  /// Whether there is light to look around in a room.
  [[nodiscard]] bool IsLit(Room _room, Power _power) noexcept;
  /// Where a thing stands that you can look at.
  [[nodiscard]] Room RoomOf(Word _thing) noexcept;

  /// Whether somebody can have come this far by the rules. What comes from a file or from another computer may be anything.
  [[nodiscard]] bool IsPossible(const Story& _story) noexcept;

  enum class StoryAction : std::uint8_t
  {
    None,
    Leave, // The station.
    Look,  // At the thing of this word.
    Ask,   // This person about this word.
    Give,  // The caller to this person.
    GoOn,  // What there was to see is seen. On the first evening the ship goes out again.
    Pay,   // This person gets the parts that they want.
    Fly    // This ship leaves the hangar from now on.
  };

  /// What a commander does in the station. It counts only there.
  struct StoryCommand
  {
    StoryAction action = StoryAction::None;
    Person person = Person::Ines;
    Word word = Word::MadeBeds;
    OwnShip ship = OwnShip::Wren;
  };

  /// Beside the wreck, out of reach of the cable from every find. It lies there until somebody has taken it, so it cannot be lost.
  inline constexpr DirectX::XMFLOAT2 BREAKER_PLACE{1100.0F, -880.0F};

  inline constexpr float CALLER_REACH_UNITS = 60.0F; // Further than a find: it can come to rest inside a rock.
  inline constexpr float CALL_AGAIN_SECONDS = 15.0F; // Before Raiders believe the same trick again.
  inline constexpr float CALL_REACH_UNITS = 700.0F;

} // namespace Game
