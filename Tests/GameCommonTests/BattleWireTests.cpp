#include "pch.h"

#include "BattleWire.h"
#include "Link.h"
#include "Prediction.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  namespace
  {

    SnapshotPacket FullPacket()
    {
      SnapshotPacket packet{.tick = 900, .lastCommand = 800, .recordNumber = 12, .snapshot = {}};
      BattleSnapshot& state = packet.snapshot;
      state.outcome = Outcome::Fighting;
      state.isSeen = true;
      state.region = {std::numeric_limits<std::int64_t>::min(), 5};
      state.ship.sector = {-4'000'000'000, 6};
      state.ship.flight.position = {-5000.0F, 1234.5F}; // Far out, where nobody goes. It must work there too.
      state.ship.heat = 33.0F;
      state.ship.isOverheated = true;
      state.ship.holdCount = 2;
      state.ship.progress.level = 3;
      state.ship.progress.experience = 250.0F;
      state.ship.progress.skills[2] = {.points = 11, .practice = 40.0F};
      state.ship.fitted.Add(FindKind::Radiator);
      state.finds[0] = {.state = FindState::Floating, .position = {1100.0F, -950.0F}};
      state.finds[1] = {.state = FindState::Carried, .holdOrder = 3, .position = {}};
      state.finds[5].state = FindState::Stored;
      state.hangarVisits = 9;
      state.locker = {{2, 1, 0}};
      state.storedParts = {{0, 3, 255}};
      state.piles.push_back({.position = {850.0F, -700.0F}, .parts = {{2, 0, 0}}});
      state.piles.push_back({.position = {-60.0F, 430.0F}, .parts = {{0, 1, 1}}});
      state.workFraction = 0.25F;
      state.story.power = Power::Full;
      state.story.hasReadLog = true;
      state.story.caller = CallerState::Floating;
      state.story.raiderCount = MOST_RAIDERS;
      state.story.Learn(Word::LightSwitch);
      state.story.Ask(Person::Renn, Word::LightSwitch);
      state.isDocked = true;
      state.callerPlace = {900.0F, -800.0F};
      state.callSeconds = 4.0F;
      state.hearing = Hearing::Listening;
      state.listenFraction = 0.75F;
      state.contacts[1].kind = RaiderKind::Lurker;
      state.contacts[1].state = ContactState::Seen;
      state.contacts[1].level = 7;
      state.contacts[1].position = {-4900.0F, 1200.0F};
      state.contacts[1].castFraction = 0.5F;
      state.contacts[1].burnSeconds = 3.0F;
      state.contacts[1].motion = MotionTrait::Turning;
      state.contacts[1].rhythm = RhythmTrait::Steady;
      state.contacts[1].considerFraction = 0.75F;
      state.contacts[1].noticeFraction = 0.25F;
      state.contacts[1].isUnderstood = true;
      state.contacts[1].isCalling = true;
      state.contacts[1].wouldBringOthers = true;
      state.contacts[1].odds = Odds::Bad;
      state.contacts[1].cargo = {{2, 0, 1}};
      state.contacts[1].isFooled = true;
      state.ship.kind = OwnShip::RamWithCallSign;
      state.ship.isPod = true;
      state.ship.isTowing = true;
      state.courier = {.state = CourierState::Towed, .position = {-5080.0F, 1250.0F}, .headingRadians = 0.5F};
      state.ship.jumpSeconds = 1.5F;
      state.ship.abilities = {.sharedSeconds = 0.5F, .jamSeconds = 7.0F, .aimPoints = 2, .last = Ability::Lance};
      state.friends.push_back({.position = {-5010.0F, 1300.0F},
                               .velocity = {},
                               .headingRadians = 1.0F,
                               .hullFraction = 0.5F,
                               .isThrusting = true,
                               .isPod = true,
                               .kind = OwnShip::RamWithShield,
                               .fitted = FindSet::FromBits(0b10010)});
      state.marks.push_back({.from = {1.0F, 2.0F}, .headingRadians = 3.0F, .lengthUnits = 4.0F, .halfWidthUnits = 5.0F, .progress = 0.6F});
      state.shots.push_back({.kind = ShotKind::Lance, .position = {-4700.0F, 1100.0F}, .velocity = {-800.0F, 12.0F}, .ageSeconds = 0.5F});
      state.bursts.push_back({.position = {-5001.0F, 1230.0F}, .radiusUnits = 30.0F, .ageSeconds = 0.1F});
      return packet;
    }

  } // namespace

  TEST_CLASS(BattleWireTests)
  {
  public:
    TEST_METHOD(CommandsSurviveTheWay)
    {
      CommandPacket packet;
      packet.firstNumber = 77;
      packet.commands.resize(3);
      packet.commands[1].input.slideRight = true;
      packet.commands[1].input.reverse = true;
      packet.commands[1].burst = true;
      packet.commands[2].aimPosition = {12.5F, -3.25F};
      packet.commands[2].restart = true;
      packet.commands[2].work = true;
      packet.commands[0].drop = true;
      packet.commands[0].targetIndex = 2;
      packet.commands[0].isConsidering = true;
      packet.commands[0].fire = true;
      packet.commands[0].pressedAbility = Ability::Jam;
      packet.commands[0].callsRaider = true;
      CommandPacket read;
      Assert::IsTrue(ReadCommands(WriteCommands(packet), read));
      Assert::IsTrue(read.firstNumber == 77 && read.commands.size() == 3);
      Assert::IsTrue(read.commands[1].input.reverse && !read.commands[0].input.reverse);
      Assert::IsTrue(read.commands[1].input.slideRight && read.commands[1].burst && !read.commands[1].fire);
      Assert::IsTrue(read.commands[2].restart && !read.commands[2].burst);
      Assert::IsTrue(read.commands[2].work && !read.commands[2].drop && read.commands[0].drop && !read.commands[0].work);
      Assert::AreEqual(-3.25F, read.commands[2].aimPosition.y, 0.0F);
      Assert::IsTrue(read.commands[0].targetIndex == 2 && read.commands[1].targetIndex == NO_TARGET);
      Assert::IsTrue(read.commands[0].isConsidering && !read.commands[1].isConsidering);
      Assert::IsTrue(read.commands[0].fire);
      Assert::IsTrue(read.commands[0].pressedAbility == Ability::Jam);
      Assert::IsTrue(read.commands[0].callsRaider && !read.commands[1].callsRaider);
    }

    TEST_METHOD(ADeedSurvivesTheWayAndDoesNotTravelWithTheKeys)
    {
      const Deed deed{.command = 77,
                      .changedFind = 4,
                      .story = {.action = StoryAction::Ask, .person = Person::Suri, .word = Word::Caller, .ship = OwnShip::RamWithShield}};
      Deed read;
      Assert::IsTrue(ReadDeed(WriteDeed(deed), read));
      Assert::IsTrue(read.command == 77 && read.changedFind == 4 && read.story.action == StoryAction::Ask);
      Assert::IsTrue(read.story.person == Person::Suri && read.story.word == Word::Caller && read.story.ship == OwnShip::RamWithShield);
      BattleCommand command;
      Assert::IsFalse(HasDeed(command));
      const std::size_t emptyBytes = WriteCommands({.firstNumber = 1, .commands = {command}}).size();
      command.changedFind = 4;
      Assert::IsTrue(HasDeed(command));
      command.story = deed.story;
      Assert::AreEqual(emptyBytes, WriteCommands({.firstNumber = 1, .commands = {command}}).size());
    }

    TEST_METHOD(AnAnswerIsUnderstoodByEveryVersion)
    {
      const RockMark rocks{.count = 3, .sum = {10.0F, -20.0F}};
      const std::vector<std::byte> welcome = WriteAnswer({.answer = Answer::Welcome, .rocks = rocks});
      AnswerPacket read;
      Assert::IsTrue(ReadAnswer(welcome, read) && read.answer == Answer::Welcome && AreSame(read.rocks, rocks));
      Assert::IsFalse(AreSame(rocks, {.count = 3, .sum = {12.0F, -20.0F}}));
      std::vector<std::byte> later = welcome; // A version that does not exist yet, and says more.
      later[0] = std::byte{99};
      later.push_back(std::byte{1});
      Assert::IsTrue(ReadAnswer(later, read) && read.answer == Answer::OtherVersion);

      std::vector<std::byte> hello = WriteHello({.isSameVersion = true});
      Hello heard;
      Assert::IsTrue(ReadHello(hello, heard) && heard.isSameVersion);
      hello[0] = std::byte{99};
      hello.resize(2);
      Assert::IsTrue(ReadHello(hello, heard) && !heard.isSameVersion);
      Assert::IsFalse(ReadHello(welcome, heard) || ReadAnswer(hello, read));
    }

    TEST_METHOD(OnlyPracticeDoesNotMakeANewRecord)
    {
      const RecordPacket record = RecordOf(FullPacket().snapshot, 1);
      RecordPacket other = record;
      other.progress.skills[2].practice += 1.0F;
      Assert::IsTrue(AreSameButForPractice(record, other) && !HaveSamePractice(record, other));
      other.finds[0].state = FindState::Carried;
      Assert::IsFalse(AreSameButForPractice(record, other));
    }

    TEST_METHOD(ASnapshotSurvivesTheWay)
    {
      const SnapshotPacket packet = FullPacket();
      SnapshotPacket read;
      Assert::IsTrue(ReadSnapshot(WriteSnapshot(packet), read));
      Assert::IsTrue(read.tick == 900 && read.lastCommand == 800 && read.recordNumber == 12);
      Assert::IsTrue(read.snapshot.story == Story{} && read.snapshot.finds[0].state == FindState::Unknown); // Those are in the record.
      RecordPacket record;
      Assert::IsTrue(ReadRecord(WriteRecord(RecordOf(packet.snapshot, 12)), record) && record.number == 12);
      PutInto(read.snapshot, record);
      const BattleSnapshot& state = read.snapshot;
      Assert::IsTrue(state.outcome == Outcome::Fighting && state.isSeen && state.ship.isOverheated);
      Assert::IsTrue(state.region == packet.snapshot.region && state.ship.sector == packet.snapshot.ship.sector);
      Assert::AreEqual(1234.5F, state.ship.flight.position.y, 0.0F);
      Assert::AreEqual(33.0F, state.ship.heat, 0.0F);
      Assert::IsTrue(state.ship.progress == packet.snapshot.ship.progress && state.contacts[1].level == 7);
      Assert::IsTrue(state.scenario == Scenario::Salvage);
      Assert::IsTrue(state.ship.holdCount == 2 && state.ship.fitted == packet.snapshot.ship.fitted && state.hangarVisits == 9);
      Assert::IsTrue(state.finds[0].state == FindState::Floating && state.finds[1].state == FindState::Carried);
      Assert::IsTrue(state.finds[1].holdOrder == 3 && state.finds[5].state == FindState::Stored);
      Assert::AreEqual(-950.0F, state.finds[0].position.y, 0.0F);
      Assert::IsTrue(state.locker == packet.snapshot.locker && state.storedParts == packet.snapshot.storedParts);
      Assert::IsTrue(state.piles.size() == 2 && state.piles[1].parts == packet.snapshot.piles[1].parts);
      Assert::AreEqual(-700.0F, state.piles[0].position.y, 0.0F);
      Assert::AreEqual(0.25F, state.workFraction, 0.0F);
      Assert::IsTrue(state.story == packet.snapshot.story && state.isDocked);
      Assert::AreEqual(-800.0F, state.callerPlace.y, 0.0F);
      Assert::AreEqual(4.0F, state.callSeconds, 0.0F);
      Assert::IsTrue(state.hearing == Hearing::Listening);
      Assert::AreEqual(0.75F, state.listenFraction, 0.0F);
      Assert::IsTrue(state.contacts[1].kind == RaiderKind::Lurker);
      Assert::AreEqual(0.5F, state.contacts[1].castFraction, 0.0F);
      Assert::AreEqual(3.0F, state.contacts[1].burnSeconds, 0.0F);
      Assert::IsTrue(state.contacts[1].motion == MotionTrait::Turning && state.contacts[1].rhythm == RhythmTrait::Steady);
      Assert::AreEqual(0.75F, state.contacts[1].considerFraction, 0.0F);
      Assert::AreEqual(0.25F, state.contacts[1].noticeFraction, 0.0F);
      Assert::IsTrue(state.contacts[1].isUnderstood && !state.contacts[1].isSeeingYou && state.contacts[1].odds == Odds::Bad);
      Assert::AreEqual(7.0F, state.ship.abilities.jamSeconds, 0.0F);
      Assert::IsTrue(state.ship.abilities.aimPoints == 2 && state.ship.abilities.last == Ability::Lance);
      Assert::IsTrue(state.friends.size() == 1 && state.friends[0].isThrusting && state.friends[0].isPod);
      Assert::IsTrue(state.contacts[1].cargo == packet.snapshot.contacts[1].cargo && state.contacts[0].cargo.IsEmpty());
      Assert::IsTrue(state.contacts[1].isFooled && !state.contacts[0].isFooled);
      Assert::IsTrue(state.ship.kind == OwnShip::RamWithCallSign && state.friends[0].kind == OwnShip::RamWithShield);
      Assert::IsTrue(state.ship.isPod && state.ship.isTowing && state.courier.state == CourierState::Towed);
      Assert::AreEqual(-5080.0F, state.courier.position.x, 0.0F);
      Assert::AreEqual(0.5F, state.courier.headingRadians, 0.0F);
      Assert::AreEqual(1.5F, state.ship.jumpSeconds, 0.0F);
      Assert::AreEqual(0.6F, state.marks.at(0).progress, 0.0F);
      Assert::AreEqual(-4700.0F, state.shots.at(0).position.x, 0.05F);
      Assert::AreEqual(-800.0F, state.shots.at(0).velocity.x, 0.05F);
      Assert::AreEqual(30.0F, state.bursts.at(0).radiusUnits, 0.0F);
    }

    TEST_METHOD(AShipInItsRegionNeedsOneSectorOnly)
    {
      SnapshotPacket packet = FullPacket();
      const std::size_t apartBytes = WriteSnapshot(packet).size();
      packet.snapshot.ship.sector = packet.snapshot.region;
      const std::vector<std::byte> bytes = WriteSnapshot(packet);
      Assert::AreEqual(apartBytes - sizeof(Sector), bytes.size());
      SnapshotPacket read;
      Assert::IsTrue(ReadSnapshot(bytes, read));
      Assert::IsTrue(IsInRegion(read.snapshot) && read.snapshot.region == packet.snapshot.region);
    }

    TEST_METHOD(ABrokenMessageIsRefusedWhereverItBreaks)
    {
      const std::vector<std::byte> whole = WriteSnapshot(FullPacket());
      SnapshotPacket read;
      for (std::size_t length = 0; length < whole.size(); ++length)
      {
        Assert::IsFalse(ReadSnapshot(std::span(whole).first(length), read));
      }
      std::vector<std::byte> tooLong = whole;
      tooLong.push_back(std::byte{0});
      Assert::IsFalse(ReadSnapshot(tooLong, read));
      std::vector<std::byte> otherVersion = whole;
      otherVersion[0] = std::byte{99};
      Assert::IsFalse(ReadSnapshot(otherVersion, read));
      CommandPacket commands;
      Assert::IsFalse(ReadCommands(whole, commands));
      const std::vector<std::byte> record = WriteRecord(RecordOf(FullPacket().snapshot, 1));
      RecordPacket readRecord;
      for (std::size_t length = 0; length < record.size(); ++length)
      {
        Assert::IsFalse(ReadRecord(std::span(record).first(length), readRecord));
      }
      Assert::IsFalse(ReadSnapshot(record, read) || ReadRecord(whole, readRecord));
    }

    TEST_METHOD(AFullFightFitsInOnePacketAndKeepsTheShotsOfRaiders)
    {
      SnapshotPacket packet = FullPacket();
      packet.snapshot.friends.resize(MAX_COMMANDERS - 1);
      packet.snapshot.marks.resize(RAIDER_COUNT);
      packet.snapshot.piles.resize(MOST_PILES);
      for (int i = 0; i < 200; ++i)
      {
        Shot shot;
        shot.kind = i >= 180 ? ShotKind::Raider : ShotKind::Cannon;
        shot.position = packet.snapshot.ship.flight.position;
        packet.snapshot.shots.push_back(shot);
        packet.snapshot.bursts.push_back({});
      }
      const std::vector<std::byte> bytes = WriteSnapshot(packet);
      Assert::IsTrue(bytes.size() <= Neuron::Link::MAX_MESSAGE_BYTES);
      SnapshotPacket read;
      Assert::IsTrue(ReadSnapshot(bytes, read));
      const auto raiderShotCount = std::ranges::count(read.snapshot.shots, ShotKind::Raider, &Shot::kind);
      Assert::IsTrue(raiderShotCount == 20);
    }

    TEST_METHOD(AKeyWorksInThePictureBeforeTheServerHeardIt)
    {
      BattleSnapshot state;
      state.scenario = Scenario::FightOnly;
      state.contacts[1] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {200.0F, 0.0F}};
      std::vector<BattleCommand> commands(12);
      for (BattleCommand& command : commands)
      {
        command.aimPosition = {100.0F, 0.0F};
        command.input.thrust = true;
        command.fire = true;
        command.targetIndex = 1;
      }
      PlayOn(state, commands, {}, {});
      Assert::IsTrue(state.outcome == Outcome::Fighting);
      Assert::IsTrue(state.ship.flight.position.x > 0.5F);
      Assert::IsTrue(state.shots.size() == 1);
      Assert::IsTrue(state.ship.heat > 0.0F);
    }

    TEST_METHOD(InTheStationTimePassesAndTheKeysDoNothing)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.isDocked = true;
      state.ship.sinceHurtSeconds = 5.0F;
      const std::vector<BattleCommand> commands(12, {.input = {.thrust = true}, .aimPosition = {100.0F, 0.0F}, .burst = true});
      PlayOn(state, commands, {}, {});
      Assert::AreEqual(0.0F, state.ship.flight.position.x, 0.001F);
      Assert::IsTrue(state.ship.sinceHurtSeconds > 5.05F); // Or it would look as if the ship was just hit.
    }
  };

} // namespace GameCommonTests
