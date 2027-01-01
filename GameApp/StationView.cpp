#include "pch.h"

#include "StationView.h"

#include "PartsTexts.h"
#include "StoryTexts.h"

#include <array>
#include <format>
#include <string>

namespace Game
{

  using DirectX::XMINT2;
  using Neuron::Tint;

  namespace
  {

    constexpr Tint BACKGROUND_COLOR{8, 9, 20, 255};
    constexpr Tint ROW_COLOR{30, 36, 62, 255};
    constexpr Tint CHOSEN_ROW_COLOR{44, 58, 98, 255};

    constexpr std::int32_t LEFT = 8;
    constexpr std::int32_t COLUMN_WIDTH = 144;
    constexpr XMINT2 PICTURE{160, 22};
    constexpr XMINT2 PICTURE_SIZE{320, 180};
    constexpr std::int32_t RIGHT = 488;
    constexpr std::int32_t LISTS_TOP = 34;
    constexpr std::int32_t ROW_HEIGHT = 16;
    constexpr std::int32_t PEOPLE_TOP = 130;
    constexpr std::int32_t PERSON_HEIGHT = 18;
    constexpr std::int32_t GIVE_TOP = 160;
    constexpr std::int32_t GIVE_HEIGHT = 26;
    constexpr std::int32_t PAY_TOP = 222;
    constexpr std::int32_t SPOKEN_TOP = 206;
    constexpr std::int32_t NOTEBOOK_TOP = 266;
    constexpr std::int32_t LARGE_LINE_HEIGHT = 12;
    constexpr std::int32_t PORTRAIT_PIXELS = 48;

    constexpr std::array<Person, 2> RECEIVERS{Person::Suri, Person::Renn};

    /// The picture of a room in Rooms.dds. All doors that are shut look the same.
    std::uint32_t SliceOf(Room _room, const Story& _story) noexcept
    {
      constexpr std::uint32_t SHUT_DOOR = 2;
      constexpr std::uint32_t WITHOUT_BREAKER = 3; // The hangar, and then the quarters.
      constexpr std::uint32_t WITH_STILL = 5;      // Behind the crates in the hangar.
      if (IsShut(_room))
      {
        return SHUT_DOOR;
      }
      if (_room == Room::Hangar && _story.Knows(Word::Still))
      {
        return WITH_STILL;
      }
      return static_cast<std::uint32_t>(_room) + (_story.power == Power::Full ? 0 : WITHOUT_BREAKER);
    }

