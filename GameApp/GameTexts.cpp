#include "pch.h"

#include "GameTexts.h"

#include "BinaryFile.h"

#include <charconv>
#include <stdexcept>

namespace Game
{

  namespace
  {

    GameTexts g_texts; // Used by the thread that draws, and by no other.

    // In the order of TextId.
    constexpr auto LINE_IDS = std::to_array<std::string_view>({
      "advice.select",
      "advice.attack",
      "advice.behindRock",
      "advice.outOfSight",
      "advice.tooFar",
      "advice.turnLeft",
      "advice.turnRight",
      "level.same",
      "level.above",
      "level.below",
      "level.farBelow",
      "quest.takeAnother",
      "quest.bringHome",
      "quest.destroy",
      "quest.fetchLost",
      "quest.searchWreck",
      "quest.findSignal",
      "prompt.unload",
      "prompt.take",
      "prompt.holdFull",
      "prompt.approachFind",
      "prompt.approachDock",
      "prompt.stop",
      "prompt.recover",
      "prompt.working",
      "prompt.repairWait",
      "prompt.repairing",
      "callout.volleyHide",
      "callout.volleyJam",
      "callout.volleyOther",
      "callout.unload",
      "callout.holdFull",
      "callout.quietAgain",
      "callout.firstRaider",
      "callout.secondRaider",
      "callout.thirdRaider",
      "callout.touchCallsRaider",
      "callout.sixThings",
      "callout.signal",
      "paid.ines",
      "paid.marrow",
      "sight.hangar",
      "sight.quarters",
      "sight.quartersDark",
      "sight.stores",
      "sight.commandersRooms",
      "sight.radioRoom",
      "shut.noPower",
      "shut.needsCard",
      "question.whereTo",
      "question.whatTheySay",
      "question.whereAreThey",
      "question.soFar",
      "task.giveCaller",
      "task.fit",
      "task.fitHeatStore",
      "task.askCoils",
      "task.callRaider",
      "task.listen",
      "task.bringHome",
      "task.nothingLeft",
      "quest.seeWhatIsLeft",
      "quest.callerHome",
      "quest.fightOrHome",
      "quest.itSawYou",
      "quest.letSuriListen",
      "quest.takeBait",
      "quest.findRaider",
      "quest.quiet",
      "listening.close",
      "listening.notClose",
      "listening.still",
      "listening.notStill",
      "listening.cold",
      "listening.notCold",
      "listening.unseen",
      "listening.seen",
      "prompt.goInside",
      "callout.stillTalking",
      "callout.goHome",
      "callout.callIt",
      "callout.hearsFar",
      "callout.hearsNear",
      "callout.writing",
      "station.whomToAsk",
      "station.title",
      "station.leave",
      "station.yourTask",
      "station.rooms",
      "station.crew",
      "station.askAbout",
      "station.canAsk",
      "station.noWords",
      "station.oneCaller",
      "station.giveTo",
      "station.notEnough",
      "station.toSuri",
      "station.toRenn",
      "station.inStorage",
      "station.fit",
      "station.goOn",
      "station.wantToKnow",
      "station.know",
      "station.wants",
      "station.heard",
      "callout.behindUs",
      "callout.hit",
      "callout.watched",
      "callout.tooHot",
      "callout.open",
      "callout.calls",
      "callout.notAlone",
      "callout.lowHull",
      "callout.newLine",
      "advice.nobody",
      "listening.title",
      "contact.heat",
      "contact.lastSeen",
      "contact.watching",
      "contact.unsure",
      "contact.open",
      "contact.calls",
      "place.outpost",
      "place.home",
      "place.wreck",
      "place.signal",
      "place.breaker",
      "place.leftBehind",
      "place.friend",
      "place.label",
      "place.distance",
      "place.approximate",
      "place.far",
      "vitals.shield",
      "vitals.shieldCallSign",
      "vitals.shieldTowing",
      "vitals.hull",
      "vitals.heat",
      "vitals.shieldName",
      "vitals.hullName",
      "vitals.heatName",
      "locker.title",
      "locker.empty",
      "locker.atHome",
      "locker.wants",
      "locker.more",
      "locker.close",
      "hold.title",
      "hold.picked",
      "hold.speed",
      "hold.drop",
      "fight.attackOn",
      "fight.attackOff",
      "fight.call",
      "fight.callAgain",
      "fight.stopped",
      "fight.shieldGone",
      "combatDetail.targetSelect",
      "combatDetail.outOfSight",
      "combatDetail.behindRock",
      "combatDetail.outOfRange",
      "combatDetail.outOfArc",
      "combatDetail.reloading",
      "combatDetail.sharedCooldown",
      "combatDetail.personalCooldown",
      "combatDetail.heatSlowed",
      "combatDetail.queued",
      "combatDetail.readyCannon",
      "combatDetail.readyLance",
      "combatDetail.readyBurner",
      "combatDetail.readyVent",
      "combatDetail.readyVentCooling",
      "combatDetail.readyVentTowing",
      "combatDetail.readyJam",
      "combatDetail.readyJamNow",
      "combatDetail.description",
      "combatDetail.join",
      "seen.unsure",
      "seen.sure",
      "seen.nobody",
      "growth.level",
      "growth.better",
      "growth.best",
      "growth.experience",
      "growth.newLevel",
      "skills.title",
      "skills.highest",
      "skills.experience",
      "skills.back",
      "skills.limit",
      "skills.points",
      "skills.nextLevel",
      "skills.practice",
      "skills.gain",
      "skills.goesOn",
      "keys.threeRaiders",
      "keys.fly",
      "keys.select",
      "keys.attack",
      "keys.lance",
      "keys.vent",
      "keys.watch",
      "keys.burst",
      "keys.take",
      "keys.learned",
      "keys.rounds",
      "keys.start",
      "keys.close",
      "over.won",
      "over.lost",
      "over.result",
      "over.next",
      "over.again",
      "odds.leave",
      "odds.bad",
      "odds.even",
      "odds.good",
      "odds.easy",
      "trait.cold",
      "trait.warm",
      "trait.still",
      "trait.drifting",
      "trait.turning",
      "trait.underPower",
      "trait.metallic",
      "trait.steady",
      "trait.irregular",
      "target.something",
      "target.level",
      "target.looking",
      "target.look",
      "target.attack",
      "target.outOfSight",
      "target.tooFar",
      "target.turn",
      "target.fires",
      "target.reloading",
      "target.sharedCooldown",
      "target.heatSlowed",
      "target.wouldCall",
      "target.isAlone",
      "target.watchesYou",
      "target.looksForYou",
      "target.neverFought",
      "target.lastKnown",
      "target.onlyEyes",
      "target.carries",
      "target.holdRoom",
      "target.holdFull",
      "target.wreck",
      "target.wreckTraits",
      "target.findsLeft",
      "target.outpost",
      "target.repairs",
      "target.keeps",
      "hangar.title",
      "hangar.ship",
      "hangar.leave",
      "hangar.choose",
      "hangar.takeOff",
      "hangar.putOn",
      "hangar.enter",
      "hangar.inStorage",
      "hangar.notFound",
      "hangar.safe",
      "hangar.empty",
      "hangar.now",
      "hangar.without",
      "hangar.withIt",
      "hangar.hull",
      "hangar.shield",
      "hangar.speed",
      "hangar.turning",
      "hangar.damage",
      "hangar.reach",
      "hangar.emptyShelves",
      "hangar.kept",
      "hangar.gives",
      "hangar.costs",
      "hangar.goodFor",
      "hangar.badFor",
      "hangar.replaces",
      "evening.farshield",
      "evening.ines",
      "evening.order",
      "evening.flyThere",
      "evening.dark",
      "evening.stopInRing",
      "evening.startGenerator",
      "evening.red",
      "evening.flyToWreck",
      "evening.breaker",
      "evening.stopBeside",
      "evening.takeBreaker",
      "evening.haveBreaker",
      "evening.flyHome",
      "evening.putBreaker",
      "evening.lampsOn",
      "evening.goInside",
      "evening.beds",
      "evening.lookOutside",
      "evening.coming",
      "evening.wait",
      "evening.raider",
      "evening.raiderName",
      "evening.attack",
      "evening.keepNose",
      "evening.gone",
      "evening.taken",
      "evening.flyOut",
      "evening.watch",
      "evening.aims",
      "evening.jam",
      "evening.jamWaits",
      "evening.isOpen",
      "evening.charge",
      "evening.burst",
      "evening.aimed",
      "evening.lance",
      "evening.hot",
      "evening.vent",
      "evening.won",
      "evening.destroyed",
      "evening.desk",
      "evening.readLog",
      "evening.hello",
      "evening.readList",
      "evening.putBack",
      "evening.sixThings",
      "evening.stopBesideOne",
      "evening.takeFirst",
      "evening.take",
      "evening.takeMore",
      "evening.takeOrHome",
      "evening.heard",
      "evening.carrying",
      "evening.tripRaider",
      "evening.attackOrHome",
      "evening.farAbove",
      "evening.unload",
      "evening.lost",
      "evening.flyToLost",
      "evening.next",
      "evening.pod",
      "evening.podLeftThings",
      "evening.podSteer",
      "evening.halden",
      "evening.listTitle",
      "evening.listNames",
      "evening.listNote",

      "task.followRaider",
      "task.findWarren",
      "task.findCourier",
      "task.breakWall",
      "place.raiders",
      "place.key",
      "trail.showUs",
      "trail.flyToRaiders",
      "trail.twoOfThem",
      "trail.attackOne",
      "trail.runs",
      "trail.stopAndFollow",
      "trail.follow",
      "trail.noneLeft",
      "trail.waitHere",
      "trail.wentThere",
      "trail.followArrow",
      "trail.twoWays",
      "trail.backThere",
      "trail.tooLight",
      "trail.heavyEnough",
      "trail.pushThrough",
      "trail.intoWall",
      "trail.takeHeavy",
      "trail.wallOpen",
      "trail.choose",
      "trail.left",
      "trail.leftIs",
      "trail.right",
      "trail.rightIs",
      "trail.inLeft",
      "trail.fightOrWait",
      "trail.inRight",
      "trail.slowly",
      "trail.isFree",
      "trail.flyToKey",
      "trail.key",
      "trail.stopAtKey",
      "trail.takeKey",
      "trail.haveKey",
      "trail.wayOut",
      "trail.carryKey",
      "trail.stores",
      "trail.readList",
      "trail.courier",
      "trail.next",
      "trail.ships",
      "trail.shipList",
      "courier.toEarth",
      "courier.openMap",
      "courier.dark",
      "courier.closeMap",
      "courier.threeWrecks",
      "courier.lookAtEach",
      "courier.stopBeside",
      "courier.notThisOne",
      "courier.thereYouAre",
      "courier.lookInside",
      "courier.letter",
      "courier.tow",
      "courier.putAway",
      "courier.willGlow",
      "courier.fetchOrTow",
      "courier.willHide",
      "courier.fetch",
      "courier.putOn",
      "courier.onlyWren",
      "courier.unseen",
      "courier.keepOutside",
      "courier.tooClose",
      "courier.goBack",
      "courier.heavy",
      "courier.stopped",
      "courier.letGo",
      "courier.waits",
      "courier.beside",
      "courier.fliesAgain",
      "courier.sendOff",
      "courier.onItsWay",
      "courier.findForty",
      "courier.name",
      "courier.wreck",
      "courier.straight",
      "courier.tumbles",
      "courier.page",
      "courier.signed",
      "repair.comeAndSee",
      "repair.dontBeAngry",
      "repair.forWall",
      "repair.clickShip",
      "repair.title",
      "repair.fuel",
      "repair.engine",
      "repair.cooling",
      "repair.eyes",
      "repair.ice",
      "repair.servos",
      "repair.coils",
      "repair.lenses",
      "repair.whereIce",
      "repair.whereServos",
      "repair.whereCoils",
      "repair.whereLenses",
      "repair.count",
      "repair.done",
      "repair.fuelWorks",
      "repair.engineWorks",
      "repair.coolingWorks",
      "repair.eyesWork",
      "repair.fourThings",
      "repair.anyOrder",
      "repair.hasFuel",
      "repair.hasEngine",
      "repair.hasEngineBlind",
      "repair.hasCooling",
      "repair.hasEyes",
      "repair.notYet",
      "repair.nextIce",
      "repair.nextServos",
      "repair.nextCoils",
      "repair.nextLenses",
      "repair.flyOut",
      "repair.oneMoreBox",
      "repair.clickOne",
      "repair.wren",
      "repair.ourShield",
      "repair.callSign",
      "repair.wrenIs",
      "repair.ourShieldIs",
      "repair.callSignIs",
      "repair.onlyHeavy",
      "repair.isReady",
      "repair.choseWren",
      "repair.choseShield",
      "repair.choseCallSign",
      "repair.clickShips",
      "repair.takeYourPick",
      "repair.followAny",
      "repair.pale",
      "repair.cutIce",
      "repair.stopAtIce",
      "repair.both",
      "repair.quick",
      "repair.heavy",
      "repair.chooseOne",
      "repair.guard",
      "repair.chooseGuard",
      "repair.chooseWay",
      "repair.findGuard",
      "repair.noGuard",
      "repair.pile",
      "repair.takePile",
      "repair.flyToPile",
      "repair.aboard",
      "repair.noneLeft",
      "repair.isWhole",
      "repair.nobodyLooks",
      "repair.thenTheyKnow",
      "repair.cannonIsOn",
      "repair.holdFire",
      "repair.quietRide",
      "repair.anywhere",
      "repair.theyKnow",
      "repair.fooled",
      "repair.carries",
      "repair.raiders",
      "repair.warren",
      "repair.parts",
      "haul.fromStores",
      "haul.oneLeft",
      "newKey.vent",
      "newKey.burner",
      "haul.title.one",
      "haul.title.many",
      "haul.safe",
      "haul.first",
      "haul.again",
      "haul.goOn",
      "hold.cost",
      "hold.findTitle",
      "map.title",
      "map.close",
      "map.region",
      "map.earth",
      "map.fromEarth",
      "map.you",
      "map.findLeft",
      "map.findsLeft",
      "map.goesOn",
      "map.hidingPlace",
      "account.title",
      "account.close",
      "account.quit",
      "account.back",
      "account.none",
      "account.comesAlong",
      "account.counts",
      "account.invitations",
      "account.safe",
      "account.notSafe",
      "account.create",
      "account.createNote",
      "account.play",
      "account.playNote",
      "account.register",
      "account.registerNote",
      "account.signIn",
      "account.signInNote",
      "account.makeCode",
      "account.makeCodeNote",
      "account.makeCodeAgain",
      "account.useCode",
      "account.useCodeNote",
      "account.signOut",
      "account.signOutNote",
      "account.invite",
      "account.inviteNote",
      "account.doubt",
      "account.typeName",
      "account.typeCode",
      "account.typeInvitation",
      "account.typeHelp",
      "account.codeTitle",
      "account.codeHelp",
      "account.invitationTitle",
      "account.invitationHelp",
      "account.codeClose",
      "account.waiting",
      "account.created",
      "account.signedIn",
      "account.othersOut",
      "account.canceled",
      "account.alreadyThere",
      "account.failed",
      "account.notAccepted",
      "account.unknown",
      "account.tooMany",
      "account.noInvitation",
      "account.notKept",
      "account.noAnswer",
      "account.goesOn",
      "link.connecting",
      "link.noAnswer",
      "link.ended",
      "link.notStarted",
      "link.noName",
      "link.full",
      "link.otherVersion",
      "link.wrongServer",
      "link.elsewhere",
      "link.lost",
      "link.connectingNote",
      "link.noAnswerNote",
      "link.noAnswerHere",
      "link.endedNote",
      "link.notStartedNote",
      "link.noNameNote",
      "link.fullNote",
      "link.otherVersionNote",
      "link.wrongServerNote",
      "link.elsewhereNote",
      "link.lostNote",
      "link.gapNoAnswer",
      "link.gapEnded",
      "link.gapNotStarted",
      "link.gapNoName",
      "link.gapFull",
      "link.gapOtherVersion",
      "link.gapWrongServer",
      "link.gapElsewhere",
      "link.gapLost",
      "link.computerLabel",
      "link.serverLabel",
      "link.onThisComputer",
      "link.checkRuns",
      "link.checkAddress",
      "link.checkFirewall",
      "link.enterKey",
      "link.logKey",
      "link.escKey",
      "link.tryNow",
      "link.playHere",
      "link.showLog",
      "link.closeGame",
      "link.nextTry",
      "link.thisTry",
      "link.silent",
      "note.startOver",
      "note.leave",
      "note.log",
      "note.noLog",
      "note.answer",
      "note.added",
      "note.addedNoPrediction",
    });
    static_assert(LINE_IDS.size() == TEXT_COUNT && static_cast<std::size_t>(TextId::NoteAddedNoPrediction) + 1 == TEXT_COUNT);

