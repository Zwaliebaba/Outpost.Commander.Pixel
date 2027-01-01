#include "pch.h"

#include "BattleWire.h"

#include "ByteStream.h"
#include "Link.h"

namespace Game
{

  using DirectX::XMFLOAT2;
  using Neuron::ByteReader;
  using Neuron::ByteWriter;

  namespace
  {

    // A change in anything below needs a new version. Two versions do not understand each other, and say so by staying silent.
    constexpr std::uint8_t VERSION = 20;

    enum class MessageKind : std::uint8_t
    {
      None,
      Commands,
      Snapshot,
      Introduction
    };

    constexpr float STEPS_PER_UNIT = 32.0F; // For what is only drawn: a thirty-second of a pixel.
    constexpr float STEPS_PER_SECOND = 50.0F;
    constexpr std::size_t SHOT_BYTES = 10;
    constexpr std::size_t FLASH_BYTES = 6;

    void WritePair(ByteWriter& _writer, const XMFLOAT2& _pair)
    {
      _writer.Write(_pair.x);
      _writer.Write(_pair.y);
    }

    XMFLOAT2 ReadPair(ByteReader& _reader) noexcept
    {
      const auto x = _reader.Read<float>();
      const auto y = _reader.Read<float>();
      return {x, y};
    }

    void WriteSmall(ByteWriter& _writer, float _value)
    {
      constexpr float LIMIT = std::numeric_limits<std::int16_t>::max();
      _writer.Write(static_cast<std::int16_t>(std::lround(std::clamp(_value * STEPS_PER_UNIT, -LIMIT, LIMIT))));
    }

    float ReadSmall(ByteReader& _reader) noexcept
    {
      return static_cast<float>(_reader.Read<std::int16_t>()) / STEPS_PER_UNIT;
    }

    void WriteSector(ByteWriter& _writer, const Sector& _sector)
    {
      _writer.Write(_sector.x);
      _writer.Write(_sector.y);
    }

    Sector ReadSector(ByteReader& _reader) noexcept
    {
      const auto x = _reader.Read<std::int64_t>();
      const auto y = _reader.Read<std::int64_t>();
      return {x, y};
    }

    /// A place near the ship takes half the room.
    void WriteNear(ByteWriter& _writer, const XMFLOAT2& _place, const XMFLOAT2& _ship)
    {
      WriteSmall(_writer, _place.x - _ship.x);
      WriteSmall(_writer, _place.y - _ship.y);
    }

    XMFLOAT2 ReadNear(ByteReader& _reader, const XMFLOAT2& _ship) noexcept
    {
      const float x = ReadSmall(_reader);
      const float y = ReadSmall(_reader);
      return {_ship.x + x, _ship.y + y};
    }

    void WriteAge(ByteWriter& _writer, float _seconds)
    {
      constexpr float LIMIT = std::numeric_limits<std::uint8_t>::max();
      _writer.Write(static_cast<std::uint8_t>(std::lround(std::clamp(_seconds * STEPS_PER_SECOND, 0.0F, LIMIT))));
    }

    float ReadAge(ByteReader& _reader) noexcept
    {
      return static_cast<float>(_reader.Read<std::uint8_t>()) / STEPS_PER_SECOND;
    }

    void WriteCommand(ByteWriter& _writer, const BattleCommand& _command)
    {
      const std::array<bool, 12> keys{_command.input.thrust,
                                      _command.input.brake,
                                      _command.input.reverse,
                                      _command.input.slideLeft,
                                      _command.input.slideRight,
                                      _command.fire,
                                      _command.burst,
                                      _command.restart,
                                      _command.work,
                                      _command.drop,
                                      _command.isConsidering,
                                      _command.callsRaider};
      std::uint32_t bits = 0;
      for (std::size_t i = 0; i < keys.size(); ++i)
      {
        bits |= (keys[i] ? 1U : 0U) << i;
      }
      _writer.Write(static_cast<std::uint16_t>(bits));
      WritePair(_writer, _command.aimPosition);
      _writer.Write(_command.targetIndex);
      _writer.Write(_command.pressedAbility);
      _writer.Write(_command.changedFind);
      _writer.Write(_command.story.action);
      if (_command.story.action != StoryAction::None)
      {
        _writer.Write(_command.story.person);
        _writer.Write(_command.story.word);
      }
    }

