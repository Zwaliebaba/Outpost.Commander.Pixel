#include "pch.h"

#include "StationView.h"

#include "GameTexts.h"
#include "GameTextures.h"
#include "Controls.h"
#include "PartsTexts.h"
#include "StoryTexts.h"

#include <array>
#include <format>
#include <string>

using namespace Neuron;

namespace Game
{

  using DirectX::XMINT2;

  namespace
  {

    constexpr Tint BACKGROUND_COLOR{8, 9, 20, 255};
    constexpr Tint ROW_COLOR{30, 36, 62, 255};
    constexpr RowStyle ROWS{.fill = ROW_COLOR, .litFill = {44, 58, 98, 255}, .mark = QUEST_COLOR};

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
      constexpr std::uint32_t WITH_STILL = 5; // Behind the crates in the hangar.
      if (IsShut(_room))
      {
        return SHUT_DOOR;
      }
      return _room == Room::Hangar && _story.Knows(Word::Still) ? WITH_STILL : static_cast<std::uint32_t>(_room);
    }

    /// The lamps above the beds come on one by one, the furthest first. StationLights.wav has the same times.
    ScenePicture BedsAfter(float _seconds) noexcept
    {
      constexpr float FIRST_LAMP_SECONDS = 0.6F;
      constexpr float SECOND_LAMP_SECONDS = 1.2F;
      constexpr float THIRD_LAMP_SECONDS = 1.8F;
      if (_seconds < FIRST_LAMP_SECONDS)
      {
        return ScenePicture::BedsInRed;
      }
      if (_seconds < SECOND_LAMP_SECONDS)
      {
        return ScenePicture::BedsOneLamp;
      }
      return _seconds < THIRD_LAMP_SECONDS ? ScenePicture::BedsTwoLamps : ScenePicture::Beds;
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

  StationView::StationView(const GameTextures& _textures)
    : GameCanvas(_textures)
  {
  }

  ScreenArea StationView::AreaOfFitting(const Story& _story) noexcept
  {
    constexpr XMINT2 SIZE{150, 17};
    if (!IsCrewShown(_story))
    {
      return {{(SCREEN_WIDTH - SIZE.x) / 2, EVENING_BOX.topLeft.y - SIZE.y - 8}, SIZE};
    }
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

  ScreenArea StationView::AreaToGive(Person _receiver) noexcept
  {
    return {{RIGHT, GIVE_TOP + (_receiver == Person::Suri ? 0 : GIVE_HEIGHT + 2)}, {COLUMN_WIDTH, GIVE_HEIGHT}};
  }

  ScreenArea StationView::AreaToPay() noexcept
  {
    return {{RIGHT, PAY_TOP}, {COLUMN_WIDTH, GIVE_HEIGHT}};
  }

  bool StationView::IsScene(const Story& _story) noexcept
  {
    const StoryStep step = StepOf(_story);
    const bool isWreckNew = HasWreckAtHome(_story) && !_story.secondShip.isLookedAt;
    return step < StoryStep::Open || step == StoryStep::ReadList || step == StoryStep::SendCourier || isWreckNew;
  }

  bool StationView::CanFit(const Story& _story) noexcept
  {
    const StoryStep step = StepOf(_story);
    return step >= StoryStep::Open && !IsScene(_story) && step != StoryStep::GiveCaller;
  }

  bool StationView::IsCrewShown(const Story& _story) noexcept
  {
    return StepOf(_story) >= StoryStep::GiveCaller;
  }

  void StationView::Say(std::optional<Person> _speaker, std::string_view _text)
  {
    m_scene.assign({{_speaker, _text}});
  }

  void StationView::SayNext(std::span<const Spoken> _scene)
  {
    m_scene.insert(m_scene.end(), _scene.begin(), _scene.end());
  }

  StoryCommand StationView::Step(const BattleSnapshot& _state, const XMINT2& _mousePixel, bool _isClicked, bool _goesOnByKey)
  {
    NoteHaul(_state);
    const StoryCommand toShip = m_workshop.Step(_state, _mousePixel, _isClicked && m_isInside && !IsHaulShown());
    if (!_state.isDocked)
    {
      m_isInside = false;
      m_wantsFitting = false;
      return {};
    }
    if (IsScene(_state.story))
    {
      return StepScene(_state, _mousePixel, _isClicked, _goesOnByKey);
    }
    if (!m_isInside)
    {
      m_isInside = true;
      m_room = Room::Hangar;
      m_person.reset();
      m_scene.clear();
      if (WorkshopView::IsShown(_state.story))
      {
        return {}; // There Ines has something else to say.
      }
      if (IsHeatStoreAtHome(_state))
      {
        const Spoken putOn{.speaker = Person::Ines, .text = TextOf(TextId::CourierPutOn)};
        SayNext(std::span(&putOn, 1));
        return {};
      }
      SayNext(SceneOf(StepOf(_state.story)));
      if (!IsCrewShown(_state.story) && HasOnlyStored(_state) && !IsHaulShown())
      {
        SayNext(UnloadedScene());
      }
      return {};
    }
    if (IsHaulShown())
    {
      m_wantsFitting = _isClicked;
      if (_isClicked)
      {
        m_brought = m_haul.back();
        m_haul.clear();
      }
      return {};
    }
    if (_isClicked && HasMoreToSay())
    {
      m_wantsFitting = false;
      m_scene.erase(m_scene.begin());
      m_person = IsCrewShown(_state.story) ? m_scene.front().speaker : std::nullopt; // The list of the crew shows who that is.
      return {};
    }
    m_brought = IsHeatStoreAtHome(_state) ? std::optional{FindKind::HeatStore} : std::nullopt; // The hangar opens with it.
    m_wantsFitting = _isClicked && m_room == Room::Hangar && CanFit(_state.story) && AreaOfFitting(_state.story).Contains(_mousePixel);
    if (WorkshopView::IsShown(_state.story))
    {
      return toShip;
    }
    return _isClicked && !m_wantsFitting ? Click(_state, _mousePixel) : StoryCommand{};
  }

  StoryCommand StationView::StepScene(const BattleSnapshot& _state, const XMINT2& _mousePixel, bool _isClicked, bool _goesOnByKey)
  {
    if (!m_isInside)
    {
      m_isInside = true;
      m_page = FirstPageOf(_state.story);
      m_sinceSeconds = _state.elapsedSeconds;
      return {};
    }
    switch (m_page)
    {
    case EveningPage::Silence:
    {
      constexpr float SILENCE_SECONDS = 4.0F; // With the lamps that come on.
      const bool isOver = _state.elapsedSeconds - m_sinceSeconds > SILENCE_SECONDS;
      m_page = isOver || _isClicked || _goesOnByKey ? EveningPage::Look : m_page;
      return {};
    }
    case EveningPage::Look:
    {
      const bool isChosen = _goesOnByKey || (_isClicked && AreaToRead(_state.story).Contains(_mousePixel));
      if (StepOf(_state.story) >= StoryStep::SendCourier) // There is nothing to read about a ship.
      {
        return {.action = isChosen ? StoryAction::GoOn : StoryAction::None, .person = {}, .word = {}};
      }
      m_page = isChosen ? EveningPage::Read : m_page;
      return {};
    }
    case EveningPage::Read:
      m_page = _goesOnByKey || _isClicked ? EveningPage::Talk : m_page;
      return {};
    default:
      return {.action = _goesOnByKey || _isClicked ? StoryAction::GoOn : StoryAction::None, .person = {}, .word = {}};
    }
  }

  void StationView::NoteHaul(const BattleSnapshot& _state)
  {
    const bool hasUnloaded = _state.hangarVisits != m_visits && _state.hangarVisits != 0; // Zero is another game that has just begun.
    m_visits = _state.hangarVisits;
    const StoryStep step = StepOf(_state.story);
    if (hasUnloaded && _state.isDocked && step >= StoryStep::Open && step != StoryStep::GiveCaller) // The story comes first.
    {
      m_haul = m_carried;
      if (m_isFromStores) // The story may come one message before the find.
      {
        m_haul.push_back(FindKind::HeatStore);
      }
      m_sinceSeconds = _state.elapsedSeconds;
      const auto isHome = [](const Find& _find) { return _find.state == FindState::Stored || _find.state == FindState::Fitted; };
      m_isFirstHaul = std::ranges::count_if(_state.finds, isHome) <= static_cast<std::ptrdiff_t>(m_haul.size());
    }
    if (_state.isDocked && step == StoryStep::FindCourier && m_stepBefore == StoryStep::ReadList)
    {
      // The one box that the Raiders left. It comes after what was in the hold.
      m_haul.push_back(FindKind::HeatStore);
      m_isFromStores = true;
      m_isInside = false;
      m_sinceSeconds = _state.elapsedSeconds;
    }
    m_stepBefore = step;
    if (!_state.isDocked)
    {
      m_haul.clear();
      m_isFromStores = false;
    }
    m_carried.clear();
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      if (_state.finds[i].state == FindState::Carried)
      {
        m_carried.push_back(static_cast<FindKind>(i));
      }
    }
  }

  void StationView::AddHaul(const BattleSnapshot& _state)
  {
    constexpr std::int32_t WIDTH = 300;
    constexpr std::int32_t LEFT_EDGE = (SCREEN_WIDTH - WIDTH) / 2;
    constexpr std::int32_t TOP = 50;
    constexpr std::int32_t LINE_HEIGHT = 34;
    constexpr std::int32_t MARGIN = 14;
    constexpr std::int32_t ICON_SCALE = 2;
    constexpr std::int32_t BESIDE_ICON = 42;
    constexpr Tint FILL{18, 22, 42, 245};
    constexpr std::int32_t BAR_WIDTH = WIDTH - 2 * MARGIN;
    constexpr float STEP_SECONDS = 0.45F; // Between one thing and the next.
    const auto count = static_cast<std::int32_t>(m_haul.size());
    const float seconds = _state.elapsedSeconds - m_sinceSeconds;
    AddPicture(TextureId::FirstEvening, static_cast<std::uint32_t>(ScenePicture::Hangar), {0, 0});
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, {8, 9, 20, 90});
    const bool hadHold = !m_isFromStores || count > 1;
    const ScreenArea panel{{LEFT_EDGE, TOP}, {WIDTH, (hadHold ? 78 : 44) + count * LINE_HEIGHT}};
    AddPanel(*this, panel, {.fill = FILL, .frame = QUEST_COLOR});
    const std::string title = m_isFromStores ? std::string(TextOf(TextId::HaulFromStores))
                              : count == 1   ? std::string(TextOf(TextId::HaulTitleOne))
                                             : FillText(TextOf(TextId::HaulTitleMany), {{"count", std::to_string(count)}});
    AddTextCentered(Large(), title, TOP + 10, QUEST_COLOR);
    std::int32_t y = TOP + 26;
    for (std::int32_t i = 0; i < count; ++i)
    {
      if (seconds > STEP_SECONDS * static_cast<float>(i + 1))
      {
        const FindKind kind = m_haul[static_cast<std::size_t>(i)];
        AddPart(TextureId::MvpUi, 0, FIND_ICONS[static_cast<std::size_t>(kind)], {LEFT_EDGE + MARGIN, y}, ICON_SCALE);
        AddText(Large(), TextOf(kind).name, {LEFT_EDGE + MARGIN + BESIDE_ICON, y + 7}, TEXT_COLOR);
        AddText(Small(), TextOf(kind).gain, {LEFT_EDGE + MARGIN + BESIDE_ICON, y + 20}, HULL_COLOR);
      }
      y += LINE_HEIGHT;
    }
    // Then the shield comes back, from what the load had left of it.
    const float filling = std::clamp((seconds - STEP_SECONDS * static_cast<float>(count + 1)) / 0.8F, 0.0F, 1.0F);
    const float before = ShieldLeft(count - (m_isFromStores ? 1 : 0)); // That one was never in the hold.
    AddText(Small(), TextOf(TextId::HaulSafe), {LEFT_EDGE + MARGIN, y + 2}, QUIET_TEXT_COLOR);
    if (hadHold)
    {
      AddBar({LEFT_EDGE + MARGIN, y + 14}, BAR_WIDTH, 5, EMPTY_BAR_COLOR);
      AddBar({LEFT_EDGE + MARGIN, y + 14}, static_cast<std::int32_t>((before + (1.0F - before) * filling) * static_cast<float>(BAR_WIDTH)),
             5, SHIELD_COLOR);
      if (filling >= 1.0F)
      {
        AddText(Large(), TextOf(TextId::HaulShield), {LEFT_EDGE + MARGIN, y + 25}, SHIELD_COLOR);
      }
    }
    AddEveningBox(*this, {.speaker = NameOf(Person::Ines),
                          .face = Person::Ines,
                          .line = std::string(TextOf(m_isFromStores  ? TextId::HaulOneLeft
                                                     : m_isFirstHaul ? TextId::HaulFirst
                                                                     : TextId::HaulAgain)),
                          .action = TextOf(TextId::HaulGoOn)});
  }

