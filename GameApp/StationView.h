#pragma once

#include "BattleMessages.h"
#include "FirstEvening.h"
#include "GameCanvas.h"
#include "GameTextures.h"
#include "HangarView.h"
#include "ScreenArea.h"
#include "Story.h"
#include "StoryTexts.h"
#include "WorkshopView.h"

#include <DirectXMath.h>

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

  /// The screen of the station: its rooms, the people, the words to ask about, and what Suri has written down. It says what the commander
  /// wants, and the server decides whether that happens. On the first evening everything appears when it can be used, and not before.
  class StationView : private GameCanvas
  {
  public:
    explicit StationView(const GameTextures& _textures);

    /// Call once per frame, also while the ship is outside. Then it does nothing.
    [[nodiscard]] StoryCommand Step(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel, bool _isClicked,
                                    bool _goesOnByKey = false);
    [[nodiscard]] std::span<const Neuron::Sprite> Build(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);

    /// Drawn in its place as long as it is open. It has to live until the last Build.
    void ShowHangar(const HangarView& _hangar) noexcept
    {
      m_hangar = &_hangar;
    }
    /// In the hangar, to choose what goes on the ship. Above the box as long as the hangar fills the screen, and later in its picture.
    [[nodiscard]] static Neuron::ScreenArea AreaOfFitting(const Story& _story) noexcept;
    /// On the first evening one picture fills the screen, with one person who talks. A click goes on, and there is nothing else to do.
    [[nodiscard]] static bool IsScene(const Story& _story) noexcept;
    /// What was brought home is shown first, and the next click opens the hangar.
    [[nodiscard]] bool IsHaulShown() const noexcept
    {
      return !m_haul.empty();
    }
    /// Whether the commander can choose what goes on the ship.
    [[nodiscard]] static bool CanFit(const Story& _story) noexcept;
    /// Whether the rooms, the people, the words and the notebook are there. They come with the caller.
    [[nodiscard]] static bool IsCrewShown(const Story& _story) noexcept;
    /// The last click was on it.
    [[nodiscard]] bool WantsFitting() const noexcept
    {
      return m_wantsFitting;
    }
    /// The last find that the click on WantsFitting was about. Nothing when it was the word in the hangar.
    [[nodiscard]] std::optional<FindKind> Brought() const noexcept
    {
      return m_brought;
    }

    [[nodiscard]] static Neuron::ScreenArea AreaOf(Room _room) noexcept;
    [[nodiscard]] static Neuron::ScreenArea AreaOf(Person _person) noexcept;
    /// On the list. Only what is known is there.
    [[nodiscard]] static Neuron::ScreenArea AreaOf(Word _word, const Story& _story) noexcept;
    /// In the picture of its room.
    [[nodiscard]] static Neuron::ScreenArea AreaOfThing(Word _thing) noexcept;
    /// Where Suri or Renn can be given the caller.
    [[nodiscard]] static Neuron::ScreenArea AreaToGive(Person _receiver) noexcept;
    /// Where whoever you talk to can be given the parts that they want.
    [[nodiscard]] static Neuron::ScreenArea AreaToPay() noexcept;

    [[nodiscard]] Room ShownRoom() const noexcept
    {
      return m_room;
    }
    /// What was said or seen last.
    [[nodiscard]] std::string_view Text() const noexcept
    {
      return m_scene.empty() ? std::string_view{} : m_scene.front().text;
    }
    /// Somebody has more to say. Until then every click only goes on.
    [[nodiscard]] bool HasMoreToSay() const noexcept
    {
      return m_scene.size() > 1;
    }

  private:
    [[nodiscard]] StoryCommand Click(const BattleSnapshot& _state, const DirectX::XMINT2& _pixel);
    void Say(std::optional<Person> _speaker, std::string_view _text);
    /// After what is being said now.
    void SayNext(std::span<const Spoken> _scene);
    [[nodiscard]] StoryCommand ClickInRoom(const Story& _story, const DirectX::XMINT2& _pixel);
    void AddTask(std::string_view _goal);
    void AddRooms(const DirectX::XMINT2& _mousePixel);
    void AddPeople(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddWords(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddStorage(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
    void AddRoomPicture(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddSpoken();
    void AddNotebook(const Story& _story);
    /// One page further in a scene of the first evening.
    [[nodiscard]] StoryCommand StepScene(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel, bool _isClicked,
                                         bool _goesOnByKey);
    /// After the first evening, and before there is a crew to ask: the hangar as large as the screen, with the same box.
    void BuildHangar(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
    void BuildScene(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
    /// Remembers what is in the hold, and what of it came home.
    void NoteHaul(const BattleSnapshot& _state);
    void AddHaul(const BattleSnapshot& _state);

    bool m_isInside = false;
    EveningPage m_page = EveningPage::Silence; // Of a scene on the first evening.
    float m_sinceSeconds = 0.0F;               // When the scene or the haul came on the screen.
    std::uint8_t m_visits = 0;                 // Of the hangar, in the frame before.
    std::vector<FindKind> m_carried;           // In the hold, in the frame before.
    std::vector<FindKind> m_haul;              // Was just brought home.
    bool m_isFirstHaul = false;
    std::optional<FindKind> m_brought;
    bool m_isFromStores = false; // The haul, or its last thing.
    StoryStep m_stepBefore = StoryStep::Arrive;
    Room m_room = Room::Hangar;
    std::optional<Person> m_person; // Who the commander talks to.
    std::vector<Spoken> m_scene;    // The first one is on the screen, and the rest follows with each click.
    const HangarView* m_hangar = nullptr;
    WorkshopView m_workshop;
    bool m_wantsFitting = false;
  };

} // namespace Game