    BattleCommand ReadCommand(ByteReader& _reader) noexcept
    {
      const std::uint32_t bits = _reader.Read<std::uint16_t>();
      const auto isSet = [bits](std::uint32_t _index) { return ((bits >> _index) & 1U) != 0; };
      BattleCommand command;
      command.input.thrust = isSet(0);
      command.input.brake = isSet(1);
      command.input.reverse = isSet(2);
      command.input.slideLeft = isSet(3);
      command.input.slideRight = isSet(4);
      command.fire = isSet(5);
      command.burst = isSet(6);
      command.restart = isSet(7);
      command.work = isSet(8);
      command.drop = isSet(9);
      command.isConsidering = isSet(10);
      command.callsRaider = isSet(11);
      command.aimPosition = ReadPair(_reader);
      command.targetIndex = _reader.Read<std::uint8_t>();
      command.pressedAbility = _reader.ReadUpTo(Ability::Jam);
      command.changedFind = _reader.Read<std::uint8_t>();
      command.story.action = _reader.ReadUpTo(StoryAction::Pay);
      if (command.story.action != StoryAction::None)
      {
        command.story.person = _reader.ReadUpTo(Person::Marrow);
        command.story.word = _reader.ReadUpTo(Word::Still);
      }
      return command;
    }

    void WriteProgress(ByteWriter& _writer, const Progress& _progress)
    {
      _writer.Write(_progress.level);
      _writer.Write(_progress.experience);
      for (const SkillProgress& skill : _progress.skills)
      {
        _writer.Write(skill.points);
        _writer.Write(skill.practice);
      }
    }

    Progress ReadProgress(ByteReader& _reader) noexcept
    {
      Progress progress;
      progress.level = _reader.Read<std::uint8_t>();
      progress.experience = _reader.Read<float>();
      for (SkillProgress& skill : progress.skills)
      {
        skill.points = _reader.Read<std::uint8_t>();
        skill.practice = _reader.Read<float>();
      }
      return progress;
    }

    void WriteParts(ByteWriter& _writer, const Parts& _parts)
    {
      for (const std::uint8_t count : _parts.counts)
      {
        _writer.Write(count);
      }
    }

    Parts ReadParts(ByteReader& _reader) noexcept
    {
      Parts parts;
      for (std::uint8_t& count : parts.counts)
      {
        count = _reader.Read<std::uint8_t>();
      }
      return parts;
    }

    void WriteStory(ByteWriter& _writer, const Story& _story)
    {
      _writer.Write(_story.power);
      _writer.Write(_story.hasReadLog);
      _writer.Write(_story.trail);
      _writer.Write(_story.caller);
      _writer.Write(_story.raiderCount);
      _writer.Write(_story.isCallerShared);
      _writer.Write(_story.lineCount);
      _writer.Write(_story.words);
      for (const std::uint8_t bits : _story.asked)
      {
        _writer.Write(bits);
      }
    }

    Story ReadStory(ByteReader& _reader) noexcept
    {
      Story story;
      story.power = _reader.ReadUpTo(Power::Full);
      story.hasReadLog = _reader.Read<bool>();
      story.trail = _reader.ReadUpTo(Trail::ListRead);
      story.caller = _reader.ReadUpTo(CallerState::WithRenn);
      story.raiderCount = _reader.Read<std::uint8_t>();
      story.isCallerShared = _reader.Read<bool>();
      story.lineCount = _reader.Read<std::uint8_t>();
      story.words = _reader.Read<std::uint8_t>();
      for (std::uint8_t& bits : story.asked)
      {
        bits = _reader.Read<std::uint8_t>();
      }
      return story;
    }