  void StationView::BuildScene(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    const EveningPage page = m_isInside ? m_page : FirstPageOf(_state.story);
    const float seconds = m_isInside ? _state.elapsedSeconds - m_sinceSeconds : 0.0F;
    const ScenePicture beds = page == EveningPage::Silence ? BedsAfter(seconds) : ScenePicture::Beds;
    const StoryStep step = StepOf(_state.story);
    const ScenePicture withPaper = step == StoryStep::ReadList ? ScenePicture::Stores : ScenePicture::HaldensRoom;
    const ScenePicture other = step >= StoryStep::SendCourier ? ScenePicture::Hangar : withPaper;
    AddPicture(TextureId::FirstEvening, static_cast<std::uint32_t>(step == StoryStep::SeeBeds ? beds : other), {0, 0});
    if (step == StoryStep::SendCourier)
    {
      constexpr std::int32_t SCALE = 4;
      constexpr std::uint32_t TO_THE_RIGHT = 0; // And a little towards us, as the floor lies.
      const XMINT2& size = PictureSize(TextureId::Courier);
      const XMINT2 middle = AreaToRead(_state.story).Middle();
      AddPart(TextureId::Courier, ShipAnimationSlice(TO_THE_RIGHT, _state.elapsedSeconds, false), {0, 0, size.x, size.y},
              {middle.x - size.x * SCALE / 2, middle.y - size.y * SCALE / 2}, SCALE);
    }
    if (step == StoryStep::FindForty)
    {
      constexpr std::int32_t SCALE = 3;
      constexpr Tint WRECK_TINT{150, 150, 168, 255};
      const XMINT2& size = PictureSize(TextureId::RamWreck);
      const XMINT2 middle = AreaToRead(_state.story).Middle();
      AddPart(TextureId::RamWreck, WreckAnimationSlice(TextureId::RamWreck, 0, _state.elapsedSeconds), {0, 0, size.x, size.y},
              {middle.x - size.x * SCALE / 2, middle.y - size.y * SCALE / 2}, SCALE, WRECK_TINT);
    }
    if (page == EveningPage::Look)
    {
      constexpr std::int32_t ROOM = 6;
      const ScreenArea area = AreaToRead(_state.story);
      const bool isLit = area.Contains(_mousePixel) || std::fmod(_state.elapsedSeconds, 1.0F) < 0.6F;
      AddCorners(area.Middle(), {area.size.x / 2 + ROOM, area.size.y / 2 + ROOM}, isLit ? QUEST_COLOR : QUIET_TEXT_COLOR);
    }
    const bool isTalkedAbout = page == EveningPage::Talk && step == StoryStep::ReadList;
    if (page == EveningPage::Read || isTalkedAbout)
    {
      AddPaper(*this, _state.story, isTalkedAbout);
    }
    if (const std::optional<EveningText> text = EveningInside(_state.story, page); text.has_value())
    {
      AddEveningBox(*this, *text);
    }
  }

