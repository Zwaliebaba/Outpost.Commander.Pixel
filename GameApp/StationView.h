#pragma once

#include "BattleMessages.h"
#include "Canvas.h"
#include "GameTextures.h"
#include "HangarView.h"
#include "Story.h"
#include "StoryTexts.h"

#include <DirectXMath.h>

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Game
{

  /// A rectangle of the screen that can be clicked.
  struct ScreenArea
  {
    DirectX::XMINT2 topLeft{};
    DirectX::XMINT2 size{};

    [[nodiscard]] bool Contains(const DirectX::XMINT2& _pixel) const noexcept;
    [[nodiscard]] DirectX::XMINT2 Middle() const noexcept;
  };

  /// The screen of the station: its rooms, the people, the words to ask about, and what Suri has written down. It says what the commander
  /// wants, and the server decides whether that happens. On the first evening everything appears when it can be used, and not before.
  class StationView : private Canvas
  {
  public:
    explicit StationView(const GameTextures& _textures);

    /// Call once per frame, also while the ship is outside. Then it does nothing.
    [[nodiscard]] StoryCommand Step(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel, bool _isClicked);
    [[nodiscard]] std::span<const Neuron::Sprite> Build(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);

    /// Drawn in its place as long as it is open. It has to live until the last Build.
    void ShowHangar(const HangarView& _hangar) noexcept
    {
      m_hangar = &_hangar;
    }
    /// In the hangar, to choose what goes on the ship.
    [[nodiscard]] static ScreenArea AreaOfFitting() noexcept;
    /// Whether the commander can choose what goes on the ship. On the first evening only after the lamps are on and everybody looked around.
    [[nodiscard]] static bool CanFit(const Story& _story) noexcept;
    /// Whether the room, or the people and the words, are on the screen now.
    [[nodiscard]] static bool IsShown(Room _room, const Story& _story) noexcept;
    [[nodiscard]] static bool AreCrewShown(const Story& _story) noexcept;
    /// The last click was on it.
    [[nodiscard]] bool WantsFitting() const noexcept
    {
      return m_wantsFitting;
    }

    [[nodiscard]] static ScreenArea AreaOf(Room _room) noexcept;
    [[nodiscard]] static ScreenArea AreaOf(Person _person) noexcept;
    /// On the list. Only what is known is there.
    [[nodiscard]] static ScreenArea AreaOf(Word _word, const Story& _story) noexcept;
    /// In the picture of its room.
    [[nodiscard]] static ScreenArea AreaOfThing(Word _thing) noexcept;
    /// The switchboard in the picture of the hangar, where the breaker goes.
    [[nodiscard]] static ScreenArea AreaOfSwitchboard() noexcept;
    /// Where Suri or Renn can be given the caller.
    [[nodiscard]] static ScreenArea AreaToGive(Person _receiver) noexcept;
    /// Where whoever you talk to can be given the parts that they want.
    [[nodiscard]] static ScreenArea AreaToPay() noexcept;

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
    void AddRow(const ScreenArea& _area, bool _isBelowMouse, bool _isChosen);
    void AddRooms(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddPeople(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddWords(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddStorage(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
    void AddRoomPicture(const Story& _story, const DirectX::XMINT2& _mousePixel);
    void AddSpoken();
    void AddNotebook(const Story& _story);

    bool m_isInside = false;
    Room m_room = Room::Hangar;
    std::optional<Person> m_person; // Who the commander talks to.
    std::vector<Spoken> m_scene;    // The first one is on the screen, and the rest follows with each click.
    const HangarView* m_hangar = nullptr;
    bool m_wantsFitting = false;
  };

} // namespace Game