    constexpr std::array<std::string_view, PERSON_COUNT> PERSON_IDS{"ines", "renn", "suri", "marrow"};

    void TakePeopleAndRooms(GameTexts& _texts)
    {
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        const auto take = [&](std::string_view _what) { return _texts.table.Take(std::format("person.{}.{}", PERSON_IDS[i], _what)); };
        _texts.people[i] = {.name = take("name"), .work = take("work"), .greeting = take("greeting")};
      }
      constexpr std::array<std::string_view, ROOM_COUNT> ROOMS{"hangar", "quarters", "stores", "commandersRooms", "radioRoom"};
      for (std::size_t i = 0; i < ROOM_COUNT; ++i)
      {
        _texts.rooms[i] = _texts.table.Take(std::format("room.{}.name", ROOMS[i]));
      }
    }

    void TakeWords(GameTexts& _texts)
    {
      constexpr std::array<std::string_view, WORD_COUNT> IDS{"madeBeds", "fire",      "dutyList", "lightSwitch",
                                                             "caller",   "firstLine", "coils",    "still"};
      for (std::size_t i = 0; i < WORD_COUNT; ++i)
      {
        WordText& word = _texts.words[i];
        word.name = _texts.table.Take(std::format("word.{}.name", IDS[i]));
        word.note = _texts.table.Find(std::format("word.{}.note", IDS[i])).value_or(std::string_view{});
        for (std::size_t person = 0; person < PERSON_COUNT; ++person)
        {
          word.answers[person] = _texts.table.Take(std::format("word.{}.answer.{}", IDS[i], PERSON_IDS[person]));
        }
      }
    }