  void StationView::BuildHangar(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    if (WorkshopView::IsShown(_state.story))
    {
      const ScreenArea fitting = AreaOfFitting(_state.story);
      m_workshop.Draw(*this, _state, _mousePixel);
      AddButton(*this,
                {.area = fitting, .text = TextOf(TextId::StationFit), .tint = QUEST_COLOR, .isBelowMouse = fitting.Contains(_mousePixel)},
                ROWS);
      return;
    }
    AddPicture(TextureId::FirstEvening, static_cast<std::uint32_t>(ScenePicture::Hangar), {0, 0});
    const std::optional<Person> speaker = m_scene.empty() ? std::nullopt : m_scene.front().speaker;
    if (!HasMoreToSay())
    {
      AddTask(StationGoal(_state));
      if (CanFit(_state.story))
      {
        const ScreenArea area = AreaOfFitting(_state.story);
        AddButton(
          *this, {.area = area, .text = TextOf(TextId::StationFit), .tint = QUEST_COLOR, .isBelowMouse = area.Contains(_mousePixel)}, ROWS);
      }
    }
    AddEveningBox(*this, {.speaker = speaker.has_value() ? NameOf(*speaker) : std::string_view{},
                          .face = speaker,
                          .line = std::string(Text()),
                          .action = TextOf(HasMoreToSay()              ? TextId::StationGoOn
                                           : IsHeatStoreAtHome(_state) ? TextId::TaskFitHeatStore
                                                                       : TextId::StationLeave)});
  }