    void WriteShip(ByteWriter& _writer, const CombatShip& _ship)
    {
      // In full, because the client goes on calculating with it.
      WritePair(_writer, _ship.flight.position);
      WritePair(_writer, _ship.flight.velocity);
      WritePair(_writer, _ship.burstVelocity);
      for (const float value :
           {_ship.flight.headingRadians, _ship.flight.turnRateRadiansPerSecond, _ship.hull, _ship.shield, _ship.heat, _ship.cannonSeconds,
            _ship.sinceShotSeconds, _ship.burstSeconds, _ship.sinceBurstSeconds, _ship.sinceHurtSeconds, _ship.abilities.sharedSeconds,
            _ship.abilities.ventSeconds, _ship.abilities.jamSeconds, _ship.abilities.queuedSeconds})
      {
        _writer.Write(value);
      }
      _writer.Write(_ship.flight.isThrusting);
      _writer.Write(_ship.isOverheated);
      _writer.Write(_ship.isPod);
      _writer.Write(_ship.jumpSeconds);
      _writer.Write(_ship.holdCount);
      _writer.Write(_ship.fitted.Bits());
      _writer.Write(_ship.abilities.aimPoints);
      _writer.Write(_ship.abilities.queued);
      _writer.Write(_ship.abilities.last);
      WriteProgress(_writer, _ship.progress);
    }

    CombatShip ReadShip(ByteReader& _reader) noexcept
    {
      CombatShip ship;
      ship.flight.position = ReadPair(_reader);
      ship.flight.velocity = ReadPair(_reader);
      ship.burstVelocity = ReadPair(_reader);
      for (float* value :
           {&ship.flight.headingRadians, &ship.flight.turnRateRadiansPerSecond, &ship.hull, &ship.shield, &ship.heat, &ship.cannonSeconds,
            &ship.sinceShotSeconds, &ship.burstSeconds, &ship.sinceBurstSeconds, &ship.sinceHurtSeconds, &ship.abilities.sharedSeconds,
            &ship.abilities.ventSeconds, &ship.abilities.jamSeconds, &ship.abilities.queuedSeconds})
      {
        *value = _reader.Read<float>();
      }
      ship.flight.isThrusting = _reader.Read<bool>();
      ship.isOverheated = _reader.Read<bool>();
      ship.isPod = _reader.Read<bool>();
      ship.jumpSeconds = _reader.Read<float>();
      ship.holdCount = std::min(_reader.Read<std::uint8_t>(), HOLD_SIZE);
      ship.fitted = FindSet::FromBits(_reader.Read<std::uint8_t>());
      ship.abilities.aimPoints = _reader.Read<std::uint8_t>();
      ship.abilities.queued = _reader.ReadUpTo(Ability::Jam);
      ship.abilities.last = _reader.ReadUpTo(Ability::Jam);
      ship.progress = ReadProgress(_reader);
      return ship;
    }

    void WriteContact(ByteWriter& _writer, const Contact& _contact)
    {
      _writer.Write(_contact.kind);
      _writer.Write(_contact.state);
      _writer.Write(_contact.level);
      WritePair(_writer, _contact.position);
      WritePair(_writer, _contact.velocity);
      _writer.Write(_contact.headingRadians);
      _writer.Write(_contact.hullFraction);
      _writer.Write(_contact.sinceHitSeconds);
      _writer.Write(_contact.isThrusting);
      _writer.Write(_contact.isOpen);
      _writer.Write(_contact.isFleeing);
      _writer.Write(_contact.isRunningHome);
      _writer.Write(_contact.isCalling);
      _writer.Write(_contact.wouldBringOthers);
      _writer.Write(_contact.castFraction);
      _writer.Write(_contact.burnSeconds);
      _writer.Write(_contact.heat);
      _writer.Write(_contact.motion);
      _writer.Write(_contact.material);
      _writer.Write(_contact.rhythm);
      _writer.Write(_contact.considerFraction);
      _writer.Write(_contact.isSeeingYou);
      _writer.Write(_contact.noticeFraction);
      _writer.Write(_contact.isUnderstood);
      _writer.Write(_contact.odds);
    }

