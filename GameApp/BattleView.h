#pragma once

#include "BattleMessages.h"
#include "GameCanvas.h"
#include "GameTextures.h"
#include "GameTexts.h"
#include "GrowthLines.h"
#include "Light.h"
#include "RockField.h"
#include "ScreenArea.h"
#include "Selection.h"
#include "Sprite.h"
#include "Starfield.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Game
{

  /// Turns what the server last told into the list of sprites of one frame.
  class BattleView : private GameCanvas
  {
  public:
    explicit BattleView(const GameTextures& _textures);

    /// Moves the camera. Call once per frame, before Build.
    void Follow(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel, float _frameSeconds);
    [[nodiscard]] std::span<const Neuron::Sprite> Build(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
    /// Black, with nothing but the notes: for as long as there is no state to draw.
    [[nodiscard]] std::span<const Neuron::Sprite> BuildBlank();
    /// Native-scale in-game art inspection, including textures whose gameplay is still being built.
    [[nodiscard]] std::span<const Neuron::Sprite> BuildArtPreview(TextureId _texture, std::uint32_t _slice, bool _lightsOn,
                                                                  float _animationSeconds = 0.0F);
    [[nodiscard]] std::span<const Neuron::Sprite> BuildArtLineup(bool _lightsOn);
    /// What shines on the ships and rocks of the frame that Build made last.
    [[nodiscard]] std::span<const Neuron::Light> Lights() const noexcept
    {
      return m_lights;
    }
    /// Lines about the connection, in the upper right corner.
    void SetNotes(std::vector<std::string> _notes) noexcept;
    /// For who has switched off the animation effects of Windows: no shaking, no wide flashes, and a camera that only follows the ship.
    void SetLessMotion(bool _isLess) noexcept;
    /// Whether the attack is on, whether the mouse turns the ship, and what is selected. Call before Follow.
    void SetHelm(bool _isAttacking, bool _isSteering, const Selection& _selection) noexcept;
    /// What the crew has learned, over everything else. The fight goes on behind it.
    void ShowSkills(bool _isShown) noexcept
    {
      m_showsSkills = _isShown;
    }
    /// What is in the locker, what is at home, and who wants something of it. The fight goes on beside it.
    void ShowLocker(bool _isShown) noexcept
    {
      m_showsLocker = _isShown;
    }
    /// The commander has opened the universe map since the game began.
    void NoteMap(bool _hasSeen) noexcept
    {
      m_hasSeenMap = _hasSeen;
    }
    /// The commander has put the letter from the courier away.
    void NoteLetter(bool _hasRead) noexcept
    {
      m_hasReadLetter = _hasRead;
    }
    /// All keys at once. They are also on the screen before a round, except on the first evening.
    void ShowKeys(bool _isShown, bool _hasTestKeys = false) noexcept
    {
      m_showsKeys = _isShown;
      m_hasTestKeys = _hasTestKeys;
    }
    /// Somebody wants to attack, and no Raider is known. That needs an answer too.
    void SayNobodyIsThere() noexcept;
    /// What a click on this pixel means: the place below it, or the place that an arrow at the edge points to. Call after Build.
    [[nodiscard]] DirectX::XMFLOAT2 PlaceClicked(const DirectX::XMINT2& _scenePixel) const noexcept;
    /// The place in the sector of the ship below a pixel of the scene. Call after Follow.
    [[nodiscard]] DirectX::XMFLOAT2 WorldBelow(const DirectX::XMINT2& _scenePixel) const noexcept;

  private:
    /// What the lamps at the dock say, on the hangar and around the dock alike.
    struct DockSignal
    {
      bool isNear = false;
      bool isGuiding = false; // Towards home.
      bool hasCargo = false;
      float loopFraction = 0.0F;
      float redFraction = 0.0F;  // How many of them the generator lights.
      float warmFraction = 0.0F; // How many of them the breaker has given back.
    };
    /// The keys that the commander has met, on the action bar.
    void AddKnownAbilities(const BattleSnapshot& _state);
    /// What is under the pointer in the action bar, when it is shown.
    [[nodiscard]] std::optional<Ability> HoveredAbility(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel) const noexcept;
    /// One line about the hovered ability, above the action bar.
    void AddAbilityDetail(const BattleSnapshot& _state, Ability _ability, std::int32_t _bottom);
    /// A Raider that blows up: a ring of fire that grows, and pieces that fly on for a while.
    void EaseLead(DirectX::FXMVECTOR _wanted, float _frameSeconds);
    void ShakePicture(const BattleSnapshot& _state);
    void AddWreckage();
    enum class LocalPrompt : std::uint8_t
    {
      Attack,
      Work,
      Listening
    };
    struct FlightHints
    {
      LocalPrompt prompt = LocalPrompt::Attack;
      bool showsBar = false;
      bool showsFind = false;
      bool isFindCompact = false;
      std::optional<Ability> hoveredAbility;
      std::int32_t findBottom = 0;
      std::int32_t abilityBottom = 0;
      std::int32_t listeningBottom = 0;
    };
    struct CrewRibbon
    {
      Neuron::ScreenArea area;
      std::vector<std::string_view> lines;
      Neuron::Tint tint = TEXT_COLOR;
      bool hasNewKey = false;
      bool hasHeardLine = false;
    };
    /// Chooses the local action and what can be explained without giving a second order.
    [[nodiscard]] FlightHints HintsOf(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel) const;
    [[nodiscard]] FlightHints EveningHintsOf(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel) const;
    void PositionDetails(const BattleSnapshot& _state, FlightHints& _hints, std::int32_t _preferredBottom) const noexcept;
    /// What leads by the hand on the first evening: the box, one arrow, and one key.
    void AddEvening(const BattleSnapshot& _state, const FlightHints& _hints);
    /// Keeps a panel clear of the ship, its bars and its action prompt.
    [[nodiscard]] std::int32_t DetailBottom(const BattleSnapshot& _state, std::int32_t _preferredBottom,
                                            std::int32_t _height) const noexcept;
    [[nodiscard]] CrewRibbon CrewOf(const BattleSnapshot& _state, const FlightHints& _hints) const;
    void ReserveInterface(const BattleSnapshot& _state, const CrewRibbon& _crew);
    void ReserveDetails(const FlightHints& _hints);
    /// Everything that tells and explains after that.
    void AddInterface(const BattleSnapshot& _state, const FlightHints& _hints, const CrewRibbon& _crew);
    [[nodiscard]] DirectX::XMINT2 OnScreen(const DirectX::XMFLOAT2& _world) const noexcept;
    void AddBackground(float _dustFraction = 0.0F); // How much of the stars is hidden.
    void AddGrid(const DirectX::XMFLOAT2& _around);
    void AddObjects(const BattleSnapshot& _state);
    /// What a Raider that prepares its attack shows on its own hull.
    void AddCharges(const BattleSnapshot& _state);
    void AddRadarDish(const DirectX::XMINT2& _outpostCenter, std::uint32_t _slice);
    /// Where attacks are about to be.
    void AddMarks(const BattleSnapshot& _state);
    void AddQuad(const std::array<DirectX::XMINT2, 4>& _corners, Neuron::Tint _fill, Neuron::Tint _edge);
    void AddShots(const BattleSnapshot& _state);
    void AddLights(const BattleSnapshot& _state);
    void AddLight(const DirectX::XMFLOAT2& _place, float _reachPixels, float _strength, Neuron::Tint _color);
    void AddWaysToChoose(const BattleSnapshot& _state);
    /// The name of the ice, and the cable while it cuts.
    void AddIceCut(const BattleSnapshot& _state);
    /// What the Ram still needs, at the upper left.
    void AddRepairList(const BattleSnapshot& _state);
    void AddHoard(const BattleSnapshot& _state);
    /// From the ship to the courier. It hangs a little, because it is heavy.
    [[nodiscard]] bool FetchesHeatStore(const BattleSnapshot& _state) const noexcept;
    void AddSeenRing(const BattleSnapshot& _state);
    void AddCable(const BattleSnapshot& _state);
    /// What can be seen of each of the three wrecks, as soon as the commander has looked at it.
    void AddWreckNames(const BattleSnapshot& _state);
    /// Points at a place outside the picture, with its name and distance. Returns true when the place is inside.
    bool AddEdgeArrow(const BattleSnapshot& _state, const DirectX::XMFLOAT2& _place, std::string_view _name, Mark _mark,
                      Neuron::Tint _tint);
    /// A small square silhouette with each row given by its bits.
    void AddShape(const DirectX::XMINT2& _topLeft, std::span<const std::uint8_t> _rows, Neuron::Tint _tint);
    void AddContact(const BattleSnapshot& _state, std::size_t _index);
    /// The dock, the signal and the finds: their names, or arrows to them.
    void AddPlaces(const BattleSnapshot& _state, const FlightHints& _hints);
    [[nodiscard]] DockSignal DockSignalOf(const BattleSnapshot& _state) const noexcept;
    /// On the hangar: they say from afar what the ring around the dock says from near by.
    void AddArmLamps(const BattleSnapshot& _state, const DirectX::XMINT2& _outpostCenter);
    void AddDockLights(const BattleSnapshot& _state);
    /// Below the ship: why the station does not repair it yet, or that it does.
    void AddRepair(const BattleSnapshot& _state);
    /// What is in the hold, below the task.
    void AddHold(const BattleSnapshot& _state);
    /// Decides what the panel of the locker says, and where it ends. Before anything that has to stay clear of it.
    void PrepareLocker(const BattleSnapshot& _state);
    void AddLocker();
    /// How far to the side the focused scanner looks.
    void AddScannerArc(const BattleSnapshot& _state);
    /// The work ring, and what the key F does here when its prompt is allowed to speak.
    void AddWork(const BattleSnapshot& _state, bool _showPrompt);
    /// What the find gives, what it costs, and the next top speed. In a fight only the price and the slot need be read.
    void AddFindPanel(const BattleSnapshot& _state, std::int32_t _bottom, bool _compact);
    void AddShipBars(const BattleSnapshot& _state, const DirectX::XMINT2& _mousePixel);
    /// Below the ship, because that is where the commander looks: why the cannon is silent.
    /// Notes the hits since the frame before, for the numbers that rise from whoever was hit.
    void NoteHits(const BattleSnapshot& _state, float _frameSeconds);
    void AddHitNumbers();
    /// What the commander did well or has to know at once: an attack that was stopped in time, and a shield that broke.
    void AddMoments(const BattleSnapshot& _state);
    void AddSilence(const BattleSnapshot& _state);
    /// An arrow to select things, or a crosshair while the mouse turns the ship.
    void AddPointer(const DirectX::XMINT2& _pixel);
    /// How far to the side the guns can fire, while the attack is on.
    void AddGunArc(const BattleSnapshot& _state);
    /// How sure a Raider is that it sees somebody.
    void AddNotice(const Contact& _contact, const DirectX::XMINT2& _place, float _elapsedSeconds);
    /// What the Raiders are preparing, what burns, and how well the gunner has aimed at the target.
    void AddPreparations(const BattleSnapshot& _state);
    /// Around what is selected, and the window that says what is known about it.
    /// The brackets, and what is known beside them: of a Raider after C, and of everything else at once.
    void AddSelected(const BattleSnapshot& _state);
    void AddOdds(const BattleSnapshot& _state);
    [[nodiscard]] std::optional<Neuron::ScreenArea> SelectedArea(const BattleSnapshot& _state) const;
    /// The bars stand at the ship while there is danger, because nobody looks at a corner then. Otherwise they are in the corner.
    [[nodiscard]] bool AreBarsAtShip() const noexcept;
    [[nodiscard]] std::int32_t CornerTop() const noexcept;
    void AddActionBar(const BattleSnapshot& _state);
    void AddAbility(const BattleSnapshot& _state, Ability _ability, const DirectX::XMINT2& _topLeft);
    void AddRing(const DirectX::XMINT2& _center, float _radiusPixels, float _fraction, Neuron::Tint _tint);
    void AddCrew(const CrewRibbon& _crew);
    /// How far Suri is with the line that she listens to, around the ship.
    /// What Suri needs to hear a Raider, what is missing, and how much she has.
    void AddListening(const BattleSnapshot& _state, bool _showPanel, std::int32_t _bottom);
    /// The level, and what was learned just now.
    void AddGrowth(const BattleSnapshot& _state);
    /// The height at which what was learned begins. What points out of the picture stays above it.
    [[nodiscard]] std::int32_t GrowthTop() const noexcept;
    void AddSkills(const Progress& _progress);
    void AddSkill(const Progress& _progress, Skill _skill, std::int32_t _top);
    void AddFriendBars(const BattleSnapshot& _state);
    void AddNotes();
    void AddQuest(const BattleSnapshot& _state);
    void AddMessage(const BattleSnapshot& _state);

    std::vector<Neuron::Light> m_lights;
    std::vector<Rock> m_rocks;
    std::vector<Rock> m_wall; // Drawn until this commander has broken it.
    struct LockerLine
    {
      std::string text;
      Neuron::Tint tint;
    };
    std::vector<LockerLine> m_lockerLines; // Empty when it is not shown.
    std::int32_t m_lockerTop = 0;
    std::int32_t m_lockerBottom = 0; // Of the hold and the locker together. Arrows stay below it. Zero when neither is shown.
    Parts m_lockerBefore;
    std::optional<std::uint8_t> m_holdBefore;
    float m_pickupSeconds = 0.0F; // Brief confirmation, in the hold itself.
    float m_lockerSeconds = 0.0F; // As long as it shows itself after something went in.
    Power m_powerBefore = Power::Dark;
    Starfield m_stars;
    float m_gridFraction = 0.0F;     // How much of the grid is there.
    float m_fullPowerSeconds = 0.0F; // Time left for the exterior lights after the breaker is replaced.
    bool m_wasDocked = false;
    float m_jumpSeconds = 0.0F; // How long the flash of a jump still lasts.
    bool m_wasPod = false;
    bool m_wasLost = false;
    DirectX::XMINT2 m_camera{};     // The world pixel in the middle of the screen, told from the middle of the sector.
    DirectX::XMINT2 m_starCamera{}; // The same for the stars, which go on from one sector to the next.
    bool m_isInRegion = true;
    DirectX::XMFLOAT2 m_lead{}; // How far the camera looks from the ship towards the mouse, in pixels.
    DirectX::XMFLOAT2 m_leadPixelsPerSecond{};
    struct HitNumber
    {
      DirectX::XMFLOAT2 position{};
      std::int32_t damage = 0;
      float ageSeconds = 0.0F;
    };
    std::vector<HitNumber> m_hitNumbers;
    std::array<Contact, RAIDER_COUNT> m_contactsBefore{};
    struct Wreckage
    {
      DirectX::XMFLOAT2 position{};
      float ageSeconds = 0.0F;
    };
    std::vector<Wreckage> m_wreckage;
    std::array<float, RAIDER_COUNT> m_stoppedSeconds{}; // How long it still shows that E came in time.
    float m_shieldBreakSeconds = 0.0F;
    bool m_hasShield = false;      // Enough of it to miss it.
    float m_victorySeconds = 0.0F; // As long as the first Raider that was destroyed is all that matters.
    DirectX::XMFLOAT2 m_victoryPlace{};
    std::uint8_t m_destroyedBefore = 0; // Raiders, in the frame before.
    TextId m_newKey = TextId::NewKeyVent;
    float m_newKeySeconds = 0.0F; // How long the crew still tells about a new key.
    DirectX::XMINT2 m_shake{};    // Moves the picture for a moment after a hit, but not the aim.
    GrowthLines m_growth;
    std::optional<Skill> m_lastGrown; // Since the game started.
    bool m_hasSeenMap = false;
    bool m_hasReadLetter = false;
    std::optional<std::uint8_t> m_visitsAtCourier; // How often the commander was at home, when Ines said what would help there.
    std::uint8_t m_wrecksLookedAt = 0;             // One bit for each DriftingWreck.
    bool m_hasLessMotion = false;
    float m_dangerSeconds = 0.0F; // How long the bars still stay at the ship.
    bool m_isLed = false;
    bool m_showsSkills = false;
    bool m_showsLocker = false;
    bool m_showsKeys = false;
    bool m_hasTestKeys = false;
    bool m_isAttacking = false;
    bool m_isSteering = false;
    Selection m_selection;
    RaiderKind m_puzzlingKind = RaiderKind::Unknown; // Is selected and in sight, but not understood yet.
    RaiderKind m_learnedKind = RaiderKind::Unknown;  // Renn explains it, until the time is up.
    float m_learnedSeconds = 0.0F;
    std::vector<std::string> m_notes;
    struct EdgeArrow
    {
      Neuron::ScreenArea area; // The arrow, its shape and name: none may overlap another.
      DirectX::XMFLOAT2 place; // Where it points to.
    };
    std::vector<EdgeArrow> m_arrows;                  // Of this frame.
    std::vector<Neuron::ScreenArea> m_arrowObstacles; // UI panels that have already claimed part of the picture.
    std::int32_t m_arrowTop = 0;                      // They stay below this.
    std::int32_t m_arrowBottom = 0;                   // And above this.
    std::int32_t m_actionBarTop = 0;
    std::string_view m_callout; // What the crew says.
    bool m_calloutIsWarning = false;
    bool m_newKeyVisible = false;
    bool m_heardLineVisible = false;
    float m_calloutSeconds = 0.0F;
    std::uint8_t m_lineCount = 0; // Of the Raiders, in the frame before.
    std::string m_heard;          // The line that Suri wrote down just now.
    float m_heardSeconds = 0.0F;
    float m_nobodySeconds = 0.0F; // How long it still says that there is nobody to attack.
  };

} // namespace Game