  StoryCommand StationView::Click(const BattleSnapshot& _state, const XMINT2& _pixel)
  {
    const Story& story = _state.story;
    StoryCommand command;
    ForEachRoom(
      [&](Room _room)
      {
        if (IsCrewShown(story) && AreaOf(_room).Contains(_pixel))
        {
          m_room = _room;
          m_person.reset();
          Say({}, SightOf(_room, story));
        }
      });
    ForEachPerson(
      [&](Person _person)
      {
        if (IsCrewShown(story) && AreaOf(_person).Contains(_pixel))
        {
          m_person = _person;
          Say(_person, GreetingOf(_person));
        }
      });
    ForEachWord(WORD_COUNT,
                [&](Word _word)
                {
                  if (!IsCrewShown(story) || !story.Knows(_word) || !AreaOf(_word, story).Contains(_pixel))
                  {
                    return;
                  }
                  if (!m_person.has_value())
                  {
                    Say({}, TextOf(TextId::StationWhomToAsk));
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
        if (HasOnlyStored(_state))
        {
          SayNext(UnloadedScene());
        }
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
    ForEachWord(THING_COUNT,
                [&](Word _thing)
                {
                  if (!IsCrewShown(_story) || RoomOf(_thing) != m_room || !AreaOfThing(_thing).Contains(_pixel))
                  {
                    return;
                  }
                  command = {.action = StoryAction::Look, .person = {}, .word = _thing};
                  m_scene.clear();
                  SayNext(ClueOf(_thing));
                  m_person = m_scene.front().speaker; // Whoever has just said it can be asked about it.
                });
    return command;
  }

  std::span<const Sprite> StationView::Build(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    Clear();
    if (m_hangar != nullptr && m_hangar->IsOpen())
    {
      m_hangar->Draw(*this, _state);
      AddArrow(_mousePixel, TEXT_COLOR);
      return Sprites();
    }
    if (IsScene(_state.story))
    {
      BuildScene(_state, _mousePixel);
      AddArrow(_mousePixel, TEXT_COLOR);
      return Sprites();
    }
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, BACKGROUND_COLOR);
    if (IsHaulShown())
    {
      AddHaul(_state);
      AddArrow(_mousePixel, TEXT_COLOR);
      return Sprites();
    }
    if (!IsCrewShown(_state.story))
    {
      BuildHangar(_state, _mousePixel);
      AddArrow(_mousePixel, TEXT_COLOR);
      return Sprites();
    }
    AddText(Large(), TextOf(TextId::StationTitle), {LEFT, 7}, QUIET_TEXT_COLOR);
    if (!HasMoreToSay()) // What comes next waits until everybody has spoken, and so does the next question.
    {
      AddTask(StationGoal(_state));
    }
    AddTextRight(Small(), TextOf(TextId::StationLeave), {SCREEN_WIDTH - LEFT, 8}, QUIET_TEXT_COLOR);
    AddRooms(_mousePixel);
    AddPeople(_state.story, _mousePixel);
    AddWords(_state.story, _mousePixel);
    if (StepOf(_state.story) == StoryStep::WithCaller)
    {
      AddStorage(_state, _mousePixel);
    }
    AddRoomPicture(_state.story, _mousePixel);
    AddSpoken();
    AddNotebook(_state.story);
    AddArrow(_mousePixel, TEXT_COLOR);
    return Sprites();
  }

  void StationView::AddTask(std::string_view _goal)
  {
    // Right above the picture, in a frame, because it is the first thing to read.
    constexpr ScreenArea AREA{{PICTURE.x, 2}, {PICTURE_SIZE.x, 18}};
    const std::string_view label = TextOf(TextId::StationYourTask);
    AddPanel(*this, AREA, {.fill = ROWS.litFill, .frame = QUEST_COLOR});
    AddText(Small(), label, {AREA.topLeft.x + 6, AREA.topLeft.y + 6}, TEXT_COLOR);
    AddText(Large(), _goal, {AREA.topLeft.x + 14 + TextWidth(Small(), label), AREA.topLeft.y + 5}, QUEST_COLOR);
  }

  void StationView::AddRooms(const XMINT2& _mousePixel)
  {
    AddText(Small(), TextOf(TextId::StationRooms), {LEFT, LISTS_TOP - 10}, QUIET_TEXT_COLOR);
    ForEachRoom(
      [&](Room _room)
      {
        const ScreenArea area = AreaOf(_room);
        const bool isOpen = !IsShut(_room);
        AddRow(*this, Large(),
               {.area = area,
                .text = NameOf(_room),
                .tint = isOpen ? TEXT_COLOR : QUIET_TEXT_COLOR,
                .note = isOpen ? std::string_view{} : WhyShut(_room),
                .noteTint = QUIET_TEXT_COLOR,
                .isBelowMouse = area.Contains(_mousePixel),
                .isChosen = m_room == _room},
               ROWS);
      });
  }

  void StationView::AddPeople(const Story& _story, const XMINT2& _mousePixel)
  {
    AddText(Small(), TextOf(TextId::StationCrew), {LEFT, PEOPLE_TOP - 10}, QUIET_TEXT_COLOR);
    ForEachPerson(
      [&](Person _person)
      {
        const ScreenArea area = AreaOf(_person);
        AddRow(*this, Large(),
               {.area = area,
                .text = NameOf(_person),
                .tint = TEXT_COLOR,
                .note = WorkOf(_person),
                .noteTint = QUIET_TEXT_COLOR,
                .isBelowMouse = area.Contains(_mousePixel),
                .isChosen = m_person == _person,
                .noteInset = 12},
               ROWS);
        if ((_story.words & ~static_cast<unsigned>(_story.asked[static_cast<std::size_t>(_person)])) != 0)
        {
          AddBar({area.Right() - 7, area.topLeft.y + 6}, 3, 3, QUEST_COLOR); // There is still something to ask.
        }
      });
  }

  void StationView::AddWords(const Story& _story, const XMINT2& _mousePixel)
  {
    AddText(Small(),
            m_person.has_value() ? FillText(TextOf(TextId::StationAskAbout), {{"person", std::string(NameOf(*m_person))}})
                                 : std::string(TextOf(TextId::StationCanAsk)),
            {RIGHT, LISTS_TOP - 10}, QUIET_TEXT_COLOR);
    if (_story.words == 0)
    {
      AddText(Small(), TextOf(TextId::StationNoWords), {RIGHT, LISTS_TOP + 4}, QUIET_TEXT_COLOR);
    }
    ForEachWord(WORD_COUNT,
                [&](Word _word)
                {
                  if (_story.Knows(_word))
                  {
                    const ScreenArea area = AreaOf(_word, _story);
                    const bool isAsked = m_person.has_value() && _story.HasAsked(*m_person, _word);
                    AddRow(*this, Large(),
                           {.area = area,
                            .text = NameOf(_word),
                            .tint = isAsked ? QUIET_TEXT_COLOR : TEXT_COLOR,
                            .isBelowMouse = area.Contains(_mousePixel)},
                           ROWS);
                  }
                });
    if (StepOf(_story) != StoryStep::GiveCaller || HasMoreToSay())
    {
      return;
    }
    AddText(Small(), TextOf(TextId::StationOneCaller), {RIGHT, GIVE_TOP - 10}, QUEST_COLOR);
    for (const Person receiver : RECEIVERS)
    {
      const ScreenArea area = AreaToGive(receiver);
      AddButton(*this,
                {.area = area,
                 .text = FillText(TextOf(TextId::StationGiveTo), {{"person", std::string(NameOf(receiver))}}),
                 .tint = QUEST_COLOR,
                 .note = receiver == Person::Suri ? TextOf(TextId::StationToSuri) : TextOf(TextId::StationToRenn),
                 .noteTint = TEXT_COLOR,
                 .isBelowMouse = area.Contains(_mousePixel)},
                ROWS);
    }
  }

  void StationView::AddStorage(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    constexpr std::int32_t STORAGE_TOP = 208;
    if (!_state.storedParts.IsEmpty())
    {
      AddText(Small(), TextOf(TextId::StationInStorage), {LEFT, STORAGE_TOP}, QUIET_TEXT_COLOR);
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
    AddButton(
      *this,
      {.area = area,
       .text = FillText(TextOf(isEnough ? TextId::StationGiveTo : TextId::StationNotEnough), {{"person", std::string(NameOf(person))}}),
       .tint = isEnough ? QUEST_COLOR : QUIET_TEXT_COLOR,
       .note = TextOf(wanted),
       .noteTint = isEnough ? TEXT_COLOR : QUIET_TEXT_COLOR,
       .isBelowMouse = isEnough && area.Contains(_mousePixel)},
      ROWS);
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
                  if (HasMoreToSay() || !IsCrewShown(_story) || RoomOf(_thing) != m_room || (_story.Knows(_thing) && !isBelowMouse))
                  {
                    return;
                  }
                  AddCorners(area.Middle(), {area.size.x / 2, area.size.y / 2}, isBelowMouse ? QUEST_COLOR : TEXT_COLOR);
                });
    if (m_room == Room::Hangar && CanFit(_story) && !HasMoreToSay())
    {
      const ScreenArea area = AreaOfFitting(_story);
      AddButton(*this, {.area = area, .text = TextOf(TextId::StationFit), .tint = QUEST_COLOR, .isBelowMouse = area.Contains(_mousePixel)},
                ROWS);
    }
  }

  void StationView::AddSpoken()
  {
    constexpr std::int32_t HEIGHT = 56;
    constexpr std::int32_t MARGIN = 6;
    AddPanel(*this, {{PICTURE.x, SPOKEN_TOP}, {PICTURE_SIZE.x, HEIGHT}}, {.fill = ROW_COLOR});
    std::int32_t left = PICTURE.x + MARGIN;
    const std::optional<Person> speaker = m_scene.empty() ? std::nullopt : m_scene.front().speaker;
    if (HasMoreToSay())
    {
      AddTextRight(Small(), TextOf(TextId::StationGoOn), {PICTURE.x + PICTURE_SIZE.x - MARGIN, SPOKEN_TOP + HEIGHT - 9}, QUEST_COLOR);
    }
    if (speaker.has_value())
    {
      AddPart(TextureId::CrewPortraits, 0, {static_cast<std::int32_t>(*speaker) * PORTRAIT_PIXELS, 0, PORTRAIT_PIXELS, PORTRAIT_PIXELS},
              {left, SPOKEN_TOP + 4});
      left += PORTRAIT_PIXELS + MARGIN;
    }
    AddWrappedText(
      *this, Large(), Text(),
      {.topLeft = {left, SPOKEN_TOP + 5}, .widthPixels = PICTURE.x + PICTURE_SIZE.x - MARGIN - left, .lineHeightPixels = LARGE_LINE_HEIGHT},
      TEXT_COLOR);
  }

  void StationView::AddNotebook(const Story& _story)
  {
    constexpr std::int32_t LINE_HEIGHT = 10; // Low enough for all seven.
    constexpr std::int32_t HEARD_LEFT = 320;
    AddPanel(*this, {{LEFT, NOTEBOOK_TOP}, {SCREEN_WIDTH - 2 * LEFT, SCREEN_HEIGHT - NOTEBOOK_TOP - 6}}, {.fill = PANEL_COLOR});
    constexpr std::int32_t NOTES_LEFT = LEFT + 84;
    if (!HasMoreToSay())
    {
      AddText(Small(), TextOf(TextId::StationWantToKnow), {LEFT + 6, NOTEBOOK_TOP + 4}, QUIET_TEXT_COLOR);
      AddText(Large(), QuestionOf(_story), {NOTES_LEFT, NOTEBOOK_TOP + 3}, QUEST_COLOR);
    }
    if (_story.words != 0)
    {
      AddText(Small(), TextOf(TextId::StationKnow), {LEFT + 6, NOTEBOOK_TOP + 15}, QUIET_TEXT_COLOR);
    }
    std::int32_t top = NOTEBOOK_TOP + 14;
    ForEachWord(WORD_COUNT,
                [&](Word _word)
                {
                  if (_story.Knows(_word) && !NoteOf(_word).empty())
                  {
                    AddText(Large(), NoteOf(_word), {NOTES_LEFT, top}, TEXT_COLOR);
                    top += LINE_HEIGHT;
                  }
                });
    ForEachPerson(
      [&](Person _person)
      {
        if (const Parts wanted = WantOf(_story, _person); !wanted.IsEmpty())
        {
          AddText(Large(), FillText(TextOf(TextId::StationWants), {{"person", std::string(NameOf(_person))}, {"parts", TextOf(wanted)}}),
                  {NOTES_LEFT, top}, QUEST_COLOR);
          top += LINE_HEIGHT;
        }
      });
    if (_story.lineCount == 0)
    {
      return;
    }
    const int speech = RaiderSpeech(_story);
    AddText(Small(), FillText(TextOf(TextId::StationHeard), {{"points", std::to_string(speech)}}), {HEARD_LEFT, NOTEBOOK_TOP + 4},
            QUIET_TEXT_COLOR);
    top = NOTEBOOK_TOP + 14;
    for (std::size_t i = 0; i < _story.lineCount; ++i)
    {
      AddText(Large(), RaiderLine(i, speech), {HEARD_LEFT, top}, SCANNER_COLOR);
      top += LARGE_LINE_HEIGHT;
    }
  }

} // namespace Game
