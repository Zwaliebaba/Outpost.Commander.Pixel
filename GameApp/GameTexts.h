#pragma once

#include "AbilityTexts.h"
#include "PartsTexts.h"
#include "SalvageTexts.h"
#include "SkillTexts.h"
#include "StoryTexts.h"
#include "TargetTexts.h"
#include "TextTable.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

  /// Each is one line in the file of every language, Assets/Texts/en.json for English (ADR-025). GameTexts.cpp says which.
  enum class TextId : std::uint16_t
  {
    AdviceSelect,
    AdviceAttack,
    AdviceBehindRock,
    AdviceOutOfSight,
    AdviceTooFar,
    AdviceTurnLeft,
    AdviceTurnRight,

    LevelSame,
    LevelAbove,
    LevelBelow,
    LevelFarBelow,

    QuestTakeAnother,
    QuestBringHome,
    QuestDestroy,
    QuestFetchLost,
    QuestSearchWreck,
    QuestFindSignal,

    PromptUnload,
    PromptNeedsLight,
    PromptTake,
    PromptHoldFull,

    CalloutVolleyHide,
    CalloutVolleyJam,
    CalloutVolleyOther,
    CalloutUnload,
    CalloutHoldFull,
    CalloutQuietAgain,
    CalloutFirstRaider,
    CalloutSecondRaider,
    CalloutThirdRaider,
    CalloutLightFirst,
    CalloutTouchCallsRaider,
    CalloutSixThings,
    CalloutSignal,

    PaidInes,
    PaidMarrow,

    SightHangar,
    SightQuarters,
    SightQuartersDark,
    SightStores,
    SightCommandersRooms,
    SightRadioRoom,

    ShutNoPower,
    ShutNeedsCard,
    ShutDark,

    QuestionWhereTo,
    QuestionWhatTheySay,
    QuestionWhereAreThey,

    TaskFetchBreaker,
    TaskPutBreaker,
    TaskLookAround,
    TaskDestroyRaider,
    TaskFetchFind,
    TaskMoreRaiders,
    TaskGiveCaller,
    TaskFit,
    TaskAskCoils,
    TaskCallRaider,
    TaskListen,
    TaskBringHome,

    QuestStartGenerator,
    QuestFlyToOutpost,
    QuestSeeWhatIsLeft,
    QuestTakeBreaker,
    QuestBreakerHome,
    QuestLookAround,
    QuestCallerHome,
    QuestFightOrHome,
    QuestFetchSomething,
    QuestItSawYou,
    QuestLetSuriListen,
    QuestTakeBait,
    QuestFindRaider,
    QuestQuiet,

    ListeningClose,
    ListeningNotClose,
    ListeningStill,
    ListeningNotStill,
    ListeningCold,
    ListeningNotCold,
    ListeningUnseen,
    ListeningSeen,

    PromptTakeBreaker,
    PromptStartGenerator,
    PromptGoInside,

    CalloutGeneratorHere,
    CalloutGeneratorNear,
    CalloutNoAnswer,
    CalloutStillTalking,
    CalloutWhisper,
    CalloutGoHome,
    CalloutLookAround,
    CalloutBreakerNear,
    CalloutWreckOfOurs,
    CalloutCallIt,
    CalloutHearsFar,
    CalloutHearsNear,
    CalloutWriting,

    StationWhomToAsk,
    StationTitle,
    StationLeave,
    StationYourTask,
    StationRooms,
    StationCrew,
    StationAskAbout,
    StationCanAsk,
    StationNoWords,
    StationOneCaller,
    StationGiveTo,
    StationNotEnough,
    StationToSuri,
    StationToRenn,
    StationInStorage,
    StationFit,
    StationPutBreaker,
    StationGoOn,
    StationWantToKnow,
    StationKnow,
    StationWants,
    StationHeard,

    CalloutBehindUs,
    CalloutHit,
    CalloutWatched,
    CalloutTooHot,
    CalloutOpen,
    CalloutLowHull,
    CalloutNewLine,

    AdviceNobody,

    ListeningTitle,

    ContactHeat,
    ContactLastSeen,
    ContactWatching,
    ContactUnsure,
    ContactOpen,

    PlaceOutpost,
    PlaceHome,
    PlaceWreck,
    PlaceSignal,
    PlaceBreaker,
    PlaceLeftBehind,
    PlaceFriend,

    LockerTitle,
    LockerEmpty,
    LockerAtHome,
    LockerWants,
    LockerMore,
    LockerClose,

    HoldTitle,
    HoldShield,
    HoldDrop,

    FightAttackOn,
    FightFirstSelect,
    FightFirstDodge,
    FightFirstVent,
    FightCall,
    FightCallAgain,

    SeenUnsure,
    SeenSure,
    SeenNobody,

    GrowthLevel,
    GrowthBetter,
    GrowthBest,
    GrowthExperience,
    GrowthNewLevel,

    SkillsTitle,
    SkillsHighest,
    SkillsExperience,
    SkillsBack,
    SkillsLimit,
    SkillsPoints,
    SkillsNextLevel,
    SkillsPractice,
    SkillsGain,
    SkillsGoesOn,

    IntroOrder,
    IntroSilent,
    IntroForty,
    IntroFind,
    IntroShip,
    IntroCrew,
    IntroFly,
    IntroKeys,

    KeysThreeRaiders,
    KeysFly,
    KeysSelect,
    KeysAttack,
    KeysLance,
    KeysVent,
    KeysWatch,
    KeysBurst,
    KeysTake,
    KeysLearned,
    KeysRounds,
    KeysStart,
    KeysClose,

    OverCrewSafe,
    OverLeftThings,
    OverOnlyTime,
    OverNewShip,
    OverWon,
    OverLost,
    OverResult,
    OverNext,
    OverNextRound,
    OverAgain,

    OddsLeave,
    OddsBad,
    OddsEven,
    OddsGood,
    OddsEasy,

    TraitCold,
    TraitWarm,
    TraitStill,
    TraitDrifting,
    TraitTurning,
    TraitUnderPower,
    TraitMetallic,
    TraitSteady,
    TraitIrregular,

    TargetSomething,
    TargetLevel,
    TargetLooking,
    TargetLook,
    TargetAttack,
    TargetOutOfSight,
    TargetTooFar,
    TargetTurn,
    TargetFires,
    TargetSeesYou,
    TargetWatchesYou,
    TargetLooksForYou,
    TargetNotSeenYou,
    TargetNeverFought,
    TargetLastKnown,
    TargetOnlyEyes,
    TargetCarries,
    TargetHoldRoom,
    TargetHoldFull,
    TargetWreck,
    TargetWreckTraits,
    TargetFindsLeft,
    TargetOutpost,
    TargetRepairs,
    TargetKeeps,

    HangarTitle,
    HangarShip,
    HangarLeave,
    HangarChoose,
    HangarTakeOff,
    HangarPutOn,
    HangarEnter,
    HangarOnShip,
    HangarInStorage,
    HangarNotFound,
    HangarSafe,
    HangarEmpty,
    HangarNow,
    HangarWithout,
    HangarWithIt,
    HangarHull,
    HangarShield,
    HangarSpeed,
    HangarTurning,
    HangarDamage,
    HangarReach,
    HangarEmptyShelves,
    HangarKept,
    HangarGives,
    HangarCosts,
    HangarGoodFor,
    HangarBadFor,
    HangarReplaces,

    NoteJoin,
    NoteStartOver,
    NoteLeave,
    NoteLog,
    NoteNoLog,
    NoteServer,
    NoteOtherServer,
    NoteConnecting,
    NoteNoConnection,
    NoteAnswer,
    NoteAdded,
    NoteAddedNoPrediction
  };
  inline constexpr std::size_t TEXT_COUNT = 284;

  /// What is said one after the other. The file says who speaks, and how many lines there are.
  enum class SceneId : std::uint8_t
  {
    RedLight,
    WithBreaker,
    LampsOn,
    BeforeTheRaider,
    AfterFirstRaider,
    AfterSecondRaider,
    WithCaller,
    Home,
    Repair,
    Conclusion,
    ToSuri,
    ToRenn,
    Unloaded,
    MadeBeds,
    Fire,
    DutyList,
    LightSwitch
  };
  inline constexpr std::size_t SCENE_COUNT = 17;

  /// Everything that the player reads, in one language. What belongs to a thing in the game stands in the order of that thing.
  struct GameTexts
  {
    Neuron::TextTable table; // Holds what the others show.
    std::array<std::string_view, TEXT_COUNT> lines;
    std::array<SkillText, SKILL_COUNT> skills;
    std::array<AbilityText, ABILITY_COUNT + 1> abilities; // The first is none.
    std::array<FindText, FIND_COUNT> finds;
    std::array<FitPlaceText, FIT_PLACE_COUNT> fitPlaces;
    std::array<RaiderText, RAIDER_KIND_COUNT> raiders; // The first is for a kind that nobody knows yet.
    std::array<PartText, PART_COUNT> parts;
    std::array<PersonText, PERSON_COUNT> people;
    std::array<std::string_view, ROOM_COUNT> rooms;
    std::array<WordText, WORD_COUNT> words;
    std::array<std::vector<Spoken>, SCENE_COUNT> scenes;
    std::array<std::vector<HeardWord>, LINE_COUNT> raiderLines;
  };

  /// Reads the file of a language. Throws std::runtime_error that names the file and the text when one is missing, or when there is one
  /// that the game does not know.
  [[nodiscard]] GameTexts LoadGameTexts(const std::filesystem::path& _textFile);

  /// From here on the game speaks this language. Only between two frames, on the thread that draws: whatever was shown before is gone.
  void UseTexts(GameTexts _texts);
  /// Without any text until UseTexts was called.
  [[nodiscard]] const GameTexts& TextsInUse() noexcept;
  [[nodiscard]] std::string_view TextOf(TextId _id) noexcept;
  [[nodiscard]] std::span<const Spoken> SpokenIn(SceneId _id) noexcept;

} // namespace Game