    Contact ReadContact(ByteReader& _reader) noexcept
    {
      Contact contact;
      contact.kind = _reader.ReadUpTo(RaiderKind::Lurker);
      contact.state = _reader.ReadUpTo(ContactState::Destroyed);
      contact.level = _reader.Read<std::uint8_t>();
      contact.position = ReadPair(_reader);
      contact.velocity = ReadPair(_reader);
      contact.headingRadians = _reader.Read<float>();
      contact.hullFraction = _reader.Read<float>();
      contact.sinceHitSeconds = _reader.Read<float>();
      contact.isThrusting = _reader.Read<bool>();
      contact.isOpen = _reader.Read<bool>();
      contact.isFleeing = _reader.Read<bool>();
      contact.isRunningHome = _reader.Read<bool>();
      contact.isCalling = _reader.Read<bool>();
      contact.wouldBringOthers = _reader.Read<bool>();
      contact.castFraction = _reader.Read<float>();
      contact.burnSeconds = _reader.Read<float>();
      contact.heat = _reader.ReadUpTo(HeatTrait::Warm);
      contact.motion = _reader.ReadUpTo(MotionTrait::UnderPower);
      contact.material = _reader.ReadUpTo(MaterialTrait::Metallic);
      contact.rhythm = _reader.ReadUpTo(RhythmTrait::Irregular);
      contact.considerFraction = _reader.Read<float>();
      contact.isSeeingYou = _reader.Read<bool>();
      contact.noticeFraction = _reader.Read<float>();
      contact.isUnderstood = _reader.Read<bool>();
      contact.odds = _reader.ReadUpTo(Odds::Easy);
      return contact;
    }

    void WriteFriend(ByteWriter& _writer, const Friend& _friend)
    {
      WritePair(_writer, _friend.position);
      WritePair(_writer, _friend.velocity);
      _writer.Write(_friend.headingRadians);
      _writer.Write(_friend.hullFraction);
      _writer.Write(_friend.isThrusting);
      _writer.Write(_friend.isPod);
      _writer.Write(_friend.fitted.Bits());
    }

    Friend ReadFriend(ByteReader& _reader) noexcept
    {
      Friend other;
      other.position = ReadPair(_reader);
      other.velocity = ReadPair(_reader);
      other.headingRadians = _reader.Read<float>();
      other.hullFraction = _reader.Read<float>();
      other.isThrusting = _reader.Read<bool>();
      other.isPod = _reader.Read<bool>();
      other.fitted = FindSet::FromBits(_reader.Read<std::uint8_t>());
      return other;
    }

    void WriteMark(ByteWriter& _writer, const DangerMark& _mark)
    {
      WritePair(_writer, _mark.from);
      _writer.Write(_mark.headingRadians);
      _writer.Write(_mark.lengthUnits);
      _writer.Write(_mark.halfWidthUnits);
      _writer.Write(_mark.progress);
    }

    DangerMark ReadMark(ByteReader& _reader) noexcept
    {
      DangerMark mark;
      mark.from = ReadPair(_reader);
      mark.headingRadians = _reader.Read<float>();
      mark.lengthUnits = _reader.Read<float>();
      mark.halfWidthUnits = _reader.Read<float>();
      mark.progress = _reader.Read<float>();
      return mark;
    }

    /// How many things of one size still fit, when some room is kept for what follows.
    std::size_t CountThatFits(const ByteWriter& _writer, std::size_t _count, std::size_t _bytesEach, std::size_t _keptBytes) noexcept
    {
      const std::size_t used = _writer.Bytes().size() + _keptBytes;
      const std::size_t room = used < Neuron::Link::MAX_MESSAGE_BYTES ? Neuron::Link::MAX_MESSAGE_BYTES - used : 0;
      constexpr std::size_t LIMIT = std::numeric_limits<std::uint8_t>::max();
      return std::min({_count, room / _bytesEach, LIMIT});
    }

    void WriteHeader(ByteWriter& _writer, MessageKind _kind)
    {
      _writer.Write(VERSION);
      _writer.Write(_kind);
    }

    bool ReadHeader(ByteReader& _reader, MessageKind _kind) noexcept
    {
      const auto version = _reader.Read<std::uint8_t>();
      return version == VERSION && _reader.Read<MessageKind>() == _kind;
    }

  } // namespace

  std::vector<std::byte> WriteIntroduction(const Progress& _progress, const Belongings& _belongings, const Story& _story)
  {
    ByteWriter writer;
    WriteHeader(writer, MessageKind::Introduction);
    WriteProgress(writer, _progress);
    writer.Write(_belongings.stored.Bits());
    writer.Write(_belongings.fitted.Bits());
    WriteParts(writer, _belongings.parts);
    WriteStory(writer, _story);
    return {writer.Bytes().begin(), writer.Bytes().end()};
  }