    template <typename Fn> void ForEachRoom(Fn _do)
    {
      for (std::size_t i = 0; i < ROOM_COUNT; ++i)
      {
        _do(static_cast<Room>(i));
      }
    }
    template <typename Fn> void ForEachPerson(Fn _do)
    {
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        _do(static_cast<Person>(i));
      }
    }
    template <typename Fn> void ForEachWord(std::size_t _count, Fn _do)
    {
      for (std::size_t i = 0; i < _count; ++i)
      {
        _do(static_cast<Word>(i));
      }
    }

  } // namespace

  bool ScreenArea::Contains(const XMINT2& _pixel) const noexcept
  {
    return _pixel.x >= topLeft.x && _pixel.y >= topLeft.y && _pixel.x < topLeft.x + size.x && _pixel.y < topLeft.y + size.y;
  }

  XMINT2 ScreenArea::Middle() const noexcept
  {
    return {topLeft.x + size.x / 2, topLeft.y + size.y / 2};
  }

  StationView::StationView(const GameTextures& _textures)
    : Canvas(_textures)
  {
  }

  ScreenArea StationView::AreaOfFitting() noexcept
  {
    constexpr XMINT2 SIZE{150, 17};
    return {{PICTURE.x + (PICTURE_SIZE.x - SIZE.x) / 2, PICTURE.y + PICTURE_SIZE.y - SIZE.y - 5}, SIZE};
  }

  ScreenArea StationView::AreaOf(Room _room) noexcept
  {
    return {{LEFT, LISTS_TOP + static_cast<std::int32_t>(_room) * ROW_HEIGHT}, {COLUMN_WIDTH, ROW_HEIGHT - 2}};
  }

  ScreenArea StationView::AreaOf(Person _person) noexcept
  {
    return {{LEFT, PEOPLE_TOP + static_cast<std::int32_t>(_person) * PERSON_HEIGHT}, {COLUMN_WIDTH, PERSON_HEIGHT - 2}};
  }

  ScreenArea StationView::AreaOf(Word _word, const Story& _story) noexcept
  {
    std::int32_t row = 0;
    ForEachWord(static_cast<std::size_t>(_word), [&](Word _before) { row += _story.Knows(_before) ? 1 : 0; });
    return {{RIGHT, LISTS_TOP + row * ROW_HEIGHT}, {COLUMN_WIDTH, ROW_HEIGHT - 2}};
  }

  ScreenArea StationView::AreaOfThing(Word _thing) noexcept
  {
    // In the pictures that Tools/BakeRooms.py makes.
    constexpr std::array<ScreenArea, THING_COUNT> PLACES{{
      {{55, 68}, {197, 100}},
      {{263, 58}, {56, 90}},
      {{4, 66}, {32, 54}},
      {{280, 93}, {22, 26}},
    }};
    ScreenArea area = PLACES[static_cast<std::size_t>(_thing)];
    area.topLeft.x += PICTURE.x;
    area.topLeft.y += PICTURE.y;
    return area;
  }

  ScreenArea StationView::AreaOfSwitchboard() noexcept
  {
    return {{PICTURE.x + 66, PICTURE.y + 86}, {34, 56}};
  }

  ScreenArea StationView::AreaToGive(Person _receiver) noexcept
  {
    return {{RIGHT, GIVE_TOP + (_receiver == Person::Suri ? 0 : GIVE_HEIGHT + 2)}, {COLUMN_WIDTH, GIVE_HEIGHT}};
  }

  ScreenArea StationView::AreaToPay() noexcept
  {
    return {{RIGHT, PAY_TOP}, {COLUMN_WIDTH, GIVE_HEIGHT}};
  }

  bool StationView::CanFit(const Story& _story) noexcept
  {
    const StoryStep step = StepOf(_story);
    return step == StoryStep::FirstRaider || step == StoryStep::Open;
  }

  bool StationView::IsShown(Room _room, const Story& _story) noexcept
  {
    const StoryStep step = StepOf(_story);
    return step > StoryStep::LookAround || (step == StoryStep::LookAround && !IsShut(_room));
  }

  bool StationView::AreCrewShown(const Story& _story) noexcept
  {
    return StepOf(_story) > StoryStep::LookAround || (_story.power == Power::Full && _story.words != 0);
  }

  void StationView::Say(std::optional<Person> _speaker, std::string_view _text)
  {
    m_scene.assign({{_speaker, _text}});
  }

  void StationView::SayNext(std::span<const Spoken> _scene)
  {
    m_scene.insert(m_scene.end(), _scene.begin(), _scene.end());
  }

  StoryCommand StationView::Step(const BattleSnapshot& _state, const XMINT2& _mousePixel, bool _isClicked)
  {
    if (!_state.isDocked)
    {
      m_isInside = false;
      m_wantsFitting = false;
      return {};
    }
    if (!m_isInside)
    {
      m_isInside = true;
      m_room = Room::Hangar;
      m_person.reset();
      m_scene.clear();
      SayNext(SceneOf(StepOf(_state.story)));
      return {};
    }
    if (_isClicked && HasMoreToSay())
    {
      m_wantsFitting = false;
      m_scene.erase(m_scene.begin());
      m_person = AreCrewShown(_state.story) ? m_scene.front().speaker : std::nullopt; // The list of the crew shows who that is.
      return {};
    }
    m_wantsFitting = _isClicked && m_room == Room::Hangar && CanFit(_state.story) && AreaOfFitting().Contains(_mousePixel);
    return _isClicked && !m_wantsFitting ? Click(_state, _mousePixel) : StoryCommand{};
  }

  StoryCommand StationView::Click(const BattleSnapshot& _state, const XMINT2& _pixel)
  {
    const Story& story = _state.story;
    StoryCommand command;
    ForEachRoom(
      [&](Room _room)
      {
        if (IsShown(_room, story) && AreaOf(_room).Contains(_pixel))
        {
          m_room = _room;
          m_person.reset();
          Say({}, SightOf(_room, story));
        }
      });
    ForEachPerson(
      [&](Person _person)
      {
        if (AreCrewShown(story) && AreaOf(_person).Contains(_pixel))
        {
          m_person = _person;
          Say(_person, GreetingOf(_person));
        }
      });
    ForEachWord(WORD_COUNT,
                [&](Word _word)
                {
                  if (!AreCrewShown(story) || !story.Knows(_word) || !AreaOf(_word, story).Contains(_pixel))
                  {
                    return;
                  }
                  if (!m_person.has_value())
                  {
                    Say({}, "Whom do you want to ask? Click on somebody of the crew first.");
                    return;
                  }
                  command = {.action = StoryAction::Ask, .person = *m_person, .word = _word};
                  Say(m_person, AnswerOf(*m_person, _word));
                });
    for (const Person receiver : RECEIVERS)
    {
      if (StepOf(story) == StoryStep::GiveCaller && AreaToGive(receiver).Contains(_pixel))
      {
        command = {.action = StoryAction::Give, .person = receiver, .word = Word::Caller};
        m_person = receiver;
        m_scene.clear();
        SayNext(GivingScene(receiver));
      }
    }
    if (const StoryCommand inRoom = ClickInRoom(story, _pixel); inRoom.action != StoryAction::None)
    {
      command = inRoom;
    }
    if (m_person.has_value() && command.action == StoryAction::None && AreaToPay().Contains(_pixel))
    {
      const Parts wanted = WantOf(story, *m_person);
      if (!wanted.IsEmpty() && _state.storedParts.Has(wanted))
      {
        command = {.action = StoryAction::Pay, .person = *m_person, .word = Word::Coils};
        Say(m_person, PaidText(*m_person));
      }
    }
    return command;
  }

  StoryCommand StationView::ClickInRoom(const Story& _story, const XMINT2& _pixel)
  {
    StoryCommand command;
    if (_story.power == Power::BreakerAboard && m_room == Room::Hangar && AreaOfSwitchboard().Contains(_pixel))
    {
      m_scene.clear();
      SayNext(RepairScene());
      SayNext(SceneOf(StoryStep::LookAround));
      return {.action = StoryAction::Repair, .person = {}, .word = {}};
    }
    ForEachWord(THING_COUNT,
                [&](Word _thing)
                {
                  if (_story.power != Power::Full || RoomOf(_thing) != m_room || !AreaOfThing(_thing).Contains(_pixel))
                  {
                    return;
                  }
                  command = {.action = StoryAction::Look, .person = {}, .word = _thing};
                  const Spoken clue = ClueOf(_thing);
                  m_person = clue.speaker; // Whoever has just said it can be asked about it.
                  Say(clue.speaker, clue.text);
                  Story after = _story;
                  after.Learn(_thing);
                  if (StepOf(_story) == StoryStep::LookAround && StepOf(after) != StoryStep::LookAround)
                  {
                    SayNext(ConclusionScene());
                    SayNext(SceneOf(StepOf(after)));
                  }
                });
    return command;
  }

  std::span<const Neuron::Sprite> StationView::Build(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    Clear();
    if (m_hangar != nullptr && m_hangar->IsOpen())
    {
      m_hangar->Draw(*this, _state);
      AddArrow(_mousePixel);
      return Sprites();
    }
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, BACKGROUND_COLOR);
    // What comes next, and the next question, wait until everybody has spoken.
    AddText(Large(), HasMoreToSay() ? std::string("The station") : StationGoal(_state), {LEFT, 7}, QUEST_COLOR);
    AddTextRight(Small(), "W or Esc: back into the ship", {SCREEN_WIDTH - LEFT, 8}, QUIET_TEXT_COLOR);
    if (IsShown(Room::Hangar, _state.story))
    {
      AddRooms(_state.story, _mousePixel);
    }
    if (AreCrewShown(_state.story))
    {
      AddPeople(_state.story, _mousePixel);
      AddWords(_state.story, _mousePixel);
    }
    if (StepOf(_state.story) == StoryStep::Open)
    {
      AddStorage(_state, _mousePixel);
    }
    AddRoomPicture(_state.story, _mousePixel);
    AddSpoken();
    AddNotebook(_state.story);
    AddArrow(_mousePixel);
    return Sprites();
  }

  void StationView::AddRow(const ScreenArea& _area, bool _isBelowMouse, bool _isChosen)
  {
    AddBar(_area.topLeft, _area.size.x, _area.size.y, _isChosen || _isBelowMouse ? CHOSEN_ROW_COLOR : ROW_COLOR);
    if (_isChosen)
    {
      AddBar(_area.topLeft, 2, _area.size.y, QUEST_COLOR);
    }
  }

  void StationView::AddRooms(const Story& _story, const XMINT2& _mousePixel)
  {
    AddText(Small(), "Rooms", {LEFT, LISTS_TOP - 10}, QUIET_TEXT_COLOR);
    ForEachRoom(
      [&](Room _room)
      {
        if (!IsShown(_room, _story))
        {
          return;
        }
        const ScreenArea area = AreaOf(_room);
        AddRow(area, area.Contains(_mousePixel), m_room == _room);
        AddText(Large(), NameOf(_room), {area.topLeft.x + 6, area.topLeft.y + 3},
                IsLit(_room, _story.power) && !IsShut(_room) ? TEXT_COLOR : QUIET_TEXT_COLOR);
        if (IsShut(_room) || !IsLit(_room, _story.power))
        {
          AddTextRight(Small(), IsShut(_room) ? "shut" : "dark", {area.topLeft.x + area.size.x - 5, area.topLeft.y + 4}, QUIET_TEXT_COLOR);
        }
      });
  }

  void StationView::AddPeople(const Story& _story, const XMINT2& _mousePixel)
  {
    AddText(Small(), "Crew", {LEFT, PEOPLE_TOP - 10}, QUIET_TEXT_COLOR);
    ForEachPerson(
      [&](Person _person)
      {
        const ScreenArea area = AreaOf(_person);
        AddRow(area, area.Contains(_mousePixel), m_person == _person);
        AddText(Large(), NameOf(_person), {area.topLeft.x + 6, area.topLeft.y + 4}, TEXT_COLOR);
        AddTextRight(Small(), WorkOf(_person), {area.topLeft.x + area.size.x - 12, area.topLeft.y + 5}, QUIET_TEXT_COLOR);
        if ((_story.words & ~static_cast<unsigned>(_story.asked[static_cast<std::size_t>(_person)])) != 0)
        {
          AddBar({area.topLeft.x + area.size.x - 7, area.topLeft.y + 6}, 3, 3, QUEST_COLOR); // There is still something to ask.
        }
      });
  }

  void StationView::AddWords(const Story& _story, const XMINT2& _mousePixel)
  {
    AddText(Small(), m_person.has_value() ? std::format("Ask {} about", NameOf(*m_person)) : std::string("What you can ask about"),
            {RIGHT, LISTS_TOP - 10}, QUIET_TEXT_COLOR);
    if (_story.words == 0)
    {
      AddText(Small(), "Nothing yet. Look around.", {RIGHT, LISTS_TOP + 4}, QUIET_TEXT_COLOR);
    }
    ForEachWord(WORD_COUNT,
                [&](Word _word)
                {
                  if (_story.Knows(_word))
                  {
                    const ScreenArea area = AreaOf(_word, _story);
                    const bool isAsked = m_person.has_value() && _story.HasAsked(*m_person, _word);
                    AddRow(area, area.Contains(_mousePixel), false);
                    AddText(Large(), NameOf(_word), {area.topLeft.x + 6, area.topLeft.y + 3}, isAsked ? QUIET_TEXT_COLOR : TEXT_COLOR);
                  }
                });
    if (StepOf(_story) != StoryStep::GiveCaller || HasMoreToSay())
    {
      return;
    }
    AddText(Small(), "The caller. There is only one:", {RIGHT, GIVE_TOP - 10}, QUEST_COLOR);
    for (const Person receiver : RECEIVERS)
    {
      const ScreenArea area = AreaToGive(receiver);
      AddRow(area, area.Contains(_mousePixel), false);
      AddText(Large(), std::format("Give it to {}", NameOf(receiver)), {area.topLeft.x + 6, area.topLeft.y + 4}, QUEST_COLOR);
      AddText(Small(), receiver == Person::Suri ? "To learn what Raiders say" : "To call one away from the rest",
              {area.topLeft.x + 6, area.topLeft.y + 16}, TEXT_COLOR);
    }
  }

  void StationView::AddStorage(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    constexpr std::int32_t STORAGE_TOP = 208;
    if (!_state.storedParts.IsEmpty())
    {
      AddText(Small(), "In storage", {LEFT, STORAGE_TOP}, QUIET_TEXT_COLOR);
      std::int32_t top = STORAGE_TOP + 11;
      for (std::size_t i = 0; i < PART_COUNT; ++i)
      {
        Parts ofKind;
        ofKind.counts[i] = _state.storedParts.counts[i];
        if (!ofKind.IsEmpty())
        {
          AddText(Large(), TextOf(ofKind), {LEFT + 6, top}, TEXT_COLOR);
          top += LARGE_LINE_HEIGHT;
        }
      }
    }
    if (!m_person.has_value())
    {
      return;
    }
    const Person person = *m_person;
    const Parts wanted = WantOf(_state.story, person);
    if (wanted.IsEmpty())
    {
      return;
    }
    const bool isEnough = _state.storedParts.Has(wanted);
    const ScreenArea area = AreaToPay();
    AddRow(area, isEnough && area.Contains(_mousePixel), false);
    AddText(Large(), std::format("{} {}", isEnough ? "Give it to" : "Not enough for", NameOf(person)),
            {area.topLeft.x + 6, area.topLeft.y + 4}, isEnough ? QUEST_COLOR : QUIET_TEXT_COLOR);
    AddText(Small(), TextOf(wanted), {area.topLeft.x + 6, area.topLeft.y + 16}, isEnough ? TEXT_COLOR : QUIET_TEXT_COLOR);
  }

  void StationView::AddRoomPicture(const Story& _story, const XMINT2& _mousePixel)
  {
    AddPicture(TextureId::Rooms, SliceOf(m_room, _story), PICTURE);
    if (IsShut(m_room))
    {
      constexpr std::int32_t PLATE_MIDDLE_Y = 84;
      AddTextCentered(Small(), NameOf(m_room), PICTURE.y + PLATE_MIDDLE_Y - 3, QUIET_TEXT_COLOR);
      return;
    }
    ForEachWord(THING_COUNT,
                [&](Word _thing)
                {
                  const ScreenArea area = AreaOfThing(_thing);
                  const bool isBelowMouse = area.Contains(_mousePixel);
                  if (HasMoreToSay() || _story.power != Power::Full || RoomOf(_thing) != m_room || (_story.Knows(_thing) && !isBelowMouse))
                  {
                    return;
                  }
                  AddCorners(area.Middle(), {area.size.x / 2, area.size.y / 2}, isBelowMouse ? QUEST_COLOR : TEXT_COLOR);
                });
    if (m_room == Room::Hangar && CanFit(_story) && !HasMoreToSay())
    {
      const ScreenArea area = AreaOfFitting();
      AddRow(area, area.Contains(_mousePixel), false);
      AddTextCentered(Large(), "H: what is on the ship", area.topLeft.y + 5, QUEST_COLOR);
    }
    if (m_room == Room::Hangar && _story.power == Power::BreakerAboard)
    {
      constexpr std::string_view LABEL = "Put the breaker in";
      const ScreenArea area = AreaOfSwitchboard();
      AddCorners(area.Middle(), {area.size.x / 2, area.size.y / 2}, area.Contains(_mousePixel) ? QUEST_COLOR : TEXT_COLOR);
      const XMINT2 place{area.Middle().x - TextWidth(Large(), LABEL) / 2, area.topLeft.y - 15};
      AddBar({place.x - 4, place.y - 3}, TextWidth(Large(), LABEL) + 8, 13, PANEL_COLOR);
      AddText(Large(), LABEL, place, QUEST_COLOR);
    }
  }

  void StationView::AddSpoken()
  {
    constexpr std::int32_t HEIGHT = 56;
    constexpr std::int32_t MARGIN = 6;
    AddBar({PICTURE.x, SPOKEN_TOP}, PICTURE_SIZE.x, HEIGHT, ROW_COLOR);
    std::int32_t left = PICTURE.x + MARGIN;
    std::int32_t top = SPOKEN_TOP + 5;
    const std::optional<Person> speaker = m_scene.empty() ? std::nullopt : m_scene.front().speaker;
    if (HasMoreToSay())
    {
      AddTextRight(Small(), "Click: go on", {PICTURE.x + PICTURE_SIZE.x - MARGIN, SPOKEN_TOP + HEIGHT - 9}, QUEST_COLOR);
    }
    if (speaker.has_value())
    {
      AddPart(TextureId::CrewPortraits, 0, {static_cast<std::int32_t>(*speaker) * PORTRAIT_PIXELS, 0, PORTRAIT_PIXELS, PORTRAIT_PIXELS},
              {left, SPOKEN_TOP + 4});
      left += PORTRAIT_PIXELS + MARGIN;
    }
    for (const std::string_view line : WrapText(Large(), Text(), PICTURE.x + PICTURE_SIZE.x - MARGIN - left))
    {
      AddText(Large(), line, {left, top}, TEXT_COLOR);
      top += LARGE_LINE_HEIGHT;
    }
  }

  void StationView::AddNotebook(const Story& _story)
  {
    constexpr std::int32_t LINE_HEIGHT = 10; // Low enough for all seven.
    constexpr std::int32_t HEARD_LEFT = 320;
    AddBar({LEFT, NOTEBOOK_TOP}, SCREEN_WIDTH - 2 * LEFT, SCREEN_HEIGHT - NOTEBOOK_TOP - 6, PANEL_COLOR);
    constexpr std::string_view TITLE = "Suri's notebook";
    AddText(Small(), TITLE, {LEFT + 6, NOTEBOOK_TOP + 4}, QUIET_TEXT_COLOR);
    AddText(Large(), HasMoreToSay() ? std::string_view{} : QuestionOf(_story), {LEFT + 14 + TextWidth(Small(), TITLE), NOTEBOOK_TOP + 3},
            QUEST_COLOR);
    std::int32_t top = NOTEBOOK_TOP + 14;
    ForEachWord(WORD_COUNT,
                [&](Word _word)
                {
                  if (_story.Knows(_word) && !NoteOf(_word).empty())
                  {
                    AddText(Large(), NoteOf(_word), {LEFT + 6, top}, TEXT_COLOR);
                    top += LINE_HEIGHT;
                  }
                });
    ForEachPerson(
      [&](Person _person)
      {
        if (const Parts wanted = WantOf(_story, _person); !wanted.IsEmpty())
        {
          AddText(Large(), std::format("{} wants {}.", NameOf(_person), TextOf(wanted)), {LEFT + 6, top}, QUEST_COLOR);
          top += LINE_HEIGHT;
        }
      });
    if (_story.lineCount == 0)
    {
      return;
    }
    const int speech = RaiderSpeech(_story);
    AddText(Small(), std::format("What the Raiders say.   Raider speech {}", speech), {HEARD_LEFT, NOTEBOOK_TOP + 4}, QUIET_TEXT_COLOR);
    top = NOTEBOOK_TOP + 14;
    for (std::size_t i = 0; i < _story.lineCount; ++i)
    {
      AddText(Large(), RaiderLine(i, speech), {HEARD_LEFT, top}, SCANNER_COLOR);
      top += LARGE_LINE_HEIGHT;
    }
  }

} // namespace Game