    /// Nothing behind the last line of the scene.
    std::optional<Spoken> FindSpoken(GameTexts& _texts, std::string_view _scene, std::size_t _line)
    {
      if (const auto text = _texts.table.Find(std::format("scene.{}.{}.nobody", _scene, _line)))
      {
        return Spoken{.speaker = std::nullopt, .text = *text};
      }
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        if (const auto text = _texts.table.Find(std::format("scene.{}.{}.{}", _scene, _line, PERSON_IDS[i])))
        {
          return Spoken{.speaker = static_cast<Person>(i), .text = *text};
        }
      }
      return std::nullopt;
    }

    void TakeScenes(GameTexts& _texts)
    {
      // In the order of SceneId.
      constexpr auto IDS = std::to_array<std::string_view>({
        "withCaller",
        "home",
        "toSuri",
        "toRenn",
        "unloaded",
        "madeBeds",
        "fire",
        "dutyList",
        "lightSwitch",
      });
      static_assert(IDS.size() == SCENE_COUNT && static_cast<std::size_t>(SceneId::LightSwitch) + 1 == SCENE_COUNT);
      for (std::size_t i = 0; i < SCENE_COUNT; ++i)
      {
        while (const std::optional<Spoken> spoken = FindSpoken(_texts, IDS[i], _texts.scenes[i].size()))
        {
          _texts.scenes[i].push_back(*spoken);
        }
        if (_texts.scenes[i].empty())
        {
          throw std::runtime_error(std::format("nobody says anything in the scene \"{}\"", IDS[i]));
        }
      }
    }

    /// Reads "The/20 rocks/40 are/10 cold/8. We/2 wait/30.": behind each word stands how much Raider speech it takes.
    std::vector<HeardWord> ReadRaiderLine(std::string_view _text)
    {
      std::vector<HeardWord> words;
      while (!_text.empty())
      {
        const std::string_view token = _text.substr(0, _text.find(' '));
        _text.remove_prefix(std::min(token.size() + 1, _text.size()));
        const std::size_t slash = token.find('/');
        int speech = 0;
        const char* const end = token.data() + token.size();
        const auto read = std::from_chars(slash < token.size() ? token.data() + slash + 1 : end, end, speech);
        if (read.ec != std::errc{})
        {
          throw std::runtime_error(std::format("\"{}\" in a line of the Raiders needs / and a number", token));
        }
        words.push_back({.text = std::string(token.substr(0, slash)), .after = std::string(read.ptr, end), .speech = speech});
        words.back().after += _text.empty() ? "" : " ";
      }
      return words;
    }

    void TakeRaiderLines(GameTexts& _texts)
    {
      for (std::size_t i = 0; i < LINE_COUNT; ++i)
      {
        _texts.raiderLines[i] = ReadRaiderLine(_texts.table.Take(std::format("raiderLine.{}", i)));
      }
    }

    void TakeParts(GameTexts& _texts)
    {
      constexpr std::array<std::string_view, PART_COUNT> IDS{"coil", "servo", "lens"};
      for (std::size_t i = 0; i < PART_COUNT; ++i)
      {
        _texts.parts[i] = {.one = _texts.table.Take(std::format("part.{}.one", IDS[i])),
                           .many = _texts.table.Take(std::format("part.{}.many", IDS[i]))};
      }
    }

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
        _texts.skills[i] = {.name = take("name"),
                            .person = _texts.people[static_cast<std::size_t>(ROWS[i].person)].name,
                            .gain = take("gain"),
                            .practice = take("practice")};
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
      constexpr std::array<std::string_view, FIND_COUNT> IDS{"scanner",    "plate",       "shortCannon", "radiator",
                                                             "deepShield", "afterburner", "heatStore"};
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
      constexpr std::array<std::string_view, FIT_PLACE_COUNT> PLACES{"nose", "spine", "stern"};
      for (std::size_t i = 0; i < FIT_PLACE_COUNT; ++i)
      {
        _texts.fitPlaces[i] = {.name = _texts.table.Take(std::format("fitPlace.{}.name", PLACES[i])),
                               .goesOn = _texts.table.Take(std::format("fitPlace.{}.goesOn", PLACES[i]))};
      }
    }

    void TakeRaiders(GameTexts& _texts)
    {
      constexpr std::array<std::string_view, RAIDER_KIND_COUNT - 1> IDS{"ram", "lurker"};
      _texts.raiders[0].name = "?";
      for (std::size_t i = 0; i < IDS.size(); ++i)
      {
        const auto take = [&](std::string_view _what) { return _texts.table.Take(std::format("raider.{}.{}", IDS[i], _what)); };
        _texts.raiders[i + 1] = {.name = take("name"),
                                 .attack = take("attack"),
                                 .weakness = take("weakness"),
                                 .advice = take("advice"),
                                 .destroyed = take("destroyed")};
      }
    }

  } // namespace

  GameTexts LoadGameTexts(const std::filesystem::path& _textFile)
  {
    const std::vector<std::byte> file = Neuron::ReadBinaryFile(_textFile);
    std::string json(file.size(), ' ');
    std::ranges::transform(file, json.begin(), [](std::byte _byte) { return static_cast<char>(_byte); });
    try
    {
      GameTexts texts;
      texts.table = Neuron::TextTable(json);
      std::ranges::transform(LINE_IDS, texts.lines.begin(), [&](std::string_view _id) { return texts.table.Take(_id); });
      TakePeopleAndRooms(texts);
      TakeWords(texts);
      TakeScenes(texts);
      TakeRaiderLines(texts);
      TakeParts(texts);
      TakeSkills(texts); // After the people, because it names them.
      TakeAbilities(texts);
      TakeFinds(texts);
      TakeRaiders(texts);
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

  std::string_view TextOf(TextId _id) noexcept
  {
    return g_texts.lines[static_cast<std::size_t>(_id)];
  }

  std::span<const Spoken> SpokenIn(SceneId _id) noexcept
  {
    return g_texts.scenes[static_cast<std::size_t>(_id)];
  }

} // namespace Game