  bool ReadIntroduction(std::span<const std::byte> _bytes, Progress& _progress, Belongings& _belongings, Story& _story)
  {
    ByteReader reader(_bytes);
    if (!ReadHeader(reader, MessageKind::Introduction))
    {
      return false;
    }
    _progress = ReadProgress(reader);
    _belongings.stored = FindSet::FromBits(reader.Read<std::uint8_t>());
    _belongings.fitted = FindSet::FromBits(reader.Read<std::uint8_t>());
    _belongings.parts = ReadParts(reader);
    _story = ReadStory(reader);
    return reader.IsComplete();
  }

  std::vector<std::byte> WriteCommands(const CommandPacket& _packet)
  {
    ByteWriter writer;
    WriteHeader(writer, MessageKind::Commands);
    writer.Write(_packet.firstNumber);
    const std::size_t count = std::min(_packet.commands.size(), MAX_COMMANDS_PER_PACKET);
    writer.Write(static_cast<std::uint8_t>(count));
    for (std::size_t i = 0; i < count; ++i)
    {
      WriteCommand(writer, _packet.commands[i]);
    }
    return {writer.Bytes().begin(), writer.Bytes().end()};
  }

  bool ReadCommands(std::span<const std::byte> _bytes, CommandPacket& _packet)
  {
    ByteReader reader(_bytes);
    if (!ReadHeader(reader, MessageKind::Commands))
    {
      return false;
    }
    _packet.firstNumber = reader.Read<std::uint32_t>();
    const std::size_t count = reader.Read<std::uint8_t>();
    _packet.commands.clear();
    for (std::size_t i = 0; i < count && !reader.IsBroken(); ++i)
    {
      _packet.commands.push_back(ReadCommand(reader));
    }
    return count <= MAX_COMMANDS_PER_PACKET && reader.IsComplete();
  }

  std::vector<std::byte> WriteSnapshot(const SnapshotPacket& _packet)
  {
    const BattleSnapshot& snapshot = _packet.snapshot;
    const XMFLOAT2& ship = snapshot.ship.flight.position;
    ByteWriter writer;
    WriteHeader(writer, MessageKind::Snapshot);
    writer.Write(_packet.tick);
    writer.Write(_packet.lastCommand);
    writer.Write(_packet.isIntroduced);
    writer.Write(snapshot.scenario);
    writer.Write(snapshot.outcome);
    writer.Write(snapshot.elapsedSeconds);
    writer.Write(snapshot.isSeen);
    WriteSector(writer, snapshot.region);
    writer.Write(IsInRegion(snapshot));
    if (!IsInRegion(snapshot))
    {
      WriteSector(writer, snapshot.ship.sector);
    }
    WriteShip(writer, snapshot.ship);
    for (const Contact& contact : snapshot.contacts)
    {
      WriteContact(writer, contact);
    }
    for (const Find& find : snapshot.finds)
    {
      writer.Write(find.state);
      writer.Write(find.holdOrder);
      WritePair(writer, find.position);
    }
    writer.Write(snapshot.workFraction);
    writer.Write(snapshot.hangarVisits);
    WriteParts(writer, snapshot.locker);
    WriteParts(writer, snapshot.storedParts);
    writer.Write(static_cast<std::uint8_t>(snapshot.piles.size()));
    for (const PartPile& pile : snapshot.piles)
    {
      WritePair(writer, pile.position);
      WriteParts(writer, pile.parts);
    }
    WriteStory(writer, snapshot.story);
    writer.Write(snapshot.isDocked);
    WritePair(writer, snapshot.callerPlace);
    writer.Write(snapshot.callSeconds);
    writer.Write(snapshot.hearing);
    writer.Write(snapshot.listenFraction);
    writer.Write(static_cast<std::uint8_t>(snapshot.friends.size()));
    for (const Friend& other : snapshot.friends)
    {
      WriteFriend(writer, other);
    }
    writer.Write(static_cast<std::uint8_t>(snapshot.marks.size()));
    for (const DangerMark& mark : snapshot.marks)
    {
      WriteMark(writer, mark);
    }

    std::vector<Shot> shots = snapshot.shots;
    std::ranges::stable_partition(shots, [](const Shot& _shot) { return _shot.kind == ShotKind::Raider; });
    constexpr std::size_t COUNT_BYTES = 2; // Of the shots and of the flashes.
    const std::size_t shotCount = CountThatFits(writer, shots.size(), SHOT_BYTES, COUNT_BYTES);
    writer.Write(static_cast<std::uint8_t>(shotCount));
    for (std::size_t i = 0; i < shotCount; ++i)
    {
      writer.Write(shots[i].kind);
      WriteNear(writer, shots[i].position, ship);
      WriteNear(writer, shots[i].velocity, {});
      WriteAge(writer, shots[i].ageSeconds);
    }
    const std::size_t burstCount = CountThatFits(writer, snapshot.bursts.size(), FLASH_BYTES, 1);
    writer.Write(static_cast<std::uint8_t>(burstCount));
    for (const Burst& burst : std::span(snapshot.bursts).last(burstCount))
    {
      WriteNear(writer, burst.position, ship);
      writer.Write(static_cast<std::uint8_t>(std::lround(burst.radiusUnits)));
      WriteAge(writer, burst.ageSeconds);
    }
    return {writer.Bytes().begin(), writer.Bytes().end()};
  }

