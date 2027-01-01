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

    QuestionWhereTo,
    QuestionWhatTheySay,
    QuestionWhereAreThey,
    QuestionSoFar,

    TaskGiveCaller,
    TaskFit,
    TaskAskCoils,
    TaskCallRaider,
    TaskListen,
    TaskBringHome,
    TaskNothingLeft,

    QuestSeeWhatIsLeft,
    QuestCallerHome,
    QuestFightOrHome,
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

    PromptGoInside,

    CalloutStillTalking,
    CalloutGoHome,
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
    CalloutCalls,
    CalloutNotAlone,
    CalloutLowHull,
    CalloutNewLine,

    AdviceNobody,

    ListeningTitle,

    ContactHeat,
    ContactLastSeen,
    ContactWatching,
    ContactUnsure,
    ContactOpen,
    ContactCalls,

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
    FightCall,
    FightCallAgain,
    FightStopped,
    FightShieldGone,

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

    OverWon,
    OverLost,
    OverResult,
    OverNext,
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
    TargetWouldCall,
    TargetIsAlone,
    TargetWatchesYou,
    TargetLooksForYou,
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

    EveningFarshield,
    EveningInes,
    EveningOrder,
    EveningFlyThere,
    EveningDark,
    EveningStopInRing,
    EveningStartGenerator,
    EveningRed,
    EveningFlyToWreck,
    EveningBreaker,
    EveningStopBeside,
    EveningTakeBreaker,
    EveningHaveBreaker,
    EveningFlyHome,
    EveningPutBreaker,
    EveningLampsOn,
    EveningGoInside,
    EveningBeds,
    EveningLookOutside,
    EveningComing,
    EveningWait,
    EveningRaider,
    EveningRaiderName,
    EveningAttack,
    EveningKeepNose,
    EveningGone,
    EveningTaken,
    EveningFlyOut,
    EveningWatch,
    EveningAims,
    EveningJam,
    EveningJamWaits,
    EveningIsOpen,
    EveningCharge,
    EveningBurst,
    EveningAimed,
    EveningLance,
    EveningHot,
    EveningVent,
    EveningWon,
    EveningDestroyed,
    EveningDesk,
    EveningReadLog,
    EveningHello,
    EveningReadList,
    EveningPutBack,
    EveningSixThings,
    EveningStopBesideOne,
    EveningTakeFirst,
    EveningTake,
    EveningTakeMore,
    EveningTakeOrHome,
    EveningHeard,
    EveningCarrying,
    EveningTripRaider,
    EveningAttackOrHome,
    EveningFarAbove,
    EveningUnload,
    EveningLost,
    EveningFlyToLost,
    EveningNext,
    EveningPod,
    EveningPodLeftThings,
    EveningPodSteer,
    EveningHalden,
    EveningListTitle,
    EveningListNames,
    EveningListNote,

    TaskFollowRaider,
    TaskFindWarren,
    PlaceRaiders,
    PlaceKey,
    TrailShowUs,
    TrailFlyToRaiders,
    TrailTwoOfThem,
    TrailAttackOne,
    TrailRuns,
    TrailStopAndFollow,
    TrailFollow,
    TrailNoneLeft,
    TrailWaitHere,
    TrailWentThere,
    TrailFollowArrow,
    TrailTwoWays,
    TrailBackThere,
    TrailChoose,
    TrailLeft,
    TrailLeftIs,
    TrailRight,
    TrailRightIs,
    TrailInLeft,
    TrailFightOrWait,
    TrailInRight,
    TrailSlowly,
    TrailIsFree,
    TrailFlyToKey,
    TrailKey,
    TrailStopAtKey,
    TrailTakeKey,
    TrailHaveKey,
    TrailWayOut,
    TrailCarryKey,
    TrailStores,
    TrailReadList,
    TrailCourier,
    TrailNext,
    TrailShips,
    TrailShipList,
    HaulFromStores,
    HaulOneLeft,
    NewKeyVent,
    NewKeyBurner,
    HaulTitleOne,
    HaulTitleMany,
    HaulSafe,
    HaulShield,
    HaulFirst,
    HaulAgain,
    HaulGoOn,
    HoldCost,

    MapTitle,
    MapClose,
    MapRegion,
    MapEarth,
    MapFromEarth,
    MapYou,
    MapFindLeft,
    MapFindsLeft,
    MapGoesOn,
    MapHidingPlace,

    NoteJoin,
    NoteStartOver,
    NoteLeave,
    NoteLog,
    NoteNoLog,
    NoteInside,
    NoteOtherServer,
    NoteConnecting,
    NoteNoConnection,
    NoteFull,
    NoteOtherVersion,
    NoteWrongServer,
    NoteAnswer,
    NoteAdded,
    NoteAddedNoPrediction
  };
  inline constexpr std::size_t TEXT_COUNT = 382;

  /// What is said one after the other. The file says who speaks, and how many lines there are.
  enum class SceneId : std::uint8_t
  {
    WithCaller,
    Home,
    ToSuri,
    ToRenn,
    Unloaded,
    MadeBeds,
    Fire,
    DutyList,
    LightSwitch
  };
  inline constexpr std::size_t SCENE_COUNT = 9;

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