  bool ReadSnapshot(std::span<const std::byte> _bytes, SnapshotPacket& _packet)
  {
    ByteReader reader(_bytes);
    if (!ReadHeader(reader, MessageKind::Snapshot))
    {
      return false;
    }
    _packet.tick = reader.Read<std::uint32_t>();
    _packet.lastCommand = reader.Read<std::uint32_t>();
    _packet.isIntroduced = reader.Read<bool>();
    BattleSnapshot& snapshot = _packet.snapshot;
    snapshot = {};
    snapshot.scenario = reader.ReadUpTo(Scenario::FightOnly);
    snapshot.outcome = reader.ReadUpTo(Outcome::Lost);
    snapshot.elapsedSeconds = reader.Read<float>();
    snapshot.isSeen = reader.Read<bool>();
    snapshot.region = ReadSector(reader);
    const Sector sector = reader.Read<bool>() ? snapshot.region : ReadSector(reader);
    snapshot.ship = ReadShip(reader);
    snapshot.ship.sector = sector;
    const XMFLOAT2 ship = snapshot.ship.flight.position;
    for (Contact& contact : snapshot.contacts)
    {
      contact = ReadContact(reader);
    }
    for (Find& find : snapshot.finds)
    {
      find.state = reader.ReadUpTo(FindState::Fitted);
      find.holdOrder = reader.Read<std::uint8_t>();
      find.position = ReadPair(reader);
    }
    snapshot.workFraction = reader.Read<float>();
    snapshot.hangarVisits = reader.Read<std::uint8_t>();
    snapshot.locker = ReadParts(reader);
    snapshot.storedParts = ReadParts(reader);
    for (std::size_t count = reader.Read<std::uint8_t>(); count > 0 && !reader.IsBroken(); --count)
    {
      PartPile pile;
      pile.position = ReadPair(reader);
      pile.parts = ReadParts(reader);
      snapshot.piles.push_back(pile);
    }
    snapshot.story = ReadStory(reader);
    snapshot.isDocked = reader.Read<bool>();
    snapshot.callerPlace = ReadPair(reader);
    snapshot.callSeconds = reader.Read<float>();
    snapshot.hearing = reader.ReadUpTo(Hearing::Listening);
    snapshot.listenFraction = reader.Read<float>();
    for (std::size_t count = reader.Read<std::uint8_t>(); count > 0 && !reader.IsBroken(); --count)
    {
      snapshot.friends.push_back(ReadFriend(reader));
    }
    for (std::size_t count = reader.Read<std::uint8_t>(); count > 0 && !reader.IsBroken(); --count)
    {
      snapshot.marks.push_back(ReadMark(reader));
    }
    for (std::size_t count = reader.Read<std::uint8_t>(); count > 0 && !reader.IsBroken(); --count)
    {
      Shot shot;
      shot.kind = reader.ReadUpTo(ShotKind::Raider);
      shot.position = ReadNear(reader, ship);
      shot.velocity = ReadNear(reader, {});
      shot.ageSeconds = ReadAge(reader);
      snapshot.shots.push_back(shot);
    }
    for (std::size_t count = reader.Read<std::uint8_t>(); count > 0 && !reader.IsBroken(); --count)
    {
      Burst burst;
      burst.position = ReadNear(reader, ship);
      burst.radiusUnits = static_cast<float>(reader.Read<std::uint8_t>());
      burst.ageSeconds = ReadAge(reader);
      snapshot.bursts.push_back(burst);
    }
    return reader.IsComplete();
  }

} // namespace Game
