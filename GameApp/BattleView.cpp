#include "pch.h"

#include "BattleView.h"

#include "AbilityTexts.h"
#include "Controls.h"
#include "Effects.h"
#include "FirstEvening.h"
#include "GameTexts.h"
#include "WorkshopView.h"
#include "GameTextures.h"
#include "PartsTexts.h"
#include "RandomSequence.h"
#include "SalvageTexts.h"
#include "Scanner.h"
#include "SceneTarget.h"
#include "SkillTexts.h"
#include "StoryTexts.h"
#include "TargetTexts.h"
#include "Warren.h"

#include <format>
#include <functional>

using namespace Neuron;
using namespace DirectX;

namespace Game
{

  namespace
  {

    // The lower left corner: shield, hull, heat and the level. What was learned stands on them.
    constexpr std::int32_t CORNER_LEFT = 8;
    constexpr std::int32_t CORNER_BAR_LEFT = 46;
    constexpr std::int32_t CORNER_BAR_WIDTH = 60;
    constexpr std::int32_t CORNER_LINE_HEIGHT = 10;
    constexpr std::int32_t GROWTH_LINE_HEIGHT = 9;

    constexpr std::int32_t PANEL_MARGIN = 8; // Beside a text on a panel.

    // The hold and the locker, below the task.
    constexpr float PICKUP_SEEN_SECONDS = 2.0F;
    constexpr std::int32_t HOLD_TOP = 40;
    constexpr std::int32_t HOLD_LEFT = 6;
    constexpr std::int32_t HOLD_LINE_HEIGHT = 9;
    constexpr std::int32_t HOLD_WIDTH = 142;
    constexpr std::int32_t HOLD_SLOT_TOP = HOLD_TOP + 14;
    constexpr std::int32_t HOLD_SLOT_PIXELS = ICON_PIXELS + 2;
    constexpr std::int32_t HOLD_SLOT_GAP = 2;
    constexpr std::int32_t HOLD_BOTTOM = HOLD_SLOT_TOP + HOLD_SLOT_PIXELS + 2;
    constexpr std::int32_t REPAIR_LIST_TOP = 8;
    constexpr std::int32_t REPAIR_LIST_WIDTH = 92;

    constexpr std::int32_t ABILITY_SLOT_PIXELS = 22;
    constexpr std::int32_t ABILITY_PITCH_PIXELS = ABILITY_SLOT_PIXELS + 6;
    constexpr std::int32_t JAM_GAP_PIXELS = 8; // It does not share the cooldown of the others, so it stands apart.
    constexpr std::int32_t ACTION_BAR_HEIGHT = 35;
    constexpr std::int32_t ACTION_BAR_TOP = SCREEN_HEIGHT - ACTION_BAR_HEIGHT;
    constexpr std::int32_t FIND_PANEL_HEIGHT = 50;
    constexpr std::int32_t COMPACT_FIND_PANEL_HEIGHT = 25;
    constexpr std::int32_t ABILITY_DETAIL_HEIGHT = 14;
    constexpr std::int32_t LISTENING_PANEL_HEIGHT = 68;
    constexpr std::int32_t DETAIL_WIDTH = 420; // The longest reasonably readable detail leaves the sides clear.

    struct AbilityButton
    {
      Ability ability = Ability::None;
      ScreenArea area;
    };

    struct AbilityBarLayout
    {
      std::array<AbilityButton, ABILITY_COUNT> buttons{};
      std::size_t count = 0;
      std::int32_t left = 0;
      std::int32_t width = 0;
    };

    /// One arrangement, both for drawing the keys and for looking at one with the pointer.
    AbilityBarLayout KnownAbilityBar(const BattleSnapshot& _state, std::int32_t _top) noexcept
    {
      AbilityBarLayout bar;
      for (std::size_t i = 1; i <= ABILITY_COUNT; ++i)
      {
        const auto ability = static_cast<Ability>(i);
        if (IsKnown(ability, _state))
        {
          bar.buttons[bar.count++].ability = ability;
        }
      }
      bar.width = static_cast<std::int32_t>(bar.count) * ABILITY_PITCH_PIXELS - 6 + JAM_GAP_PIXELS;
      bar.left = (SCREEN_WIDTH - bar.width) / 2;
      std::int32_t left = bar.left;
      for (std::size_t i = 0; i < bar.count; ++i)
      {
        AbilityButton& button = bar.buttons[i];
        left += button.ability == Ability::Jam ? JAM_GAP_PIXELS : 0;
        button.area = {{left, _top}, {ABILITY_SLOT_PIXELS, ABILITY_SLOT_PIXELS + 10}};
        left += ABILITY_PITCH_PIXELS;
      }
      return bar;
    }

    // The lamps around the dock. Their ring is faint, because it lies in empty space.
    constexpr Tint DOCK_GUIDE_COLOR{240, 156, 92, 210};
    constexpr Tint DOCK_RED_COLOR{206, 62, 58, 210};

    constexpr float BURST_SECONDS = 0.5F;      // How long an explosion is seen.
    constexpr float JUMP_FLASH_SECONDS = 0.5F; // When the escape pod has jumped.
    constexpr float VICTORY_SECONDS = 5.0F;
    constexpr float VICTORY_TALK_SECONDS = 2.6F; // The last part of it. Before that nobody says anything.
    constexpr float WRECKAGE_SECONDS = 2.4F;
    constexpr float MOMENT_SECONDS = 1.1F;              // How long a Raider that was stopped, or a shield that broke, is made much of.
    constexpr float FULL_POWER_STAGE_SECONDS = 0.8F;    // Each of the three steps from red lamps to warm ones and a lit window.
    constexpr float UNFOLDING_SECONDS = 0.25F;          // The end of the last step: the mast and the radiators come out.
    constexpr XMINT2 RADAR_ROOF_OFFSET_PIXELS{23, -35}; // The mount on the upper deck, behind the cupola, relative to the outpost's center.
    constexpr XMFLOAT2 WRECK_BEACON_OFFSET{27.0F, 25.0F}; // Farshield's distress buoy, beside the wreck and in its selection area.

    /// The smallest whole number not below zero with the same remainder.
    constexpr std::int32_t Wrap(std::int32_t _value, std::int32_t _size) noexcept
    {
      const std::int32_t rest = _value % _size;
      return rest < 0 ? rest + _size : rest;
    }

    /// An empty hold matters only when a find is close enough to consider.
    bool ShowsHold(const BattleSnapshot& _state) noexcept
    {
      return HasSalvage(_state.scenario) && IsPlaying(_state) && !_state.ship.isPod && !_state.isDocked && !IsLedByTheHand(_state) &&
             (_state.ship.holdCount > 0 || FindToExplain(_state).has_value());
    }

    constexpr std::int32_t WholePixel(float _value) noexcept
    {
      return static_cast<std::int32_t>(_value < 0.0F ? _value - 0.5F : _value + 0.5F);
    }

    /// The 2:1 isometric view: X runs to the lower right of the screen, Y to the lower left.
    XMVECTOR XM_CALLCONV WorldToScreen(FXMVECTOR _world) noexcept
    {
      constexpr XMVECTORF32 X_ON_SCREEN{{{1.0F, 0.5F, 0.0F, 0.0F}}};
      constexpr XMVECTORF32 Y_ON_SCREEN{{{-1.0F, 0.5F, 0.0F, 0.0F}}};
      return XMVectorMultiplyAdd(XMVectorSplatX(_world), X_ON_SCREEN, XMVectorMultiply(XMVectorSplatY(_world), Y_ON_SCREEN));
    }

    XMINT2 XM_CALLCONV WholePixels(FXMVECTOR _screen) noexcept
    {
      XMFLOAT2 rounded;
      XMStoreFloat2(&rounded, XMVectorRound(_screen));
      return {static_cast<std::int32_t>(rounded.x), static_cast<std::int32_t>(rounded.y)};
    }

    /// The facing of a ship that points along a heading. Every engine and navigation lamp row has the same facings.
    std::uint32_t FacingOf(float _headingRadians) noexcept
    {
      constexpr float FACINGS_PER_RADIAN = static_cast<float>(FACING_COUNT) / XM_2PI;
      return static_cast<std::uint32_t>(Wrap(WholePixel(_headingRadians * FACINGS_PER_RADIAN), FACING_COUNT));
    }

    /// A rock turns at its own pace. The order of the field is fixed, as are the rocks' centers and collision radii.
    std::uint32_t RockSlice(const Rock& _rock, std::size_t _index, float _elapsedSeconds) noexcept
    {
      constexpr std::array<float, ROCK_RADIUS_UNITS.size()> TURN_SECONDS{42.0F, 32.0F, 21.0F};
      constexpr auto FRAME_COUNT = static_cast<std::int32_t>(ROCK_ROTATION_FRAME_COUNT);
      const float periodSeconds = TURN_SECONDS[_rock.shapeIndex / ROCK_VARIANTS_PER_SIZE] + 3.0F * static_cast<float>(_index % 7);
      const auto phase =
        static_cast<std::int32_t>((13 * _index + 5 * static_cast<std::size_t>(_rock.shapeIndex)) % ROCK_ROTATION_FRAME_COUNT);
      const auto advance =
        static_cast<std::int32_t>(std::fmod(_elapsedSeconds, periodSeconds) / periodSeconds * static_cast<float>(FRAME_COUNT));
      const std::int32_t direction = _index % 2 == 0 ? 1 : -1;
      return _rock.shapeIndex * ROCK_ROTATION_FRAME_COUNT + static_cast<std::uint32_t>(Wrap(phase + direction * advance, FRAME_COUNT));
    }

    /// The generator lights the hangar red. The breaker restores its warm lights and first window, then the mast gives a short, regular pulse.
    OutpostFrame FrameOfOutpost(const BattleSnapshot& _state, float _fullPowerSeconds) noexcept
    {
      if (_state.story.power == Power::Full)
      {
        // The breaker is replaced inside. Show the outside reward on leaving, when the commander can see it.
        if (!_state.isDocked && _fullPowerSeconds > 0.0F)
        {
          if (_fullPowerSeconds > 2.0F * FULL_POWER_STAGE_SECONDS)
          {
            return OutpostFrame::FullPowerFirstLamp;
          }
          if (_fullPowerSeconds > FULL_POWER_STAGE_SECONDS)
          {
            return OutpostFrame::FullPowerHangar;
          }
          return _fullPowerSeconds > UNFOLDING_SECONDS ? OutpostFrame::FullPowerWindow : OutpostFrame::Unfolding;
        }
        return OutpostMastFrame(_state.elapsedSeconds, _state.story.secondShip.Has(RamSection::Fuel)); // The workshop runs on the ice.
      }
      if (_state.story.power == Power::Emergency || _state.story.power == Power::BreakerAboard)
      {
        return OutpostFrame::EmergencyHangar;
      }
      if (_state.workFraction < 0.20F || !IsPlaying(_state) || !IsInRegion(_state) || _state.isDocked || !IsAtDock(_state.ship.flight))
      {
        return OutpostFrame::Abandoned;
      }

      // The work fraction can also belong to a caller or parts taken with the cable. Wait until these are out of reach.
      const auto isInReach = [&](const XMFLOAT2& _place)
      {
        return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_place), XMLoadFloat2(&_state.ship.flight.position)))) <
               CALLER_REACH_UNITS;
      };
      if ((_state.story.caller == CallerState::Floating && isInReach(_state.callerPlace)) ||
          std::ranges::any_of(_state.piles, isInReach, &PartPile::position))
      {
        return OutpostFrame::Abandoned;
      }
      return _state.workFraction >= 0.45F ? OutpostFrame::EmergencyHangar : OutpostFrame::EmergencyFirstLamp;
    }

    /// The communications dish starts when the full-power sequence has finished. Under emergency power, it stays parked.
    bool IsRadarPowered(OutpostFrame _frame) noexcept
    {
      return _frame == OutpostFrame::Restored || _frame == OutpostFrame::RestoredBeaconDark || _frame == OutpostFrame::Supplied ||
             _frame == OutpostFrame::SuppliedBeaconDark;
    }

    /// Changes a few times per second, for warnings.
    bool IsBlinkOn(float _seconds, float _timesPerSecond) noexcept
    {
      return Wrap(static_cast<std::int32_t>(_seconds * _timesPerSecond * 2.0F), 2) == 0;
    }

    /// Distance to a known place, or a marker when the scanner only knows roughly where a Raider is.
    std::string DistanceText(const XMFLOAT2& _from, const XMFLOAT2& _place, bool _isApproximate)
    {
      if (std::max(std::abs(_place.x), std::abs(_place.y)) >= FARTHEST_UNITS)
      {
        return std::string(TextOf(TextId::PlaceFar)); // PlaceSeenFrom only carries a direction beyond this distance.
      }
      constexpr float UNITS_PER_STEP = 10.0F; // Finer numbers only flicker.
      const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&_place), XMLoadFloat2(&_from));
      const std::string distance =
        std::format("{:.0f}", std::round(XMVectorGetX(XMVector2Length(apart)) / UNITS_PER_STEP) * UNITS_PER_STEP);
      return FillText(TextOf(_isApproximate ? TextId::PlaceApproximate : TextId::PlaceDistance), {{"distance", distance}});
    }

    constexpr std::int32_t SELECTED_WIDTH = 134;
    constexpr std::int32_t SELECTED_MARGIN = 6;
    constexpr std::int32_t SELECTED_LINE_HEIGHT = 10;
    constexpr std::int32_t SELECTED_GAP = 4;
    struct SelectedLayout
    {
      ScreenArea frame;
      XMINT2 title;
      XMINT2 distance;
      std::int32_t firstLine;
      bool hasTitle;
    };
    /// Beside the thing, on the side away from the ship. A Raider in sight has its name, its hull and its odds above it already.
    SelectedLayout LayoutSelected(const Alphabet& _small, const Alphabet& _large, const TargetText& _text, std::string_view _distance,
                                  const XMINT2& _place, const XMINT2& _half, const XMINT2& _ship, std::int32_t _bottom)
    {
      constexpr std::int32_t HIGHEST = 42; // Below what the crew says.
      constexpr std::int32_t EDGE = 4;
      const bool hasTitle = !_text.hullFraction.has_value();
      const std::int32_t lineCount = static_cast<std::int32_t>(_text.lines.size()) - (!hasTitle && _text.odds != Odds::Unknown ? 1 : 0);
      const bool isDistanceBelow =
        TextWidth(_large, _text.title) + SELECTED_GAP + TextWidth(_small, _distance) > SELECTED_WIDTH - 2 * SELECTED_MARGIN;
      const std::int32_t head = (hasTitle ? 12 : 0) + (hasTitle && !isDistanceBelow ? 0 : SELECTED_LINE_HEIGHT);
      const std::int32_t height = 7 + head + lineCount * SELECTED_LINE_HEIGHT + (_text.lookFraction.has_value() ? 5 : 0);
      const std::int32_t right = _place.x + _half.x + 8;
      const std::int32_t left = _place.x - _half.x - 8 - SELECTED_WIDTH;
      const bool fitsRight = right + SELECTED_WIDTH <= SCREEN_WIDTH - EDGE;
      const bool fitsLeft = left >= EDGE;
      const bool isRight = fitsRight && (_place.x >= _ship.x || !fitsLeft);
      const std::int32_t x = std::clamp(isRight ? right : left, EDGE, SCREEN_WIDTH - EDGE - SELECTED_WIDTH);
      const std::int32_t y = std::clamp(_place.y - height / 2, HIGHEST, std::max(HIGHEST, _bottom - EDGE - height));
      const std::int32_t distanceTop = y + (hasTitle && isDistanceBelow ? 16 : 5);
      return {.frame = {{x, y}, {SELECTED_WIDTH, height}},
              .title = {x + SELECTED_MARGIN, y + 4},
              .distance = {hasTitle && !isDistanceBelow ? x + SELECTED_WIDTH - SELECTED_MARGIN - TextWidth(_small, _distance)
                                                        : x + SELECTED_MARGIN,
                           distanceTop},
              .firstLine = y + 5 + head,
              .hasTitle = hasTitle};
    }

    /// Half the size of the brackets around it. In the order of SelectedKind, and about as large as the thing itself.
    constexpr std::array<XMINT2, 6> SELECTED_HALVES{{{}, {27, 27}, {18, 18}, {74, 40}, {112, 86}, {40, 27}}};

    Tint ColorOf(HeatState _heat) noexcept
    {
      switch (_heat)
      {
      case HeatState::Cold:
        return COLD_COLOR;
      case HeatState::Warm:
        return WARM_COLOR;
      default:
        return HOT_COLOR;
      }
    }

    /// The camera as the stars see it. Ours is told from the middle of the sector, and the stars must not jump where the next one begins. Each
    /// layer repeats after the screen times its slowness, and only what is left of that counts.
    XMINT2 StarCamera(const Sector& _sector, const XMINT2& _camera) noexcept
    {
      constexpr std::int64_t REPEAT_X = SCREEN_WIDTH * Starfield::SLOWEST;
      constexpr std::int64_t REPEAT_Y = SCREEN_HEIGHT * Starfield::SLOWEST;
      constexpr auto SECTOR_PIXELS = static_cast<std::int64_t>(SECTOR_UNITS);
      const std::int64_t x = ((_sector.x % REPEAT_X - _sector.y % REPEAT_X) * SECTOR_PIXELS + _camera.x) % REPEAT_X;
      const std::int64_t y = ((_sector.x % REPEAT_Y + _sector.y % REPEAT_Y) * (SECTOR_PIXELS / 2) + _camera.y) % REPEAT_Y;
      return {static_cast<std::int32_t>(x < 0 ? x + REPEAT_X : x), static_cast<std::int32_t>(y < 0 ? y + REPEAT_Y : y)};
    }

    /// Somebody looks at the ship, and nobody is sure enough to attack it yet.
    bool IsWatched(const BattleSnapshot& _state) noexcept
    {
      const auto isUnsure = [](const Contact& _contact) { return _contact.isSeeingYou && _contact.noticeFraction < 1.0F; };
      const auto isSure = [](const Contact& _contact) { return _contact.isSeeingYou && _contact.noticeFraction >= 1.0F; };
      return std::ranges::any_of(_state.contacts, isUnsure) && std::ranges::none_of(_state.contacts, isSure);
    }

    /// A Raider is after somebody, and near enough to matter.
    bool IsInFight(const BattleSnapshot& _state) noexcept
    {
      constexpr float FIGHT_UNITS = 280.0F;
      const auto isFighting = [&](const Contact& _contact)
      {
        const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&_contact.position), XMLoadFloat2(&_state.ship.flight.position));
        return _contact.state == ContactState::Seen && _contact.noticeFraction >= 1.0F &&
               XMVectorGetX(XMVector2Length(apart)) < FIGHT_UNITS;
      };
      return std::ranges::any_of(_state.contacts, isFighting);
    }

    /// The boxes that the Raiders stole lie around the key, dark and empty. Only what somebody can take has bright colors and a name.
    constexpr std::array<XMFLOAT2, 5> HOARD_CRATES{WarrenPlace(-46.0F, 158.0F), WarrenPlace(-26.0F, 172.0F), WarrenPlace(30.0F, 176.0F),
                                                   WarrenPlace(48.0F, 150.0F), WarrenPlace(-50.0F, 118.0F)};
    constexpr std::int32_t LAMP_HEIGHT = 15; // The Raiders put one on each of them. In the Warren there is no other light.

    /// The rock in the Warren has ground itself to dust, which hides most of the stars for who is inside.
    float DustFraction(const XMFLOAT2& _place) noexcept
    {
      constexpr float MOST = 0.85F;
      return MOST * std::clamp(2.0F * (1.0F - UnitsFromWarren(_place) / WARREN_UNITS), 0.0F, 1.0F);
    }

    bool IsFindInReach(const BattleSnapshot& _state) noexcept
    {
      return HasSalvage(_state.scenario) && IsInRegion(_state) && IsPlaying(_state) && !_state.isDocked && !_state.ship.isPod &&
             StepOf(_state.story) >= StoryStep::Open && !IsAtDock(_state.ship.flight) &&
             FindInReach(_state.ship.flight, _state.finds) < FIND_COUNT;
    }

    /// Only what is immediately dangerous can interrupt the action the commander is already taking.
    bool IsImmediateDanger(const BattleSnapshot& _state) noexcept
    {
      constexpr float JUST_HIT_SECONDS = 0.6F;
      constexpr float LOW_HULL = 0.3F;
      const auto isAiming = [](const Contact& _contact) { return _contact.state == ContactState::Seen && _contact.castFraction > 0.0F; };
      return IsPlaying(_state) && (!_state.marks.empty() || std::ranges::any_of(_state.contacts, isAiming) || _state.ship.isOverheated ||
                                   _state.ship.sinceHurtSeconds < JUST_HIT_SECONDS || _state.ship.HullFraction() < LOW_HULL);
    }

    struct QuestLines
    {
      std::string action;
      std::string_view question;
      std::string_view visibility;
      Tint seenTint;
    };

    QuestLines QuestOf(const BattleSnapshot& _state)
    {
      const std::string story = StoryQuest(_state);
      const bool isWatched = IsWatched(_state);
      const Tint seen = isWatched ? WARM_COLOR : ENEMY_COLOR;
      return {.action = story.empty() ? QuestText(_state) : story,
              .question = HasSalvage(_state.scenario) && !IsInFight(_state) ? QuestionOf(_state) : std::string_view{},
              .visibility = TextOf(isWatched ? TextId::SeenUnsure : (_state.isSeen ? TextId::SeenSure : TextId::SeenNobody)),
              .seenTint = _state.isSeen ? seen : COLD_COLOR};
    }

    ScreenArea QuestArea(const GameCanvas& _canvas, const QuestLines& _quest)
    {
      const std::int32_t width = std::max({TextWidth(_canvas.Large(), _quest.action), TextWidth(_canvas.Small(), _quest.visibility),
                                           TextWidth(_canvas.Small(), _quest.question)});
      return {{0, 0}, {width + 2 * PANEL_MARGIN, _quest.question.empty() ? 26 : 35}};
    }

    ScreenArea NotesArea(const GameCanvas& _canvas, std::span<const std::string> _notes)
    {
      if (_notes.empty())
      {
        return {};
      }
      constexpr std::int32_t MARGIN = 6;
      constexpr std::int32_t LINE_HEIGHT = 9;
      std::int32_t width = 0;
      for (const std::string& note : _notes)
      {
        width = std::max(width, TextWidth(_canvas.Small(), note));
      }
      width += 2 * MARGIN;
      return {{SCREEN_WIDTH - width, 0}, {width, static_cast<std::int32_t>(_notes.size()) * LINE_HEIGHT + 7}};
    }

    bool Overlaps(const ScreenArea& _left, const ScreenArea& _right) noexcept
    {
      return _left.topLeft.x < _right.Right() && _left.Right() > _right.topLeft.x && _left.topLeft.y < _right.Bottom() &&
             _left.Bottom() > _right.topLeft.y;
    }

    struct BridgeCallout
    {
      std::string_view text;
      bool isWarning = false;
    };

    /// What somebody on the bridge would shout now. A warning can interrupt an earlier explanation.
    BridgeCallout CalloutFor(const BattleSnapshot& _state, std::uint8_t _targetIndex, bool _isAttacking) noexcept
    {
      constexpr float JUST_HIT_SECONDS = 3.0F;
      constexpr float LOW_HULL = 0.3F;
      constexpr float WARN_FROM_HEAT = 0.85F;
      if (!IsPlaying(_state))
      {
        return {};
      }
      const XMVECTOR ship = XMLoadFloat2(&_state.ship.flight.position);
      for (const DangerMark& mark : _state.marks)
      {
        // Only for what the commander does not look at.
        const XMVECTOR there = XMVectorSubtract(XMLoadFloat2(&mark.from), ship);
        if (XMVectorGetX(XMVector2Dot(there, DirectionOf(_state.ship.flight.headingRadians))) < 0.0F)
        {
          return {TextOf(TextId::CalloutBehindUs), true};
        }
      }
      if (const std::string_view callout = VolleyCallout(_state, _targetIndex); !callout.empty())
      {
        return {callout, true};
      }
      if (std::ranges::any_of(_state.contacts, &Contact::isCalling))
      {
        return {TextOf(TextId::CalloutCalls), true};
      }
      if (_state.ship.HullFraction() < LOW_HULL)
      {
        return {TextOf(TextId::CalloutLowHull), true};
      }
      if (_state.ship.isOverheated || _state.ship.HeatFraction() > WARN_FROM_HEAT)
      {
        return {TextOf(TextId::CalloutTooHot), true};
      }
      if (!_isAttacking && _state.ship.sinceHurtSeconds < JUST_HIT_SECONDS)
      {
        return {TextOf(TextId::CalloutHit), true};
      }
      if (_state.hearing != Hearing::Listening && IsWatched(_state))
      {
        return {TextOf(TextId::CalloutWatched), true};
      }
      if (!_isAttacking && _targetIndex < RAIDER_COUNT && _state.contacts[_targetIndex].wouldBringOthers)
      {
        return {TextOf(TextId::CalloutNotAlone), true};
      }
      if (std::ranges::any_of(_state.contacts, &Contact::isOpen))
      {
        return {TextOf(TextId::CalloutOpen)};
      }
      if (FindToExplain(_state).has_value() && !IsInFight(_state))
      {
        return {}; // The find explains itself, and one voice at a time is enough.
      }
      const std::string_view callout = StoryCallout(_state);
      return {callout.empty() ? SalvageCallout(_state) : callout};
    }

  } // namespace

  BattleView::BattleView(const GameTextures& _textures)
    : GameCanvas(_textures),
      m_rocks(BuildRockField())
  {
  }

  void BattleView::SetLessMotion(bool _isLess) noexcept
  {
    m_hasLessMotion = _isLess;
  }

  void BattleView::Follow(const BattleSnapshot& _state, const XMINT2& _mousePixel, float _frameSeconds)
  {
    // Look towards the mouse, because that is where the fight is. Only in part, or the ship would leave the picture.
    constexpr float LEAD = 0.3F;
    const XMFLOAT2 fromMiddle{static_cast<float>(_mousePixel.x - CENTER_X), static_cast<float>(_mousePixel.y - CENTER_Y)};
    XMVECTOR wanted = m_hasLessMotion ? XMVectorZero() : XMVectorScale(XMLoadFloat2(&fromMiddle), LEAD);
    const std::uint8_t targetIndex = m_selection.ContactIndex();
    if (m_isAttacking && targetIndex < RAIDER_COUNT && _state.contacts[targetIndex].state == ContactState::Seen)
    {
      // Towards the target instead. The mouse wanders over the screen to pick the next one, and the picture must not follow it.
      constexpr float TARGET_LEAD = 0.5F;
      constexpr XMVECTORF32 FURTHEST{{{120.0F, 90.0F, 0.0F, 0.0F}}};
      const XMVECTOR apart =
        XMVectorSubtract(XMLoadFloat2(&_state.contacts[targetIndex].position), XMLoadFloat2(&_state.ship.flight.position));
      wanted = XMVectorClamp(XMVectorScale(WorldToScreen(apart), TARGET_LEAD), XMVectorNegate(FURTHEST), FURTHEST);
    }
    else if (!m_isSteering && !m_hasLessMotion)
    {
      // The mouse is looking for something to select. A picture that moves along would take it away.
      constexpr float NOSE_LEAD_UNITS = 45.0F;
      wanted = WorldToScreen(XMVectorScale(DirectionOf(_state.ship.flight.headingRadians), NOSE_LEAD_UNITS));
    }
    const bool isLed = IsLedByTheHand(_state);
    if (m_victorySeconds > 0.0F)
    {
      // There it happened, and there the commander should look.
      constexpr XMVECTORF32 FURTHEST{{{180.0F, 110.0F, 0.0F, 0.0F}}};
      const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&m_victoryPlace), XMLoadFloat2(&_state.ship.flight.position));
      wanted = XMVectorClamp(XMVectorScale(WorldToScreen(apart), 0.8F), XMVectorNegate(FURTHEST), FURTHEST);
    }
    else if (isLed && !m_isAttacking)
    {
      // Near home the outpost is in the picture as well. It is high, so the middle between the two is not the middle of what is seen.
      constexpr XMVECTORF32 MAST{{{0.0F, -26.0F, 0.0F, 0.0F}}};
      constexpr float HOME_UNITS = 380.0F;
      const XMFLOAT2 home = PlaceFromShip(_state, OUTPOST_PLACE);
      const XMVECTOR toHome = XMVectorSubtract(XMLoadFloat2(&home), XMLoadFloat2(&_state.ship.flight.position));
      const std::optional<EveningGoal> goal = EveningGoalOf(_state, FetchesHeatStore(_state));
      const bool isLeaving = _state.courier.state == CourierState::Leaving; // The courier, and everybody looks after it.
      const bool isAboutHome = StepOf(_state.story) < StoryStep::Open || isLeaving || (goal.has_value() && goal->isHome);
      const bool isNearHome = isAboutHome && XMVectorGetX(XMVector2Length(toHome)) < HOME_UNITS;
      wanted = isNearHome ? XMVectorAdd(XMVectorScale(WorldToScreen(toHome), 0.5F), MAST) : wanted;
    }
    if (isLed)
    {
      // The box takes the bottom of the picture, so what matters moves to the middle of what is left. The ship never goes behind it.
      constexpr XMVECTORF32 ABOVE_BOX{{{0.0F, 35.0F, 0.0F, 0.0F}}};
      const XMVECTOR lowest = XMVectorSet(-static_cast<float>(SCREEN_WIDTH), m_isAttacking ? -40.0F : -66.0F, 0.0F, 0.0F);
      wanted = XMVectorMax(XMVectorAdd(wanted, ABOVE_BOX), lowest);
    }
    EaseLead(wanted, _frameSeconds);

    // Ship and lead are rounded apart. Rounded together, the ship would shiver by a pixel while it flies.
    const XMINT2 ship = WholePixels(WorldToScreen(XMLoadFloat2(&_state.ship.flight.position)));
    const XMINT2 lead = WholePixels(XMLoadFloat2(&m_lead));
    m_camera = {ship.x + lead.x, ship.y + lead.y};
    m_starCamera = StarCamera(_state.ship.sector, m_camera);
    m_isInRegion = IsInRegion(_state);
    constexpr float GRID_SECONDS = 0.6F; // To come and to go.
    const float gridStep = _frameSeconds / GRID_SECONDS;
    m_gridFraction = std::clamp(m_gridFraction + (IsInFight(_state) ? gridStep : -gridStep), 0.0F, 1.0F);

    // A change seen inside the station is held until the first exterior frame. A commander who already has full power sees steady lights.
    const bool isStationInRegion = HasSalvage(_state.scenario) && m_isInRegion;
    if (!isStationInRegion || _state.story.power != Power::Full)
    {
      m_fullPowerSeconds = 0.0F;
    }
    else if (_state.isDocked)
    {
      if (m_powerBefore == Power::BreakerAboard)
      {
        m_fullPowerSeconds = 3.0F * FULL_POWER_STAGE_SECONDS;
      }
      else if (!m_wasDocked)
      {
        m_fullPowerSeconds = 0.0F; // Going back inside finishes any exterior sequence already begun.
      }
    }
    else if (!m_wasDocked)
    {
      m_fullPowerSeconds = std::max(0.0F, m_fullPowerSeconds - _frameSeconds);
    }
    m_powerBefore = isStationInRegion ? _state.story.power : Power::Dark;
    m_wasDocked = _state.isDocked;

    // The picture changes at once from the fight to the station. The flash makes that a jump.
    m_jumpSeconds = m_wasPod && !_state.ship.isPod ? JUMP_FLASH_SECONDS : std::max(0.0F, m_jumpSeconds - _frameSeconds);
    const bool isLost = _state.outcome == Outcome::Lost;
    if ((!m_wasPod && _state.ship.isPod) || (!m_wasLost && isLost))
    {
      m_wreckage.push_back({.position = _state.ship.flight.position}); // The own ship. A pod may have got out of it.
    }
    m_wasLost = isLost;
    m_wasPod = _state.ship.isPod;

    NoteHits(_state, _frameSeconds);
    ShakePicture(_state);
    constexpr float DANGER_SECONDS = 2.5F; // So that they do not jump to and fro at the edge of a fight.
    constexpr float HURT_SECONDS = 3.0F;
    const bool isDanger = IsInFight(_state) || IsImmediateDanger(_state) || _state.ship.sinceHurtSeconds < HURT_SECONDS ||
                          (m_isAttacking && targetIndex < RAIDER_COUNT);
    m_dangerSeconds = isDanger ? DANGER_SECONDS : std::max(0.0F, m_dangerSeconds - _frameSeconds);
    m_isLed = isLed;
    if (isLed)
    {
      m_newKeySeconds = 0.0F; // The guided box introduces the key at the moment it matters.
    }
    else if (m_newKeyVisible)
    {
      m_newKeySeconds = std::max(0.0F, m_newKeySeconds - _frameSeconds);
    }
    m_wrecksLookedAt = IsAtWrecks(_state) ? m_wrecksLookedAt : std::uint8_t{0};
    if (m_selection.Kind() == SelectedKind::DriftingWreck)
    {
      m_wrecksLookedAt = static_cast<std::uint8_t>(m_wrecksLookedAt | (1U << m_selection.Index()));
    }
    if (StepOf(_state.story) != StoryStep::ReadLetter)
    {
      m_visitsAtCourier.reset();
    }
    else if (!m_visitsAtCourier.has_value() && m_hasReadLetter && IsBesideCourier(_state))
    {
      m_visitsAtCourier = _state.hangarVisits;
    }
    const std::uint8_t destroyed = _state.story.raiderCount;
    if (destroyed < m_destroyedBefore)
    {
      m_newKeySeconds = 0.0F;
    }
    if (HasSalvage(_state.scenario) && !isLed && destroyed > m_destroyedBefore && m_destroyedBefore > 0 && destroyed > 1)
    {
      constexpr float READ_SECONDS = 6.0F;
      m_newKey = destroyed == 2 ? TextId::NewKeyVent : TextId::NewKeyBurner;
      m_newKeySeconds = READ_SECONDS;
    }
    m_destroyedBefore = destroyed;
    m_growth.Step(_state, _frameSeconds);
    for (const GrowthLines::Line& line : m_growth.Lines())
    {
      m_lastGrown = line.skill.has_value() ? line.skill : m_lastGrown;
    }

    // Whatever is said stays long enough to be read.
    constexpr float CALLOUT_SECONDS = 1.4F;
    m_calloutSeconds -= _frameSeconds;
    m_nobodySeconds = std::max(0.0F, m_nobodySeconds - _frameSeconds);
    m_lockerSeconds = std::max(0.0F, m_lockerSeconds - _frameSeconds);
    if (_state.locker != m_lockerBefore && !_state.locker.IsEmpty())
    {
      constexpr float SEEN_SECONDS = 4.0F;
      m_lockerSeconds = SEEN_SECONDS;
    }
    m_lockerBefore = _state.locker;
    m_pickupSeconds = std::max(0.0F, m_pickupSeconds - _frameSeconds);
    if (m_holdBefore.has_value() && _state.ship.holdCount > *m_holdBefore && !_state.isDocked && IsPlaying(_state))
    {
      m_pickupSeconds = PICKUP_SEEN_SECONDS;
    }
    else if (m_holdBefore.has_value() && _state.ship.holdCount < *m_holdBefore)
    {
      m_pickupSeconds = 0.0F;
    }
    m_holdBefore = _state.ship.holdCount;
    if (m_heardLineVisible || isLed)
    {
      m_heardSeconds = std::max(0.0F, m_heardSeconds - _frameSeconds);
    }
    if (_state.story.lineCount < m_lineCount)
    {
      m_heardSeconds = 0.0F;
    }
    if (_state.story.lineCount > m_lineCount && m_lineCount > 0) // The first one is heard in the station.
    {
      constexpr float READ_SECONDS = 6.0F;
      m_heard = FillText(TextOf(TextId::CalloutNewLine), {{"line", RaiderLine(_state.story.lineCount - 1U, RaiderSpeech(_state.story))}});
      m_heardSeconds = READ_SECONDS;
    }
    m_lineCount = _state.story.lineCount;
    BridgeCallout callout = CalloutFor(_state, targetIndex, m_isAttacking);
    const RaiderKind before = m_puzzlingKind;
    m_puzzlingKind = RaiderKind::Unknown;
    if (m_selection.Kind() == SelectedKind::Raider)
    {
      const Contact& contact = _state.contacts[m_selection.Index()];
      m_puzzlingKind = contact.state == ContactState::Seen && !contact.isUnderstood ? contact.kind : RaiderKind::Unknown;
      if (contact.isUnderstood && contact.kind == before)
      {
        constexpr float EXPLAIN_SECONDS = 3.5F;
        m_learnedKind = contact.kind;
        m_learnedSeconds = EXPLAIN_SECONDS;
      }
    }
    m_learnedSeconds -= _frameSeconds;
    if (callout.text.empty() && m_learnedSeconds > 0.0F)
    {
      callout.text = TextOf(m_learnedKind).advice;
    }
    if (callout.text != m_callout && (callout.isWarning || m_calloutSeconds <= 0.0F || !IsPlaying(_state)))
    {
      m_callout = callout.text;
      m_calloutIsWarning = callout.isWarning;
      m_calloutSeconds = CALLOUT_SECONDS;
    }
  }

  std::span<const Sprite> BattleView::Build(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    Clear();
    m_arrows.clear();
    m_arrowObstacles.clear();
    const bool isLed = IsLedByTheHand(_state);
    constexpr std::int32_t EDGE = 14;
    m_arrowTop = isLed ? EDGE : 38;                                            // Below the task.
    m_arrowBottom = isLed ? EVENING_BOX.topLeft.y - EDGE : SCREEN_HEIGHT - 40; // Above the box, or above what the crew says.
    m_actionBarTop = isLed ? EVENING_BOX.topLeft.y - ACTION_BAR_HEIGHT : ACTION_BAR_TOP;
    PrepareLocker(_state);
    const FlightHints hints = isLed ? EveningHintsOf(_state, _mousePixel) : HintsOf(_state, _mousePixel);
    const CrewRibbon crew = isLed ? CrewRibbon{} : CrewOf(_state, hints);
    m_newKeyVisible = crew.hasNewKey && !m_showsKeys && !m_showsSkills;
    m_heardLineVisible = crew.hasHeardLine && !m_showsKeys && !m_showsSkills;
    if (!isLed)
    {
      ReserveInterface(_state, crew);
      if (!crew.lines.empty())
      {
        m_arrowTop = std::max(m_arrowTop, crew.area.Bottom() + 4);
      }
    }
    else
    {
      // The guide stays at the bottom, and the few actions there must still be readable when an arrow points down.
      m_arrowObstacles.push_back(EVENING_BOX);
      if (HasWreckAtHome(_state.story) && _state.story.secondShip.IsInWork() && !_state.ship.isPod)
      {
        m_arrowObstacles.push_back({{0, REPAIR_LIST_TOP}, {REPAIR_LIST_WIDTH, m_lockerBottom - REPAIR_LIST_TOP}});
      }
      if (!m_notes.empty())
      {
        m_arrowObstacles.push_back(NotesArea(*this, m_notes));
      }
      if (hints.showsBar)
      {
        const AbilityBarLayout bar = KnownAbilityBar(_state, m_actionBarTop);
        m_arrowObstacles.push_back({{bar.left - PANEL_MARGIN, m_actionBarTop - 5}, {bar.width + 2 * PANEL_MARGIN, ACTION_BAR_HEIGHT + 5}});
      }
    }
    ReserveDetails(hints);
    const bool showsScanner = ShowsScanner(_state, isLed);
    if (showsScanner)
    {
      m_arrowObstacles.push_back(SCANNER_AREA);
    }
    AddBackground(IsInRegion(_state) ? DustFraction(_state.ship.flight.position) : 0.0F);
    AddGrid(_state.ship.flight.position);
    AddDockLights(_state);
    AddScannerArc(_state);
    AddMarks(_state);
    AddSeenRing(_state);
    AddCable(_state);
    AddObjects(_state);
    AddCharges(_state);
    AddWreckNames(_state);
    AddHoard(_state);
    AddShots(_state);
    AddLights(_state);
    AddFriendBars(_state);
    AddShipBars(_state, _mousePixel);
    AddGunArc(_state);
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      AddContact(_state, i);
    }
    AddWreckage();
    AddMoments(_state);
    AddHitNumbers();
    if (showsScanner)
    {
      AddScanner(*this, _state, m_rocks);
    }
    if (isLed)
    {
      AddEvening(_state, hints);
    }
    else
    {
      AddInterface(_state, hints, crew);
    }
    if (m_showsSkills)
    {
      AddSkills(_state.ship.progress);
    }
    if (m_jumpSeconds > 0.0F)
    {
      // In four steps and not as a smooth fade.
      constexpr float STEP_COUNT = 4.0F;
      const float step = std::ceil(m_jumpSeconds / JUMP_FLASH_SECONDS * STEP_COUNT) / STEP_COUNT;
      const Tint flash{255, 255, 255, static_cast<std::uint8_t>(step * 255.0F)};
      if (m_hasLessMotion)
      {
        constexpr std::int32_t LINE_WIDTH = 2; // A frame says the same without a flash over the whole picture.
        AddBar({0, 0}, SCREEN_WIDTH, LINE_WIDTH, flash);
        AddBar({0, SCREEN_HEIGHT - LINE_WIDTH}, SCREEN_WIDTH, LINE_WIDTH, flash);
        AddBar({0, LINE_WIDTH}, LINE_WIDTH, SCREEN_HEIGHT - 2 * LINE_WIDTH, flash);
        AddBar({SCREEN_WIDTH - LINE_WIDTH, LINE_WIDTH}, LINE_WIDTH, SCREEN_HEIGHT - 2 * LINE_WIDTH, flash);
      }
      else
      {
        AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, flash);
      }
    }
    AddPointer(_mousePixel);
    return Sprites();
  }

  void BattleView::AddEvening(const BattleSnapshot& _state, const FlightHints& _hints)
  {
    if (_state.outcome == Outcome::Lost)
    {
      AddNotes();
      AddMessage(_state);
      return;
    }
    if (m_victorySeconds > 0.0F && !_state.ship.isPod)
    {
      constexpr std::int32_t TITLE_TOP = 26;
      if (m_victorySeconds > VICTORY_TALK_SECONDS)
      {
        const std::string_view title = TextOf(TextId::EveningDestroyed);
        const std::int32_t width = TextWidth(Large(), title) + 40;
        AddBar({(SCREEN_WIDTH - width) / 2, TITLE_TOP - 9}, width, 1, QUEST_COLOR);
        AddBar({(SCREEN_WIDTH - width) / 2, TITLE_TOP + 17}, width, 1, QUEST_COLOR);
        AddTextCentered(Large(), title, TITLE_TOP, QUEST_COLOR);
      }
      else
      {
        AddEveningBox(*this, EveningVictory());
      }
      AddNotes();
      return;
    }
    const std::optional<XMFLOAT2> earth = EarthToShow(_state, m_hasSeenMap);
    if (earth.has_value())
    {
      static_cast<void>(AddEdgeArrow(_state, *earth, TextOf(TextId::MapEarth), Mark::Place, QUIET_TEXT_COLOR));
    }
    std::vector<EveningGoal> goals = earth.has_value() ? std::vector<EveningGoal>{} : RepairGoalsOf(_state);
    if (const std::optional<EveningGoal> goal = earth.has_value() ? std::nullopt : EveningGoalOf(_state, FetchesHeatStore(_state));
        goal.has_value())
    {
      goals.push_back(*goal);
    }
    for (const EveningGoal& goal : goals)
    {
      if (AddEdgeArrow(_state, goal.place, goal.name, goal.isHome ? Mark::Home : Mark::Task, QUEST_COLOR) && !goal.isHome)
      {
        // The box says what it is. The mark only says which one.
        constexpr std::int32_t ABOVE = 40;
        const XMINT2 place = OnScreen(goal.place);
        AddPart(TextureId::MvpUi, 0, QUEST_ICON, {place.x - ICON_PIXELS / 2, std::max(place.y - ABOVE, 2)});
      }
    }
    AddWaysToChoose(_state);
    AddIceCut(_state);
    AddRepairList(_state);
    constexpr float WORK_RADIUS_PIXELS = 26.0F;
    const CombatShip& ship = _state.ship;
    const float ringFraction = ship.isPod ? 1.0F - ship.jumpSeconds / CombatShip::POD_JUMP_SECONDS : _state.workFraction;
    AddRing(OnScreen(ship.flight.position), WORK_RADIUS_PIXELS, ringFraction, ship.isPod ? SCANNER_COLOR : QUEST_COLOR);

    const std::uint8_t targetIndex = m_selection.ContactIndex();
    const bool isAttacking = m_isAttacking && targetIndex < RAIDER_COUNT;
    for (const Contact& contact : _state.contacts)
    {
      if (contact.state == ContactState::Seen && !ship.isPod)
      {
        constexpr XMINT2 HALF{27, 27};
        if (!contact.isFooled) // That one is no danger.
        {
          AddCorners(OnScreen(contact.position), HALF, ENEMY_COLOR);
        }
      }
    }
    if (_hints.showsBar)
    {
      AddPreparations(_state); // When it takes aim is what the key E is about.
      AddKnownAbilities(_state);
    }
    if (_hints.showsFind)
    {
      AddFindPanel(_state, _hints.findBottom, _hints.isFindCompact);
    }
    if (_hints.hoveredAbility.has_value())
    {
      AddAbilityDetail(_state, *_hints.hoveredAbility, _hints.abilityBottom);
    }
    const bool isLetterShown = IsLetterShown(_state) && !m_hasReadLetter;
    if (isLetterShown)
    {
      AddPaper(*this, _state.story, true);
    }
    AddEveningBox(*this,
                  EveningOutside(_state, {.isAttacking = isAttacking,
                                          .targetIndex = targetIndex,
                                          .advice = AdviceFor(WhySilent(_state, targetIndex, m_isAttacking, m_rocks), _state, targetIndex),
                                          .hasSeenMap = m_hasSeenMap,
                                          .wrecksLookedAt = m_wrecksLookedAt,
                                          .hasReadLetter = m_hasReadLetter,
                                          .fetchesHeatStore = FetchesHeatStore(_state)}));
    AddNotes();
    if (m_showsKeys)
    {
      AddMessage(_state);
    }
  }

  BattleView::FlightHints BattleView::HintsOf(const BattleSnapshot& _state, const XMINT2& _mousePixel) const
  {
    FlightHints hints;
    if (!IsPlaying(_state))
    {
      return hints;
    }
    const bool isImmediate = IsImmediateDanger(_state) || m_shieldBreakSeconds > 0.0F;
    const bool isDanger = isImmediate || IsInFight(_state) || IsWatched(_state) || _state.isSeen;
    const bool hasWork = !InteractionPrompt(_state).empty();
    const bool isWorking = hasWork && _state.workFraction > 0.0F;
    const bool isAtHome = HasSalvage(_state.scenario) && IsInRegion(_state) && IsAtDock(_state.ship.flight);
    const bool isListening =
      ShowsListening(_state) && !m_isAttacking && !isDanger && !isWorking && (_state.hearing == Hearing::Listening || !hasWork);
    if (isListening)
    {
      hints.prompt = LocalPrompt::Listening;
    }
    else if (hasWork && (isWorking || (isAtHome && m_shieldBreakSeconds <= 0.0F) || (!isImmediate && !m_isAttacking)))
    {
      hints.prompt = LocalPrompt::Work;
    }
    if (!isWorking && !isListening)
    {
      hints.hoveredAbility = HoveredAbility(_state, _mousePixel);
    }

    // Nobody takes a find without its price. In a fight the price is enough, and the longer description waits.
    const bool isInReach = IsFindInReach(_state);
    const bool hasFind = HasSalvage(_state.scenario) && IsInRegion(_state) && FindToExplain(_state).has_value();
    hints.showsFind = hasFind && (isInReach || (!isDanger && !m_isAttacking && !isListening && !hints.hoveredAbility.has_value()));
    hints.isFindCompact = hints.showsFind && (isDanger || m_isAttacking || isListening || hints.hoveredAbility.has_value());
    PositionDetails(_state, hints, m_actionBarTop - 10);
    return hints;
  }

  BattleView::FlightHints BattleView::EveningHintsOf(const BattleSnapshot& _state, const XMINT2& _mousePixel) const
  {
    FlightHints hints;
    if (!IsPlaying(_state) || _state.ship.isPod || m_victorySeconds > 0.0F || (IsLetterShown(_state) && !m_hasReadLetter))
    {
      return hints;
    }
    const auto isSeen = [](const Contact& _contact) { return _contact.state == ContactState::Seen; };
    hints.showsBar = (m_isAttacking && m_selection.ContactIndex() < RAIDER_COUNT) || std::ranges::any_of(_state.contacts, isSeen);
    if (hints.showsBar && _state.workFraction <= 0.0F)
    {
      hints.hoveredAbility = HoveredAbility(_state, _mousePixel);
    }
    hints.showsFind =
      StepOf(_state.story) >= StoryStep::Open && FindToExplain(_state).has_value() && (!hints.showsBar || IsFindInReach(_state));
    hints.isFindCompact = hints.showsBar;
    PositionDetails(_state, hints, hints.showsBar ? m_actionBarTop - 10 : EVENING_BOX.topLeft.y - 6);
    return hints;
  }

  void BattleView::PositionDetails(const BattleSnapshot& _state, FlightHints& _hints, std::int32_t _preferredBottom) const noexcept
  {
    constexpr std::int32_t DETAIL_GAP = 4;
    const std::int32_t findHeight = _hints.isFindCompact ? COMPACT_FIND_PANEL_HEIGHT : FIND_PANEL_HEIGHT;
    const std::int32_t abilityHeight = _hints.hoveredAbility.has_value() ? ABILITY_DETAIL_HEIGHT : 0;
    const std::int32_t listeningHeight = _hints.prompt == LocalPrompt::Listening ? LISTENING_PANEL_HEIGHT : 0;
    const std::int32_t otherHeight = abilityHeight + listeningHeight;
    const std::int32_t stackHeight = otherHeight + (_hints.showsFind ? findHeight + (otherHeight > 0 ? DETAIL_GAP : 0) : 0);
    const std::int32_t bottom = DetailBottom(_state, _preferredBottom, stackHeight);
    _hints.abilityBottom = bottom;
    _hints.listeningBottom = bottom;
    _hints.findBottom = bottom - (otherHeight > 0 ? otherHeight + DETAIL_GAP : 0);
  }

  std::int32_t BattleView::DetailBottom(const BattleSnapshot& _state, std::int32_t _preferredBottom, std::int32_t _height) const noexcept
  {
    if (_height <= 0)
    {
      return _preferredBottom;
    }
    constexpr std::int32_t CLEAR_PIXELS = 63; // The hull, its bars below it, and the action above or below them.
    constexpr std::int32_t FIRST_DETAIL_TOP = 39;
    const std::int32_t y = OnScreen(_state.ship.flight.position).y;
    if (_preferredBottom - _height >= y + CLEAR_PIXELS || _preferredBottom <= y - CLEAR_PIXELS)
    {
      return _preferredBottom;
    }
    const std::int32_t above = y - CLEAR_PIXELS;
    return above - _height >= FIRST_DETAIL_TOP ? above : _preferredBottom;
  }

  void BattleView::AddInterface(const BattleSnapshot& _state, const FlightHints& _hints, const CrewRibbon& _crew)
  {
    AddPlaces(_state, _hints);
    AddWork(_state, _hints.prompt == LocalPrompt::Work);
    if (_hints.prompt == LocalPrompt::Attack)
    {
      AddSilence(_state);
    }
    AddListening(_state, _hints.prompt == LocalPrompt::Listening, _hints.listeningBottom);
    AddPreparations(_state);
    AddActionBar(_state);
    if (_hints.showsFind)
    {
      AddFindPanel(_state, _hints.findBottom, _hints.isFindCompact);
    }
    if (_hints.hoveredAbility.has_value())
    {
      AddAbilityDetail(_state, *_hints.hoveredAbility, _hints.abilityBottom);
    }
    AddSelected(_state);
    AddQuest(_state);
    AddNotes();
    AddCrew(_crew);
    AddGrowth(_state);
    AddHold(_state);
    AddLocker();
    AddMessage(_state);
  }

  std::span<const Sprite> BattleView::BuildBlank()
  {
    constexpr Tint BLACK{0, 0, 0, 255};
    Clear();
    m_lights.clear();
    m_newKeyVisible = false;
    m_heardLineVisible = false;
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);
    AddNotes();
    return Sprites();
  }

  std::span<const Sprite> BattleView::BuildArtPreview(TextureId _texture, std::uint32_t _slice, bool _lightsOn, float _animationSeconds)
  {
    Clear();
    m_lights.clear();
    m_camera = {};
    m_starCamera = {};
    m_isInRegion = true;
    m_shake = {};
    AddBackground();
    const TextureDescription& description = DescribeTexture(_texture);
    const XMINT2& size = PictureSize(_texture);
    AddPicture(_texture, _slice, {CENTER_X - size.x / 2, CENTER_Y - size.y / 2});
    if (_texture == TextureId::Outpost)
    {
      AddRadarDish({CENTER_X, CENTER_Y}, RadarDishSlice(_animationSeconds, IsRadarPowered(static_cast<OutpostFrame>(_slice))));
    }
    if (_texture == TextureId::Wreck)
    {
      const XMINT2 offset = WholePixels(WorldToScreen(XMLoadFloat2(&WRECK_BEACON_OFFSET)));
      const XMINT2& beacon = PictureSize(TextureId::Beacon);
      AddPicture(TextureId::Beacon, static_cast<std::uint32_t>(ActiveBeaconFrame(_animationSeconds)),
                 {CENTER_X + offset.x - beacon.x / 2, CENTER_Y + offset.y - beacon.y / 2});
    }
    if (_lightsOn && description.isSurface)
    {
      const float reach = std::max(64.0F, static_cast<float>(std::max(size.x, size.y)) * 0.7F);
      m_lights.push_back({.position = {CENTER_X - reach * 0.35F, CENTER_Y + reach * 0.25F},
                          .reachPixels = reach,
                          .strength = 0.85F,
                          .color = {1.0F, 0.65F, 0.32F}});
    }
    AddBar({0, 0}, SCREEN_WIDTH, 32, PANEL_COLOR);
    AddTextCentered(Large(), std::format("MVP Art: {}", description.name), 5, TEXT_COLOR);
    AddTextCentered(Small(),
                    std::format("{} x {} | picture {} of {} | {}", size.x, size.y, _slice + 1, description.sliceCount,
                                description.isSurface ? "surface" : "plain color"),
                    21, QUEST_COLOR);
    AddBar({0, SCREEN_HEIGHT - 32}, SCREEN_WIDTH, 32, PANEL_COLOR);
    AddTextCentered(Small(), "Up/Down: texture    Left/Right: picture    Space: animate    L: light", SCREEN_HEIGHT - 25, TEXT_COLOR);
    AddTextCentered(Small(), "Home: fleet lineup    Esc: close    F11: display size", SCREEN_HEIGHT - 13, TEXT_COLOR);
    return Sprites();
  }

  std::span<const Sprite> BattleView::BuildArtLineup(bool _lightsOn)
  {
    Clear();
    m_lights.clear();
    m_camera = {};
    m_starCamera = {};
    m_isInRegion = true;
    m_shake = {};
    AddBackground();
    const auto show = [this](TextureId _texture, std::uint32_t _slice, const XMINT2& _center, std::string_view _name, std::int32_t _labelY)
    {
      const XMINT2& size = PictureSize(_texture);
      AddPicture(_texture, _slice, {_center.x - size.x / 2, _center.y - size.y / 2});
      AddText(Small(), _name, {_center.x - TextWidth(Small(), _name) / 2, _labelY}, TEXT_COLOR);
    };
    show(TextureId::Outpost, static_cast<std::uint32_t>(OutpostFrame::Supplied), {176, 108}, "Supplied outpost", 194);
    AddRadarDish({176, 108}, RADAR_DISH_FRAME_COUNT / 4U);
    show(TextureId::Freighter, 24, {465, 107}, "Supply freighter", 173);
    show(TextureId::Wren, 8, {66, 228}, "Wren", 265);
    show(TextureId::Ram, 8, {193, 228}, "Ram", 265);
    show(TextureId::Lurker, 8, {320, 228}, "Lurker", 265);
    show(TextureId::Scout, 8, {447, 228}, "Scout", 265);
    show(TextureId::EscapePod, 8, {574, 228}, "Escape pod", 265);
    show(TextureId::Beacon, 1, {113, 299}, "Beacon", 326);
    show(TextureId::CargoCrate, 0, {245, 299}, "Cargo", 326);
    show(TextureId::AccessCard, 0, {382, 299}, "Access card", 326);
    show(TextureId::WrenWreck, 8, {518, 299}, "Wren wreck", 326);
    if (_lightsOn)
    {
      m_lights.push_back({.position = {47.0F, 218.0F}, .reachPixels = 115.0F, .strength = 0.9F, .color = {1.0F, 0.65F, 0.32F}});
      m_lights.push_back({.position = {431.0F, 115.0F}, .reachPixels = 95.0F, .strength = 0.7F, .color = {0.32F, 0.85F, 1.0F}});
    }
    AddBar({0, 0}, SCREEN_WIDTH, 24, PANEL_COLOR);
    AddTextCentered(Large(), "MVP art | Native-scale fleet and props", 7, TEXT_COLOR);
    AddBar({0, SCREEN_HEIGHT - 21}, SCREEN_WIDTH, 21, PANEL_COLOR);
    AddTextCentered(Small(), "Up/Down: inspect textures    L: lights    Esc: close", SCREEN_HEIGHT - 15, QUEST_COLOR);
    return Sprites();
  }

  XMFLOAT2 BattleView::WorldBelow(const XMINT2& _scenePixel) const noexcept
  {
    const auto x = static_cast<float>(_scenePixel.x - CENTER_X + m_camera.x);
    const auto y = static_cast<float>(_scenePixel.y - CENTER_Y + m_camera.y);
    return {y + x / 2.0F, y - x / 2.0F};
  }

  void BattleView::SayNobodyIsThere() noexcept
  {
    constexpr float SAID_SECONDS = 2.5F;
    m_nobodySeconds = SAID_SECONDS;
  }

  void BattleView::SetHelm(bool _isAttacking, bool _isSteering, const Selection& _selection) noexcept
  {
    m_isAttacking = _isAttacking;
    m_isSteering = _isSteering;
    m_selection = _selection;
  }

  XMFLOAT2 BattleView::PlaceClicked(const XMINT2& _scenePixel) const noexcept
  {
    for (const EdgeArrow& arrow : m_arrows)
    {
      if (arrow.area.Contains(_scenePixel))
      {
        return arrow.place;
      }
    }
    return WorldBelow(_scenePixel);
  }

  XMINT2 BattleView::OnScreen(const XMFLOAT2& _world) const noexcept
  {
    const XMINT2 screen = WholePixels(WorldToScreen(XMLoadFloat2(&_world)));
    return {screen.x - m_camera.x + CENTER_X + m_shake.x, screen.y - m_camera.y + CENTER_Y + m_shake.y};
  }

  void BattleView::AddBackground(float _dustFraction)
  {
    m_stars.AddTo(*this, m_starCamera, m_hasLessMotion, _dustFraction);

    // Near enough to have a side for each part of the region. From the Warren only its edge is left.
    constexpr std::int32_t PLANET_SLOWNESS = 7;
    constexpr XMINT2 PLANET_AT_START{424, 250};
    if (m_isInRegion) // The planet belongs there.
    {
      AddPicture(TextureId::Planet, 0,
                 {PLANET_AT_START.x - m_camera.x / PLANET_SLOWNESS, PLANET_AT_START.y - m_camera.y / PLANET_SLOWNESS});
    }
  }

  void BattleView::AddGrid(const XMFLOAT2& _around)
  {
    // Faint, only near the ship, and only in a fight: there it shows how far away something is. At other times it would look like a floor.
    if (m_gridFraction <= 0.0F)
    {
      return;
    }
    constexpr float CELL_UNITS = 32.0F;
    constexpr float REACH_UNITS = 200.0F;
    constexpr float BRIGHTEST = 60.0F;
    constexpr std::int32_t REACH_CELLS = 7;
    const auto column = static_cast<std::int32_t>(std::floor(_around.x / CELL_UNITS));
    const auto row = static_cast<std::int32_t>(std::floor(_around.y / CELL_UNITS));
    for (std::int32_t i = column - REACH_CELLS; i <= column + REACH_CELLS; ++i)
    {
      for (std::int32_t j = row - REACH_CELLS; j <= row + REACH_CELLS; ++j)
      {
        const XMFLOAT2 top{static_cast<float>(i) * CELL_UNITS, static_cast<float>(j) * CELL_UNITS};
        const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&top), XMLoadFloat2(&_around));
        const float fade = 1.0F - XMVectorGetX(XMVector2Length(apart)) / REACH_UNITS;
        if (fade > 0.0F)
        {
          const XMINT2 corner = OnScreen(top);
          Add(GRID_CELL, {corner.x - GRID_CELL.width / 2, corner.y},
              {40, 170, 220, static_cast<std::uint8_t>(fade * BRIGHTEST * m_gridFraction)});
        }
      }
    }
  }

  void BattleView::AddObjects(const BattleSnapshot& _state)
  {
    constexpr float HIT_FLASH_SECONDS = 0.06F;
    struct Object
    {
      XMFLOAT2 position;
      TextureId texture;
      std::uint32_t slice;
      Look look = Look::Normal;
      FindSet fitted{}; // Of a Wren. Drawn on top of it.
      bool hasLamp = false;
    };
    std::vector<Object> objects;
    objects.reserve(m_rocks.size() + RAIDER_COUNT + MAX_COMMANDERS + FIND_COUNT + MOST_PILES + 5 + DRIFTING_WRECK_COUNT);
    const auto isOfWarren = [](const Rock& _rock) { return UnitsFromWarren(_rock.position) <= WARREN_UNITS; };
    const auto rocks = IsInRegion(_state) ? std::span<const Rock>(m_rocks) : std::span<const Rock>{};
    for (std::size_t i = 0; i < rocks.size(); ++i)
    {
      const Rock& rock = rocks[i];
      const std::uint32_t slice = RockSlice(rock, i, _state.elapsedSeconds);
      // The ice has the turn of one shape alone.
      objects.push_back(rock.isIce ? Object{rock.position, TextureId::Ice, slice % ROCK_ROTATION_FRAME_COUNT}
                                   : Object{rock.position, TextureId::Rock, slice, isOfWarren(rock) ? Look::Warren : Look::Normal});
    }
    if (_state.scenario == Scenario::Salvage && IsInRegion(_state))
    {
      objects.push_back({OUTPOST_PLACE, TextureId::Outpost, static_cast<std::uint32_t>(FrameOfOutpost(_state, m_fullPowerSeconds))});
      for (const PartPile& pile : _state.piles)
      {
        objects.push_back({pile.position, TextureId::CargoCrate, 1});
      }
      if (_state.story.caller == CallerState::Floating)
      {
        objects.push_back({_state.callerPlace, TextureId::CargoCrate, 0, Look::Theirs});
      }
      objects.push_back({WRECK_PLACE, TextureId::Wreck, WreckAnimationSlice(TextureId::Wreck, 0, _state.elapsedSeconds)});
      const XMFLOAT2 buoy{WRECK_PLACE.x + WRECK_BEACON_OFFSET.x, WRECK_PLACE.y + WRECK_BEACON_OFFSET.y};
      objects.push_back({buoy, TextureId::Beacon, static_cast<std::uint32_t>(ActiveBeaconFrame(_state.elapsedSeconds))});
      const auto drifting = [&](DriftingWreck _wreck, TextureId _texture, float _turnSeconds)
      {
        const std::uint32_t facing = FacingOf(std::fmod(_state.elapsedSeconds / _turnSeconds, 1.0F) * XM_2PI);
        objects.push_back({DRIFTING_WRECK_PLACES[static_cast<std::size_t>(_wreck)], _texture,
                           WreckAnimationSlice(_texture, facing, _state.elapsedSeconds)});
      };
      drifting(DriftingWreck::Wren, TextureId::WrenWreck, 11.0F); // These two tumble, and the courier does not.
      drifting(DriftingWreck::Ram, TextureId::RamWreck, -15.0F);
      if (_state.courier.state == CourierState::Leaving)
      {
        objects.push_back({_state.courier.position, TextureId::Courier,
                           ShipAnimationSlice(FacingOf(_state.courier.headingRadians), _state.elapsedSeconds, true)});
      }
      else if (_state.courier.state != CourierState::Nowhere)
      {
        objects.push_back({_state.courier.position, TextureId::CourierWreck,
                           WreckAnimationSlice(TextureId::CourierWreck, FacingOf(_state.courier.headingRadians), _state.elapsedSeconds)});
      }
      for (const XMFLOAT2& crate : HOARD_CRATES)
      {
        objects.push_back({.position = crate, .texture = TextureId::CargoCrate, .slice = 1, .look = Look::Warren, .hasLamp = true});
      }
      if (_state.story.power == Power::Emergency)
      {
        objects.push_back({BREAKER_PLACE, TextureId::CargoCrate, 0, Look::Wanted});
      }
      for (std::uint32_t i = 0; i < FIND_COUNT; ++i)
      {
        if (_state.finds[i].state == FindState::Floating)
        {
          objects.push_back({_state.finds[i].position, TextureId::Finds, i});
        }
      }
    }
    for (std::size_t i = 0; i < _state.contacts.size(); ++i)
    {
      const Contact& contact = _state.contacts[i];
      if (contact.state == ContactState::Seen)
      {
        const TextureId texture = contact.kind == RaiderKind::Ram ? TextureId::Ram : TextureId::Lurker;
        const bool isHit = contact.sinceHitSeconds < HIT_FLASH_SECONDS;
        const float phaseSeconds = 0.37F * static_cast<float>(i + 1U);
        const std::uint32_t slice =
          ShipAnimationSlice(FacingOf(contact.headingRadians), _state.elapsedSeconds + phaseSeconds, contact.isThrusting);
        objects.push_back({contact.position, texture, slice, isHit ? Look::Hit : Look::Normal});
      }
    }
    for (std::size_t i = 0; i < _state.friends.size(); ++i)
    {
      // The same ship in other colors, so that nobody takes it for their own. Its engine and lamps have their own phase.
      const Friend& other = _state.friends[i];
      const float phaseSeconds = 0.83F + 0.41F * static_cast<float>(i);
      const std::uint32_t slice =
        ShipAnimationSlice(FacingOf(other.headingRadians), _state.elapsedSeconds + phaseSeconds, other.isThrusting);
      objects.push_back({other.position, other.isPod ? TextureId::EscapePod : TextureOf(other.kind), slice, Look::Friend, other.fitted});
    }
    if (_state.outcome != Outcome::Lost)
    {
      const CombatShip& ship = _state.ship;
      const std::uint32_t slice =
        ShipAnimationSlice(FacingOf(ship.flight.headingRadians), _state.elapsedSeconds, ship.flight.isThrusting, ship.burstSeconds > 0.0F);
      objects.push_back({ship.flight.position, ship.isPod ? TextureId::EscapePod : TextureOf(ship.kind), slice, Look::Normal, ship.fitted});
    }

    // What is nearer to the viewer is drawn later.
    std::ranges::sort(objects, {}, [](const Object& _object) { return _object.position.x + _object.position.y; });
    for (const Object& object : objects)
    {
      const XMINT2& size = PictureSize(object.texture);
      const XMINT2 center = OnScreen(object.position);
      const XMINT2 topLeft{center.x - size.x / 2, center.y - size.y / 2};
      AddPicture(object.texture, object.slice, topLeft, object.look);
      if (object.texture == TextureId::Outpost)
      {
        AddRadarDish(center, RadarDishSlice(_state.elapsedSeconds, IsRadarPowered(static_cast<OutpostFrame>(object.slice))));
        AddArmLamps(_state, center);
      }
      if (object.hasLamp)
      {
        AddBar({center.x, center.y - LAMP_HEIGHT}, 1, LAMP_HEIGHT - 4, EMPTY_BAR_COLOR); // The pole it stands on.
        AddBar({center.x - 1, center.y - LAMP_HEIGHT - 2}, 3, 2, ENEMY_COLOR);
      }
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const auto kind = static_cast<FindKind>(i);
        if (object.fitted.Has(kind))
        {
          AddPicture(TextureId::WrenFits, FitSlice(kind, object.slice % static_cast<std::uint32_t>(FACING_COUNT)), topLeft, object.look);
        }
      }
    }
  }

  void BattleView::AddCharges(const BattleSnapshot& _state)
  {
    // Each kind shows on its own body how far it is, as a second sign beside the bar below it.
    for (const Contact& contact : _state.contacts)
    {
      if (contact.state != ContactState::Seen || contact.castFraction <= 0.0F)
      {
        continue;
      }
      const auto facing = static_cast<float>(FacingOf(contact.headingRadians)); // As the picture is, and not as the ship is.
      const XMVECTOR along = DirectionOf(facing * XM_2PI / static_cast<float>(FACING_COUNT));
      const XMVECTOR across = XMVector2Orthogonal(along);
      const auto light = [&](float _along, float _across, std::int32_t _height)
      {
        XMFLOAT2 place;
        XMStoreFloat2(
          &place, XMVectorAdd(XMLoadFloat2(&contact.position), XMVectorAdd(XMVectorScale(along, _along), XMVectorScale(across, _across))));
        const XMINT2 pixel = OnScreen(place);
        AddBar({pixel.x, pixel.y - _height}, 2, 1, HOT_COLOR);
      };
      if (contact.kind == RaiderKind::Lurker) // The slit on its back, from the stern to the nose.
      {
        constexpr int LENGTH = 19;
        for (int i = 0; i < static_cast<int>(std::ceil(contact.castFraction * static_cast<float>(LENGTH))); ++i)
        {
          light(-11.0F + static_cast<float>(i), 0.0F, 7);
        }
      }
      else if (contact.kind == RaiderKind::Ram) // The three ribs on its back, one after the other.
      {
        constexpr int RIB_COUNT = 3;
        for (int rib = 0; rib < std::min(1 + static_cast<int>(contact.castFraction * static_cast<float>(RIB_COUNT)), RIB_COUNT); ++rib)
        {
          for (int i = -4; i <= 4; ++i)
          {
            light(-12.8F + 3.2F * static_cast<float>(rib), static_cast<float>(i), 9);
          }
        }
      }
    }
  }

  bool BattleView::FetchesHeatStore(const BattleSnapshot& _state) const noexcept
  {
    return IsHeatStoreAtHome(_state) && m_visitsAtCourier == std::optional{_state.hangarVisits};
  }

  void BattleView::AddSeenRing(const BattleSnapshot& _state)
  {
    if (!_state.ship.isTowing || !IsInRegion(_state))
    {
      return;
    }
    constexpr float UNITS_BETWEEN_DOTS = 5.0F;
    const float radius = _state.ship.SeenFromUnits();
    const Tint color = _state.ship.ShownHeat() == HeatState::Cold ? SHIELD_COLOR : HOT_COLOR;
    const auto count = static_cast<std::uint32_t>(std::lround(XM_2PI * radius / UNITS_BETWEEN_DOTS));
    const XMVECTOR middle = XMLoadFloat2(&_state.ship.flight.position);
    for (std::uint32_t i = 0; i < count; ++i)
    {
      constexpr std::uint32_t GAP = 3; // Every third dot is missing.
      if (i % GAP != 0)
      {
        XMFLOAT2 place;
        const float radians = XM_2PI * static_cast<float>(i) / static_cast<float>(count);
        XMStoreFloat2(&place, XMVectorMultiplyAdd(DirectionOf(radians), XMVectorReplicate(radius), middle));
        AddBar(OnScreen(place), 2, 1, color);
      }
    }
  }

  void BattleView::AddCable(const BattleSnapshot& _state)
  {
    if (_state.courier.state != CourierState::Towed || !IsInRegion(_state))
    {
      return;
    }
    constexpr std::int32_t LINK_COUNT = 40;
    constexpr float SAG_PIXELS = 6.0F;
    constexpr float FROM_SHIP = 0.16F; // It begins behind the engines, and not in the middle of the ship.
    constexpr float TO_COURIER = 0.84F;
    const XMINT2 from = OnScreen(_state.ship.flight.position);
    const XMINT2 to = OnScreen(_state.courier.position);
    for (std::int32_t i = 0; i <= LINK_COUNT; ++i)
    {
      const float part = static_cast<float>(i) / static_cast<float>(LINK_COUNT);
      const float along = FROM_SHIP + (TO_COURIER - FROM_SHIP) * part;
      const float sag = 4.0F * part * (1.0F - part) * SAG_PIXELS;
      AddBar({from.x + WholePixel(static_cast<float>(to.x - from.x) * along),
              from.y + WholePixel(static_cast<float>(to.y - from.y) * along + sag)},
             2, 1, QUIET_TEXT_COLOR);
    }
  }

  void BattleView::AddWreckNames(const BattleSnapshot& _state)
  {
    if (!IsAtWrecks(_state))
    {
      return;
    }
    for (std::size_t i = 0; i < DRIFTING_WRECK_COUNT; ++i)
    {
      const bool isSelected = m_selection.Kind() == SelectedKind::DriftingWreck && m_selection.Index() == i;
      const XMFLOAT2 there = PlaceFromShip(_state, DRIFTING_WRECK_PLACES[i]);
      const std::string_view name = TextOf(TextId::CourierWreck);
      if (!AddEdgeArrow(_state, there, name, Mark::Task, isSelected ? QUEST_COLOR : QUIET_TEXT_COLOR))
      {
        continue;
      }
      const XMINT2 place = OnScreen(there);
      AddText(Small(), name, {place.x - TextWidth(Small(), name) / 2, place.y - 46}, isSelected ? QUEST_COLOR : TEXT_COLOR);
      if ((m_wrecksLookedAt & (1U << i)) != 0)
      {
        const bool isCourier = i == static_cast<std::size_t>(DriftingWreck::Courier);
        const std::string_view how = TextOf(isCourier ? TextId::CourierStraight : TextId::CourierTumbles);
        AddText(Small(), how, {place.x - TextWidth(Small(), how) / 2, place.y - 37}, isSelected ? QUEST_COLOR : QUIET_TEXT_COLOR);
      }
      if (isSelected)
      {
        AddCorners(place, {40, 27}, QUEST_COLOR);
      }
    }
  }

  void BattleView::AddHoard(const BattleSnapshot& _state)
  {
    const StoryStep step = StepOf(_state.story);
    if (!HasSalvage(_state.scenario) || !IsInRegion(_state) || step < StoryStep::Open || step > StoryStep::TakeKey)
    {
      return; // The key is somewhere else, or nobody knows that there is one.
    }
    // A key of brass, large enough to see what it is. A card would look like a phone.
    constexpr Tint DARK{96, 66, 20, 255};
    constexpr Tint GOLD{255, 206, 84, 255};
    constexpr Tint LIGHT{255, 240, 180, 255};
    struct Part
    {
      XMINT2 topLeft;
      XMINT2 size;
      Tint tint;
    };
    constexpr std::array<Part, 12> KEY{{{{-13, -6}, {11, 12}, DARK},
                                        {{-12, -5}, {9, 10}, GOLD},
                                        {{-10, -3}, {5, 6}, DARK},
                                        {{-3, -2}, {17, 5}, DARK},
                                        {{-3, -1}, {16, 3}, GOLD},
                                        {{6, 2}, {4, 5}, DARK},
                                        {{7, 2}, {2, 4}, GOLD},
                                        {{11, 2}, {4, 6}, DARK},
                                        {{12, 2}, {2, 5}, GOLD},
                                        {{-11, -5}, {7, 1}, LIGHT},
                                        {{-2, -1}, {14, 1}, LIGHT},
                                        {{-12, -4}, {1, 7}, LIGHT}}};
    const XMINT2 place = OnScreen(KEY_PLACE);
    for (const Part& part : KEY)
    {
      AddBar({place.x + part.topLeft.x, place.y + part.topLeft.y}, part.size.x, part.size.y, part.tint);
    }
  }

  void BattleView::AddIceCut(const BattleSnapshot& _state)
  {
    if (!IsAtIce(_state))
    {
      return;
    }
    constexpr std::int32_t LABEL_ABOVE = 44;
    const XMINT2 ice = OnScreen(PlaceFromShip(_state, ICE_PLACE));
    const std::string_view name = TextOf(TextId::RepairIce);
    AddText(Small(), name, {ice.x - TextWidth(Small(), name) / 2, ice.y - LABEL_ABOVE}, QUEST_COLOR);
    AddCorners(ice, {46, 34}, QUEST_COLOR);
    const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&ICE_PLACE), XMLoadFloat2(&_state.ship.flight.position));
    if (_state.workFraction <= 0.0F || XMVectorGetX(XMVector2Length(apart)) > ICE_REACH_UNITS)
    {
      return;
    }
    // The cable glows from the ship to the side of the rock, and chips fly off where it cuts.
    constexpr std::int32_t LINK_COUNT = 20;
    constexpr std::int32_t FIRST_LINK = 7;
    constexpr Tint GLOW{190, 232, 255, 255};
    constexpr Tint CHIP{214, 240, 255, 255};
    const XMINT2 ship = OnScreen(_state.ship.flight.position);
    const XMINT2 cut{ice.x + (ship.x - ice.x) * 2 / 5, ice.y + (ship.y - ice.y) * 2 / 5};
    for (std::int32_t i = FIRST_LINK; i <= LINK_COUNT; ++i)
    {
      AddBar({ship.x + (cut.x - ship.x) * i / LINK_COUNT, ship.y + (cut.y - ship.y) * i / LINK_COUNT}, 3, 1, GLOW);
    }
    constexpr std::uint32_t CHIP_COUNT = 9;
    constexpr float CHIPS_PER_SECOND = 8.0F;
    RandomSequence random(static_cast<std::uint32_t>(_state.elapsedSeconds * CHIPS_PER_SECOND));
    for (std::uint32_t i = 0; i < CHIP_COUNT; ++i)
    {
      const auto x = WholePixel(random.Between(-14.0F, 14.0F));
      const auto y = WholePixel(random.Between(-12.0F, 12.0F));
      const std::int32_t size = 1 + static_cast<std::int32_t>(i % 2);
      AddBar({cut.x + x, cut.y + y}, size, size, CHIP);
    }
  }

  void BattleView::AddRepairList(const BattleSnapshot& _state)
  {
    if (!HasWreckAtHome(_state.story) || !_state.story.secondShip.IsInWork() || _state.ship.isPod)
    {
      return;
    }
    AddBar({0, REPAIR_LIST_TOP}, REPAIR_LIST_WIDTH, m_lockerBottom - REPAIR_LIST_TOP, PANEL_COLOR);
    std::int32_t y = REPAIR_LIST_TOP + 4;
    for (const RepairRow& row : RepairRows(_state))
    {
      if (row.isDone)
      {
        continue;
      }
      AddText(Small(), row.thing, {HOLD_LEFT, y}, row.isEnough ? HULL_COLOR : TEXT_COLOR);
      AddTextRight(Small(), row.count, {REPAIR_LIST_WIDTH - HOLD_LEFT, y}, row.isEnough ? HULL_COLOR : QUIET_TEXT_COLOR);
      y += HOLD_LINE_HEIGHT;
    }
  }

  void BattleView::AddWaysToChoose(const BattleSnapshot& _state)
  {
    for (const WayToChoose& way : WaysToChoose(_state))
    {
      if (!AddEdgeArrow(_state, way.place, way.name, Mark::Task, QUEST_COLOR))
      {
        continue;
      }
      const XMINT2 place = OnScreen(way.place);
      AddPart(TextureId::MvpUi, 0, QUEST_ICON, {place.x - ICON_PIXELS / 2, place.y - 24});
      AddText(Large(), way.name, {place.x - TextWidth(Large(), way.name) / 2, place.y - 4}, QUEST_COLOR);
      AddText(Small(), way.what, {place.x - TextWidth(Small(), way.what) / 2, place.y + 9}, TEXT_COLOR);
    }
  }

  void BattleView::AddRadarDish(const XMINT2& _outpostCenter, std::uint32_t _slice)
  {
    const XMINT2& size = PictureSize(TextureId::RadarDish);
    AddPicture(TextureId::RadarDish, _slice,
               {_outpostCenter.x + RADAR_ROOF_OFFSET_PIXELS.x - size.x / 2, _outpostCenter.y + RADAR_ROOF_OFFSET_PIXELS.y - size.y / 2});
  }

  void BattleView::AddQuad(const std::array<XMINT2, 4>& _corners, Tint _fill, Tint _edge)
  {
    // Row by row, because everything on the screen is a rectangle. The corners go around, and the shape has no dents.
    const auto [highest, lowest] = std::ranges::minmax(_corners, {}, &XMINT2::y);
    for (std::int32_t y = std::max(highest.y, 0); y <= std::min(lowest.y, SCREEN_HEIGHT - 1); ++y)
    {
      std::int32_t left = SCREEN_WIDTH;
      std::int32_t right = -1;
      for (std::size_t i = 0; i < _corners.size(); ++i)
      {
        const XMINT2& a = _corners[i];
        const XMINT2& b = _corners[(i + 1) % _corners.size()];
        if (y < std::min(a.y, b.y) || y > std::max(a.y, b.y))
        {
          continue;
        }
        const std::int32_t x = a.y == b.y ? a.x : a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
        left = std::min({left, x, a.y == b.y ? b.x : x});
        right = std::max({right, x, a.y == b.y ? b.x : x});
      }
      left = std::max(left, 0);
      right = std::min(right, SCREEN_WIDTH - 1);
      if (left <= right)
      {
        AddBar({left, y}, right - left + 1, 1, _fill);
        AddBar({left, y}, 1, 1, _edge);
        AddBar({right, y}, 1, 1, _edge);
      }
    }
  }

  void BattleView::AddMarks(const BattleSnapshot& _state)
  {
    constexpr Tint FILL{240, 78, 66, 60};
    constexpr Tint FULL{240, 78, 66, 90};
    for (const DangerMark& mark : _state.marks)
    {
      const XMVECTOR from = XMLoadFloat2(&mark.from);
      const XMVECTOR along = DirectionOf(mark.headingRadians);
      const XMVECTOR aside = XMVectorScale(XMVector2Orthogonal(along), mark.halfWidthUnits);
      const auto cornersUpTo = [&](float _lengthUnits)
      {
        const XMVECTOR end = XMVectorMultiplyAdd(along, XMVectorReplicate(_lengthUnits), from);
        const std::array<XMVECTOR, 4> places{XMVectorAdd(from, aside), XMVectorAdd(end, aside), XMVectorSubtract(end, aside),
                                             XMVectorSubtract(from, aside)};
        std::array<XMINT2, 4> corners{};
        for (std::size_t i = 0; i < corners.size(); ++i)
        {
          XMFLOAT2 place;
          XMStoreFloat2(&place, places[i]);
          corners[i] = OnScreen(place);
        }
        return corners;
      };
      AddQuad(cornersUpTo(mark.lengthUnits), FILL, ENEMY_COLOR);
      AddQuad(cornersUpTo(mark.lengthUnits * mark.progress), FULL, ENEMY_COLOR); // It fills up. Full means now.
    }
  }

  void BattleView::AddShots(const BattleSnapshot& _state)
  {
    struct Look
    {
      Tint tint;
      std::int32_t size;
      std::int32_t trailLength;
      float trailSeconds; // Between two points of the trail.
    };
    constexpr std::array<Look, 4> LOOKS{{
      {QUEST_COLOR, 2, 5, 0.004F},
      {SCANNER_COLOR, 3, 22, 0.004F},
      {HOT_COLOR, 3, 9, 0.014F},
      {ENEMY_COLOR, 2, 6, 0.006F},
    }};
    for (const Shot& shot : _state.shots)
    {
      const Look& look = LOOKS[static_cast<std::size_t>(shot.kind)];
      const auto pointBack = [&](float _seconds)
      {
        XMFLOAT2 point;
        XMStoreFloat2(&point,
                      XMVectorMultiplyAdd(XMLoadFloat2(&shot.velocity), XMVectorReplicate(-_seconds), XMLoadFloat2(&shot.position)));
        return OnScreen(point);
      };
      // From the end to the front, so that the bright head lies on top. The last half is thin.
      for (std::int32_t i = look.trailLength - 1; i >= 0; --i)
      {
        const XMINT2 pixel = pointBack(look.trailSeconds * static_cast<float>(i));
        const std::int32_t size = i * 2 >= look.trailLength ? std::max(1, look.size - 1) : look.size;
        AddBar({pixel.x - size / 2, pixel.y - size / 2}, size, size, i < 2 ? TEXT_COLOR : look.tint);
      }
      constexpr float MUZZLE_SECONDS = 0.05F;
      if (shot.ageSeconds < MUZZLE_SECONDS)
      {
        AddMuzzleFlash(*this, pointBack(shot.ageSeconds));
      }
    }

    const XMINT2 ship = OnScreen(_state.ship.flight.position);
    for (const Burst& burst : _state.bursts)
    {
      const XMINT2 center = OnScreen(burst.position);
      const XMFLOAT2 apart{static_cast<float>(center.x - ship.x), static_cast<float>(center.y - ship.y)};
      // Away from the own ship: along the shot when it hit another, and off the hull when it hit us. What is big flies everywhere.
      constexpr float LARGEST_DIRECTED_UNITS = 20.0F;
      const bool isDirected = burst.radiusUnits < LARGEST_DIRECTED_UNITS && std::abs(apart.x) + std::abs(apart.y) > 4.0F;
      const std::optional<float> direction = isDirected ? std::optional{std::atan2(apart.y, apart.x)} : std::nullopt;
      AddImpact(*this, center, burst.radiusUnits, std::min(burst.ageSeconds / BURST_SECONDS, 1.0F), direction, m_hasLessMotion);
    }
  }

  void BattleView::AddLight(const XMFLOAT2& _place, float _reachPixels, float _strength, Tint _color)
  {
    constexpr float FULL = 255.0F;
    const XMINT2 pixel = OnScreen(_place);
    const auto reach = static_cast<std::int32_t>(_reachPixels);
    if (pixel.x > -reach && pixel.x < SCREEN_WIDTH + reach && pixel.y > -reach && pixel.y < SCREEN_HEIGHT + reach)
    {
      m_lights.push_back({.position = {static_cast<float>(pixel.x), static_cast<float>(pixel.y)},
                          .reachPixels = _reachPixels,
                          .strength = _strength,
                          .color = {static_cast<float>(_color.red) / FULL, static_cast<float>(_color.green) / FULL,
                                    static_cast<float>(_color.blue) / FULL}});
    }
  }

  void BattleView::AddLights(const BattleSnapshot& _state)
  {
    // The renderer drops what is too much, so the biggest come first: explosions, and then the shots.
    constexpr Tint FIRE_COLOR{255, 190, 96, 255};
    constexpr float REACH_AT_LEAST = 34.0F;
    constexpr float REACH_PER_UNIT = 4.0F;
    m_lights.clear();
    for (const Burst& burst : _state.bursts)
    {
      const float left = 1.0F - std::min(burst.ageSeconds / BURST_SECONDS, 1.0F);
      AddLight(burst.position, REACH_AT_LEAST + burst.radiusUnits * REACH_PER_UNIT, 1.3F * left, FIRE_COLOR);
    }
    std::ranges::sort(m_lights, std::greater{}, &Light::reachPixels);

    struct Look
    {
      Tint color;
      float reachPixels;
      float strength;
    };
    constexpr std::array<Look, 4> LOOKS{{
      {QUEST_COLOR, 36.0F, 0.6F},
      {SCANNER_COLOR, 80.0F, 1.0F},
      {HOT_COLOR, 60.0F, 0.9F},
      {ENEMY_COLOR, 40.0F, 0.7F},
    }};
    for (const Shot& shot : _state.shots)
    {
      const Look& look = LOOKS[static_cast<std::size_t>(shot.kind)];
      AddLight(shot.position, look.reachPixels, look.strength, look.color);
    }
    if (HasSalvage(_state.scenario) && IsInRegion(_state))
    {
      constexpr XMFLOAT2 ABOVE_HANGAR{-55.0F, -55.0F};
      const OutpostFrame frame = FrameOfOutpost(_state, m_fullPowerSeconds);
      const bool isOneRedLamp = frame == OutpostFrame::EmergencyFirstLamp || frame == OutpostFrame::FullPowerFirstLamp;
      if (frame == OutpostFrame::EmergencyHangar || isOneRedLamp)
      {
        AddLight(ABOVE_HANGAR, 110.0F, isOneRedLamp ? 0.3F : 0.5F, ENEMY_COLOR);
      }
      for (const XMFLOAT2& crate : HOARD_CRATES)
      {
        AddLight(crate, 150.0F, 0.5F, ENEMY_COLOR);
      }
    }
  }

  bool BattleView::AddEdgeArrow(const BattleSnapshot& _state, const XMFLOAT2& _place, std::string_view _name, Mark _mark, Tint _tint)
  {
    constexpr std::int32_t MARGIN = 14;
    const std::int32_t middleY = (m_arrowBottom + m_arrowTop) / 2;
    const XMINT2 pixel = OnScreen(_place);
    if (pixel.x >= MARGIN && pixel.x < SCREEN_WIDTH - MARGIN && pixel.y >= m_arrowTop && pixel.y < m_arrowBottom &&
        std::ranges::none_of(m_arrowObstacles, [&](const ScreenArea& _other) { return _other.Contains(pixel); }))
    {
      return true;
    }

    const std::string label =
      FillText(TextOf(TextId::PlaceLabel),
               {{"name", std::string(_name)}, {"range", DistanceText(_state.ship.flight.position, _place, _mark == Mark::LostRaider)}});

    // Where the line from the middle of the picture crosses the edge. Stacking arrows never changes the direction they point.
    const auto dx = static_cast<float>(pixel.x - CENTER_X);
    const auto dy = static_cast<float>(pixel.y - middleY);
    constexpr float HALF_WIDTH = static_cast<float>(CENTER_X - MARGIN);
    const auto halfHeight = static_cast<float>(middleY - m_arrowTop);
    const float shrink = std::min(HALF_WIDTH / std::max(std::abs(dx), 1.0F), halfHeight / std::max(std::abs(dy), 1.0F));
    constexpr float ARROWS_PER_RADIAN = static_cast<float>(ARROW_COUNT) / XM_2PI;
    SpriteRect arrow = ARROW_FIRST;
    arrow.x += Wrap(WholePixel(std::atan2(dy, dx) * ARROWS_PER_RADIAN), ARROW_COUNT) * arrow.width;
    XMINT2 edge{CENTER_X + WholePixel(dx * shrink), middleY + WholePixel(dy * shrink)};

    constexpr std::int32_t SHAPE_ROOM = 10;
    constexpr std::int32_t ARROW_GAP = 10;
    constexpr std::int32_t HALF_HEIGHT = 8; // Includes the arrow and the shadow of the letters.
    const std::int32_t labelWidth = TextWidth(Small(), label);
    const bool isRight = edge.x > CENTER_X;
    const auto areaAt = [&](const XMINT2& _center)
    {
      const std::int32_t left = isRight ? _center.x - ARROW_GAP - SHAPE_ROOM - labelWidth - 1 : _center.x - HALF_HEIGHT;
      const std::int32_t right = isRight ? _center.x + HALF_HEIGHT : _center.x + ARROW_GAP + SHAPE_ROOM + labelWidth + 2;
      return ScreenArea{{left, _center.y - HALF_HEIGHT}, {right - left, 2 * HALF_HEIGHT}};
    };
    const ScreenArea wanted = areaAt(edge);
    edge.x += std::max(0, -wanted.topLeft.x) - std::max(0, wanted.Right() - SCREEN_WIDTH);

    // Give each complete arrow a place of its own. Pack in either direction, keeping it inside the same safe bounds.
    std::int32_t top = m_arrowTop + HALF_HEIGHT;
    std::int32_t bottom = m_arrowBottom - HALF_HEIGHT;
    constexpr std::int32_t GROWTH_RIGHT = 160;
    const ScreenArea side = areaAt(edge);
    if (side.topLeft.x < HOLD_WIDTH && m_lockerBottom > 0)
    {
      top = std::max(top, m_lockerBottom + HALF_HEIGHT);
    }
    if (side.topLeft.x < GROWTH_RIGHT)
    {
      bottom = std::min(bottom, GrowthTop() - HALF_HEIGHT);
    }
    std::optional<std::int32_t> nearest;
    for (std::int32_t y = top; y <= bottom; ++y)
    {
      const ScreenArea area = areaAt({edge.x, y});
      const bool isFree = std::ranges::none_of(m_arrows, [&](const EdgeArrow& _other) { return Overlaps(area, _other.area); }) &&
                          std::ranges::none_of(m_arrowObstacles, [&](const ScreenArea& _other) { return Overlaps(area, _other); });
      if (isFree && (!nearest.has_value() || std::abs(y - edge.y) < std::abs(*nearest - edge.y)))
      {
        nearest = y;
      }
    }
    if (!nearest.has_value())
    {
      return false; // The edge is full. An overlapping arrow would lead to the wrong place when clicked.
    }

    edge.y = *nearest;
    AddCentered(arrow, edge, _tint);
    const std::int32_t nameX = isRight ? edge.x - ARROW_GAP - SHAPE_ROOM - labelWidth : edge.x + ARROW_GAP + SHAPE_ROOM;
    AddMark({isRight ? edge.x - ARROW_GAP - 7 : edge.x + ARROW_GAP, edge.y - 4}, _mark, _tint);
    AddText(Small(), label, {nameX, edge.y - 3}, _tint);
    m_arrows.push_back({areaAt(edge), _place});
    return false;
  }

  void BattleView::AddShape(const XMINT2& _topLeft, std::span<const std::uint8_t> _rows, Tint _tint)
  {
    const auto width = static_cast<std::int32_t>(_rows.size());
    for (std::size_t row = 0; row < _rows.size(); ++row)
    {
      const std::int32_t y = _topLeft.y + static_cast<std::int32_t>(row);
      for (std::int32_t x = 0; x < width; ++x)
      {
        std::int32_t length = 0; // Of the pixels that hang together.
        while (x + length < width && ((_rows[row] >> (width - 1 - x - length)) & 1) != 0)
        {
          ++length;
        }
        if (length > 0)
        {
          AddBar({_topLeft.x + x, y}, length, 1, _tint);
          x += length;
        }
      }
    }
  }

  void BattleView::AddContact(const BattleSnapshot& _state, std::size_t _index)
  {
    const Contact& contact = _state.contacts[_index];
    if (contact.state == ContactState::Unknown || contact.state == ContactState::Destroyed)
    {
      return;
    }
    // The first one is a Raider and no more. That there are kinds of them comes with the second.
    const bool isNamed = !HasSalvage(_state.scenario) || StepOf(_state.story) >= StoryStep::Open;
    const std::string_view name = isNamed ? std::string_view(TextOf(contact.kind).name) : TextOf(TextId::EveningRaiderName);
    const bool isSeen = contact.state == ContactState::Seen;
    const Tint tint = isSeen ? ENEMY_COLOR : WARM_COLOR;
    const XMINT2 place = OnScreen(contact.position);

    if (!AddEdgeArrow(_state, contact.position, contact.state == ContactState::Trace ? TextOf(TextId::ContactHeat) : name,
                      isSeen ? Mark::Raider : Mark::LostRaider, tint))
    {
      return;
    }
    if (!isSeen)
    {
      // Something warm behind this rock, or the last place it was seen.
      const bool isTrace = contact.state == ContactState::Trace;
      if (!isTrace || IsBlinkOn(_state.elapsedSeconds, 2.0F))
      {
        AddText(Large(), "?", {place.x - 2, place.y - 4}, tint);
      }
      const std::string_view text = TextOf(isTrace ? TextId::ContactHeat : TextId::ContactLastSeen);
      AddText(Small(), text, {place.x - TextWidth(Small(), text) / 2, place.y + 8}, tint);
      return;
    }

    // Its name and its hull above it.
    constexpr std::int32_t HALF = 24;
    constexpr std::int32_t BAR_WIDTH = 2 * HALF + 1;
    const std::int32_t top = place.y - HALF - 8;
    // While it is open or calls, that word blinks in place of the name. Beside each other they do not fit.
    const bool showsWord = (contact.isOpen || contact.isCalling) && IsBlinkOn(_state.elapsedSeconds, 5.0F);
    if (showsWord)
    {
      AddText(Large(), TextOf(contact.isOpen ? TextId::ContactOpen : TextId::ContactCalls), {place.x - HALF, top - 9}, QUEST_COLOR);
    }
    else
    {
      AddMark({place.x - HALF, top - 8}, Mark::Raider, ENEMY_COLOR);
      // Where two of them meet, only the selected one keeps its name.
      const std::uint8_t selected = m_selection.ContactIndex();
      const XMINT2 other = selected < RAIDER_COUNT ? OnScreen(_state.contacts[selected].position) : XMINT2{};
      const bool isCrowded = selected < RAIDER_COUNT && selected != _index && _state.contacts[selected].state == ContactState::Seen &&
                             std::abs(other.x - place.x) < 72 && std::abs(other.y - place.y) < 30;
      if (!isCrowded)
      {
        AddText(Small(), name, {place.x - HALF + 10, top - 7}, TEXT_COLOR);
      }
    }
    // Its level beside the hull, so that whoever looks for somebody to fight sees it without selecting them.
    AddTextRight(Small(), std::format("{}", contact.level), {place.x - HALF - 2, top - 1}, QUEST_COLOR);
    AddNotice(contact, {place.x - HALF, place.y + HALF + 2}, _state.elapsedSeconds);
    AddBar({place.x - HALF, top}, BAR_WIDTH, 3, EMPTY_BAR_COLOR);
    AddBar({place.x - HALF, top}, WholePixel(contact.hullFraction * static_cast<float>(BAR_WIDTH)), 3, ENEMY_COLOR);

    std::int32_t below = place.y + HALF + (contact.noticeFraction > 0.0F && contact.noticeFraction < 1.0F ? 18 : 6);
    const auto addBelow = [&](std::string_view _text, Tint _tint)
    {
      AddText(Small(), _text, {place.x - TextWidth(Small(), _text) / 2, below}, _tint);
      below += HOLD_LINE_HEIGHT;
    };
    if (!contact.cargo.IsEmpty() && contact.castFraction <= 0.0F) // The attack is written there too, and matters more.
    {
      const bool isWanted = IsAnyOf(contact.cargo, PartsToFind(_state));
      addBelow(FillText(TextOf(TextId::RepairCarries), {{"parts", TextOf(contact.cargo)}}), isWanted ? QUEST_COLOR : QUIET_TEXT_COLOR);
    }
    if (contact.wouldBringOthers && m_selection.ContactIndex() == _index && contact.castFraction <= 0.0F && !m_selection.ShowsDetails())
    {
      addBelow(TextOf(TextId::TargetWouldCall), ENEMY_COLOR); // This must be known before the first shot, also without C.
    }
    if (contact.isFooled)
    {
      addBelow(TextOf(TextId::RepairFooled), QUIET_TEXT_COLOR);
    }
  }

  void BattleView::NoteHits(const BattleSnapshot& _state, float _frameSeconds)
  {
    constexpr float NUMBER_SECONDS = 0.9F;
    for (HitNumber& number : m_hitNumbers)
    {
      number.ageSeconds += _frameSeconds;
    }
    std::erase_if(m_hitNumbers, [](const HitNumber& _number) { return _number.ageSeconds > NUMBER_SECONDS; });
    m_victorySeconds = _state.isDocked ? 0.0F : std::max(0.0F, m_victorySeconds - _frameSeconds);
    for (Wreckage& wreckage : m_wreckage)
    {
      wreckage.ageSeconds += _frameSeconds;
    }
    std::erase_if(m_wreckage, [](const Wreckage& _wreckage) { return _wreckage.ageSeconds > WRECKAGE_SECONDS; });
    m_shieldBreakSeconds = std::max(0.0F, m_shieldBreakSeconds - _frameSeconds);
    constexpr float WORTH_MENTIONING = 5.0F; // A shield that was hardly there does not break again with every shot.
    const float shield = _state.ship.shield;
    if (m_hasShield && shield <= 0.0F && _state.ship.sinceHurtSeconds < MOMENT_SECONDS && !_state.ship.isPod)
    {
      m_shieldBreakSeconds = MOMENT_SECONDS;
    }
    m_hasShield = shield > WORTH_MENTIONING || (m_hasShield && shield > 0.0F);
    for (float& seconds : m_stoppedSeconds)
    {
      seconds = std::max(0.0F, seconds - _frameSeconds);
    }
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const Contact& now = _state.contacts[i];
      const Contact& before = m_contactsBefore[i];
      const bool isDestroyed = now.state == ContactState::Destroyed;
      if (before.castFraction > 0.0F && now.castFraction <= 0.0F && now.isOpen && now.state == ContactState::Seen)
      {
        m_stoppedSeconds[i] = MOMENT_SECONDS; // Only a Jam in time goes from aiming to lying open.
      }
      // What burns loses hull all the time. Only a hit starts the clock again.
      const bool isHit = now.state == ContactState::Seen && now.sinceHitSeconds < before.sinceHitSeconds;
      const float lost = (before.hullFraction - (isDestroyed ? 0.0F : now.hullFraction)) * FullHullOf(before.kind, before.level);
      if (isDestroyed && before.state == ContactState::Seen)
      {
        m_wreckage.push_back({.position = before.position});
        if (HasSalvage(_state.scenario) && StepOf(_state.story) <= StoryStep::ComeHome)
        {
          m_victorySeconds = VICTORY_SECONDS;
          m_victoryPlace = before.position;
        }
      }
      if (before.state == ContactState::Seen && (isHit || isDestroyed) && lost >= 1.0F)
      {
        m_hitNumbers.push_back({.position = before.position, .damage = WholePixel(lost)});
      }
      m_contactsBefore[i] = now;
    }
  }

  void BattleView::EaseLead(FXMVECTOR _wanted, float _frameSeconds)
  {
    // A spring that never swings past its place. The picture gets under way and stops as softly as the ship does, at any frame rate.
    constexpr float PER_SECOND = 7.5F;
    constexpr float FASTEST_PIXELS_PER_SECOND = 420.0F;
    const float left = std::exp(-PER_SECOND * _frameSeconds);
    const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&m_lead), _wanted);
    const XMVECTOR speed = XMLoadFloat2(&m_leadPixelsPerSecond);
    const XMVECTOR pull = XMVectorMultiplyAdd(apart, XMVectorReplicate(PER_SECOND), speed);
    const XMVECTOR next = XMVectorSubtract(speed, XMVectorScale(pull, PER_SECOND * _frameSeconds));
    XMStoreFloat2(&m_lead, XMVectorAdd(_wanted, XMVectorScale(XMVectorMultiplyAdd(pull, XMVectorReplicate(_frameSeconds), apart), left)));
    XMStoreFloat2(&m_leadPixelsPerSecond, XMVector2ClampLength(XMVectorScale(next, left), 0.0F, FASTEST_PIXELS_PER_SECOND));
  }

  void BattleView::ShakePicture(const BattleSnapshot& _state)
  {
    m_shake = {};
    if (m_hasLessMotion)
    {
      return;
    }
    constexpr float SHAKE_SECONDS = 0.2F;
    constexpr float STRONG_PIXELS = 2.0F;
    constexpr float WEAK_PIXELS = 1.0F;
    constexpr float LANCE_UNITS = 15.0F; // A burst at least this big is more than an ordinary hit.
    const auto shake = [&](float _ageSeconds, float _pixels)
    {
      const float left = std::max(0.0F, 1.0F - _ageSeconds / SHAKE_SECONDS) * _pixels;
      const XMINT2 moved{WholePixel(std::sin(_ageSeconds * 95.0F) * left), WholePixel(std::cos(_ageSeconds * 70.0F) * left)};
      // The strongest one counts. Two at once do not add up.
      m_shake.x = std::abs(moved.x) > std::abs(m_shake.x) ? moved.x : m_shake.x;
      m_shake.y = std::abs(moved.y) > std::abs(m_shake.y) ? moved.y : m_shake.y;
    };
    shake(_state.ship.sinceHurtSeconds, STRONG_PIXELS);
    for (const Wreckage& wreckage : m_wreckage)
    {
      shake(wreckage.ageSeconds, STRONG_PIXELS);
    }
    for (const Burst& burst : _state.bursts)
    {
      if (burst.radiusUnits >= LANCE_UNITS)
      {
        shake(burst.ageSeconds, WEAK_PIXELS);
      }
    }
  }

  void BattleView::AddWreckage()
  {
    for (const Wreckage& wreckage : m_wreckage)
    {
      AddExplosion(*this, OnScreen(wreckage.position), wreckage.ageSeconds / WRECKAGE_SECONDS, m_hasLessMotion);
    }
  }

  void BattleView::AddMoments(const BattleSnapshot& _state)
  {
    for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const Contact& contact = _state.contacts[i];
      if (m_stoppedSeconds[i] <= 0.0F || contact.state != ContactState::Seen)
      {
        continue;
      }
      // Two rings that close around it, and a cross of light at the start.
      const float age = 1.0F - m_stoppedSeconds[i] / MOMENT_SECONDS;
      const XMINT2 center = OnScreen(contact.position);
      const Tint tint{SCANNER_COLOR.red, SCANNER_COLOR.green, SCANNER_COLOR.blue, static_cast<std::uint8_t>(255.0F * (1.0F - age * age))};
      for (const float further : {0.0F, 16.0F})
      {
        AddRing(center, 26.0F + (54.0F + further) * (1.0F - age) * (1.0F - age), 1.0F, tint);
      }
      constexpr float CROSS_AGE = 0.2F;
      if (age < CROSS_AGE)
      {
        const std::int32_t arm = WholePixel(44.0F * (1.0F - age / CROSS_AGE)) + 4;
        AddBar({center.x - arm, center.y - 1}, 2 * arm, 3, TEXT_COLOR);
        AddBar({center.x - 1, center.y - arm / 2}, 3, arm, TEXT_COLOR);
      }
      const std::string_view word = TextOf(TextId::FightStopped);
      AddText(Large(), word, {center.x - TextWidth(Large(), word) / 2, center.y - 52 - WholePixel(8.0F * age)}, tint);
    }
    if (_state.ship.isPod || _state.outcome == Outcome::Lost)
    {
      return;
    }
    constexpr float SHIELD_REACH_PIXELS = 30.0F;
    const XMINT2 ship = OnScreen(_state.ship.flight.position);
    if (m_shieldBreakSeconds > 0.0F)
    {
      // It flies apart in pieces, once.
      const float age = 1.0F - m_shieldBreakSeconds / MOMENT_SECONDS;
      const float slowing = 1.0F - (1.0F - age) * (1.0F - age);
      const Tint tint{SHIELD_COLOR.red, SHIELD_COLOR.green, SHIELD_COLOR.blue, static_cast<std::uint8_t>(255.0F * (1.0F - age))};
      constexpr std::int32_t PIECE_COUNT = 22;
      for (std::int32_t i = 0; i < PIECE_COUNT; ++i)
      {
        const float angle = XM_2PI * static_cast<float>(i) / static_cast<float>(PIECE_COUNT);
        const float reach = SHIELD_REACH_PIXELS + 34.0F * slowing * (i % 3 == 0 ? 1.0F : 0.6F);
        const std::int32_t size = i % 3 == 0 ? 4 : 3;
        AddBar({ship.x + WholePixel(std::cos(angle) * reach), ship.y + WholePixel(std::sin(angle) * reach)}, size, size - 1, tint);
      }
      const std::string_view word = TextOf(TextId::FightShieldGone);
      AddText(Large(), word, {ship.x - TextWidth(Large(), word) / 2, ship.y - 50}, SHIELD_COLOR);
    }
    constexpr float SHOWN_SECONDS = 0.2F;
    if (_state.ship.shield > 0.0F && _state.ship.sinceHurtSeconds < SHOWN_SECONDS)
    {
      // It holds. Nothing more than that, on the side where it was hit: there is the burst nearest to the ship.
      const Burst* nearest = nullptr;
      float nearestPixels = 70.0F;
      for (const Burst& burst : _state.bursts)
      {
        const XMINT2 place = OnScreen(burst.position);
        const float apart = std::hypot(static_cast<float>(place.x - ship.x), static_cast<float>(place.y - ship.y));
        if (apart < nearestPixels && apart > 2.0F)
        {
          nearest = &burst;
          nearestPixels = apart;
        }
      }
      const XMINT2 hit = nearest != nullptr ? OnScreen(nearest->position) : XMINT2{ship.x, ship.y - 1};
      AddShieldArc(*this, ship, std::atan2(static_cast<float>(hit.y - ship.y), static_cast<float>(hit.x - ship.x)),
                   _state.ship.sinceHurtSeconds / SHOWN_SECONDS);
    }
  }

  void BattleView::AddHitNumbers()
  {
    constexpr float RISE_PIXELS_PER_SECOND = 26.0F;
    constexpr std::int32_t BESIDE = 14;
    for (const HitNumber& number : m_hitNumbers)
    {
      const XMINT2 place = OnScreen(number.position);
      const std::int32_t rise = WholePixel(number.ageSeconds * RISE_PIXELS_PER_SECOND);
      AddText(Large(), std::format("{}", number.damage), {place.x + BESIDE, place.y - 6 - rise}, QUEST_COLOR);
    }
  }

  void BattleView::AddNotice(const Contact& _contact, const XMINT2& _place, float _elapsedSeconds)
  {
    if (_contact.noticeFraction <= 0.0F || _contact.noticeFraction >= 1.0F)
    {
      return;
    }
    constexpr std::int32_t WIDTH = 49;
    AddBar({_place.x - 1, _place.y - 1}, WIDTH + 2, 6, TEXT_SHADOW_COLOR);
    AddBar(_place, WholePixel(_contact.noticeFraction * static_cast<float>(WIDTH)), 4, WARM_COLOR);
    if (!_contact.isSeeingYou || IsBlinkOn(_elapsedSeconds, 3.0F))
    {
      AddText(Small(), TextOf(_contact.isSeeingYou ? TextId::ContactWatching : TextId::ContactUnsure), {_place.x, _place.y + 7},
              WARM_COLOR);
    }
  }

  void BattleView::AddGunArc(const BattleSnapshot& _state)
  {
    if (!m_isAttacking || _state.outcome != Outcome::Fighting)
    {
      return;
    }
    // Two dotted lines, as far as the guns reach. What is between them can be hit.
    constexpr float FIRST_UNITS = 40.0F;
    constexpr float STEP_UNITS = 10.0F;
    const auto dotCount = static_cast<std::int32_t>((ReachUnits(_state.ship, Ability::Cannon) - FIRST_UNITS) / STEP_UNITS);
    constexpr Tint LINE_COLOR{244, 200, 80, 170};
    const ShipState& flight = _state.ship.flight;
    for (const float side : {-GUN_HALF_ARC_RADIANS, GUN_HALF_ARC_RADIANS})
    {
      const XMVECTOR direction = DirectionOf(flight.headingRadians + side);
      for (std::int32_t i = 0; i < dotCount; ++i)
      {
        const float units = FIRST_UNITS + STEP_UNITS * static_cast<float>(i);
        XMFLOAT2 point;
        XMStoreFloat2(&point, XMVectorMultiplyAdd(direction, XMVectorReplicate(units), XMLoadFloat2(&flight.position)));
        AddBar(OnScreen(point), 2, 1, LINE_COLOR);
      }
    }
  }

  BattleView::DockSignal BattleView::DockSignalOf(const BattleSnapshot& _state) const noexcept
  {
    constexpr float GUIDE_REACH_UNITS = 280.0F;
    constexpr float GUIDE_LOOP_SECONDS = 2.4F;
    DockSignal lamps;
    lamps.hasCargo = _state.ship.holdCount > 0;
    lamps.isNear = XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_state.ship.flight.position), XMLoadFloat2(&DOCK_PLACE)))) <=
                   GUIDE_REACH_UNITS;
    lamps.isGuiding = _state.story.power == Power::Full && !lamps.hasCargo && lamps.isNear;
    lamps.loopFraction = std::fmod(_state.elapsedSeconds, GUIDE_LOOP_SECONDS) / GUIDE_LOOP_SECONDS;
    // The generator lights them one by one in red, and the breaker one by one in their own color.
    const bool isComingBack = _state.story.power == Power::Full && m_fullPowerSeconds > 0.0F;
    lamps.warmFraction = isComingBack ? 1.0F - m_fullPowerSeconds / (3.0F * FULL_POWER_STAGE_SECONDS) : 0.0F;
    if (_state.story.power == Power::Dark)
    {
      lamps.redFraction = FrameOfOutpost(_state, m_fullPowerSeconds) == OutpostFrame::Abandoned ? 0.0F : _state.workFraction;
    }
    else if (_state.story.power != Power::Full || isComingBack)
    {
      lamps.redFraction = 1.0F;
    }
    return lamps;
  }

  void BattleView::AddArmLamps(const BattleSnapshot& _state, const XMINT2& _outpostCenter)
  {
    // On the two arms of the hangar, from their ends to the mouth. That is the way in, so the light runs that way.
    constexpr std::int32_t COUNT = 3;
    constexpr std::array<std::int32_t, COUNT> DOWN{56, 51, 46};
    constexpr std::int32_t ASIDE = 42;
    constexpr XMINT2 SIZE{4, 3};
    constexpr Tint DARK{53, 57, 72, 255};
    const DockSignal lamps = DockSignalOf(_state);
    const auto litOf = [](float _fraction) { return WholePixel(_fraction * static_cast<float>(COUNT)); };
    for (std::int32_t i = 0; i < COUNT; ++i)
    {
      std::optional<Tint> color; // Otherwise the lamp of the picture shows.
      if (i < litOf(lamps.warmFraction))
      {
        color = DOCK_GUIDE_COLOR;
      }
      else if (i < litOf(lamps.redFraction))
      {
        color = DOCK_RED_COLOR;
      }
      else if (lamps.hasCargo)
      {
        color = IsBlinkOn(_state.elapsedSeconds + static_cast<float>(i % 2) * 0.25F, 2.0F) ? QUEST_COLOR : DARK;
      }
      else if (lamps.isGuiding)
      {
        // Two runs for each turn of the ring.
        const auto step = static_cast<std::int32_t>(lamps.loopFraction * 2.0F * static_cast<float>(COUNT));
        color = step % COUNT == i ? WARM_COLOR : DARK;
      }
      if (color.has_value())
      {
        color->alpha = 255;
        for (const std::int32_t side : {-ASIDE, ASIDE})
        {
          AddBar({_outpostCenter.x + side - SIZE.x / 2, _outpostCenter.y + DOWN[static_cast<std::size_t>(i)] - SIZE.y / 2}, SIZE.x, SIZE.y,
                 *color);
        }
      }
    }
  }

  void BattleView::AddDockLights(const BattleSnapshot& _state)
  {
    const DockSignal lamps = DockSignalOf(_state);
    if (!HasSalvage(_state.scenario) || !IsInRegion(_state) || !lamps.isNear)
    {
      return; // From afar the lamps on the arms show the way, and a ring would only look like something on a floor.
    }
    // A faint ring around the place where the ship has to be. A warm chase marks home, and yellow lamps blink when there is something to unload.
    constexpr std::int32_t LAMP_COUNT = 16;
    constexpr std::int32_t GUIDE_LAMP_COUNT = 3;
    const auto leadingLamp = static_cast<std::int32_t>(lamps.loopFraction * static_cast<float>(LAMP_COUNT));
    const std::int32_t warmCount = WholePixel(lamps.warmFraction * static_cast<float>(LAMP_COUNT));
    const std::int32_t redCount = WholePixel(lamps.redFraction * static_cast<float>(LAMP_COUNT));
    for (std::int32_t i = 0; i < LAMP_COUNT; ++i)
    {
      const float angle = XM_2PI * static_cast<float>(i) / static_cast<float>(LAMP_COUNT);
      const XMINT2 pixel =
        OnScreen({DOCK_PLACE.x + std::cos(angle) * DOCK_RADIUS_UNITS, DOCK_PLACE.y + std::sin(angle) * DOCK_RADIUS_UNITS});
      Tint color = i < redCount ? DOCK_RED_COLOR : DOCK_UNLIT_COLOR;
      const bool isWarm = i < warmCount;
      if (!isWarm && lamps.hasCargo && IsBlinkOn(_state.elapsedSeconds + static_cast<float>(i % 2) * 0.25F, 2.0F))
      {
        color = QUEST_COLOR;
      }
      else if (isWarm || (lamps.isGuiding && Wrap(leadingLamp - i, LAMP_COUNT) < GUIDE_LAMP_COUNT))
      {
        color = DOCK_GUIDE_COLOR;
      }
      AddBar({pixel.x - 1, pixel.y - 1}, 2, 2, color);
    }
  }

  void BattleView::AddScannerArc(const BattleSnapshot& _state)
  {
    if (!_state.ship.fitted.Has(FindKind::Scanner) || _state.outcome == Outcome::Lost)
    {
      return;
    }
    constexpr float NEAR_UNITS = 45.0F;
    constexpr float STEP_UNITS = 14.0F;
    constexpr std::int32_t DOT_COUNT = 24;
    for (const float side : {-SCANNER_HALF_ARC_RADIANS, SCANNER_HALF_ARC_RADIANS})
    {
      const XMVECTOR along = DirectionOf(_state.ship.flight.headingRadians + side);
      for (std::int32_t i = 0; i < DOT_COUNT; ++i)
      {
        XMFLOAT2 place;
        const float reach = NEAR_UNITS + STEP_UNITS * static_cast<float>(i);
        XMStoreFloat2(&place, XMVectorMultiplyAdd(along, XMVectorReplicate(reach), XMLoadFloat2(&_state.ship.flight.position)));
        Tint tint = SCANNER_COLOR;
        tint.alpha = static_cast<std::uint8_t>(170 - 6 * i);
        const XMINT2 pixel = OnScreen(place);
        AddBar(pixel, 2, 2, tint);
      }
    }
  }

  void BattleView::AddPlaces(const BattleSnapshot& _state, const FlightHints& _hints)
  {
    if (!HasSalvage(_state.scenario) || !IsPlaying(_state))
    {
      return;
    }
    // The objects stay visible. Their quieter names yield to the ship, a Raider's combat information and open panels.
    std::vector<ScreenArea> occupied = m_arrowObstacles;
    const XMINT2 ship = OnScreen(_state.ship.flight.position);
    occupied.push_back({{ship.x - 52, ship.y - 60}, {104, 120}});
    for (const Contact& contact : _state.contacts)
    {
      if (contact.state == ContactState::Seen)
      {
        const XMINT2 place = OnScreen(contact.position);
        occupied.push_back({{place.x - 40, place.y - 52}, {80, 100}});
      }
    }
    const auto nameAt = [&](std::string_view _name, const XMINT2& _place, std::int32_t _below, Tint _tint)
    {
      const std::int32_t width = TextWidth(Small(), _name);
      const XMINT2 point{_place.x - width / 2, _place.y + _below};
      const ScreenArea area{{point.x - 1, point.y - 1}, {width + 2, 10}};
      if (area.topLeft.x < 0 || area.Right() > SCREEN_WIDTH || area.topLeft.y < 0 || area.Bottom() > SCREEN_HEIGHT ||
          std::ranges::any_of(occupied, [&](const ScreenArea& _other) { return Overlaps(area, _other); }))
      {
        return;
      }
      AddText(Small(), _name, point, _tint);
      occupied.push_back(area);
    };

    const XMFLOAT2 dock = PlaceFromShip(_state, DOCK_PLACE);
    const XMFLOAT2 wreck = PlaceFromShip(_state, WRECK_PLACE);
    const bool isStoryOutside = _state.story.caller == CallerState::Floating;
    const bool isLoaded = _state.ship.holdCount > 0 || _state.story.caller == CallerState::Aboard;
    // Keep the way home ahead of the optional salvage names when several markers want the same edge.
    static_cast<void>(AddEdgeArrow(_state, dock, TextOf(TextId::PlaceHome), Mark::Home, isLoaded ? QUEST_COLOR : QUIET_TEXT_COLOR));
    if (isStoryOutside)
    {
      constexpr std::int32_t BELOW_CRATE = 18;
      const std::string_view name = TextOf(TextId::PlaceLeftBehind);
      const XMFLOAT2 there = PlaceFromShip(_state, _state.callerPlace);
      const XMINT2 place = OnScreen(there);
      if (AddEdgeArrow(_state, there, name, Mark::Task, QUEST_COLOR))
      {
        nameAt(name, place, BELOW_CRATE, QUEST_COLOR);
      }
    }
    // Yellow is where the task is. The rest stays quiet, but it is always there to go back to.
    const bool isTask = !isLoaded && !isStoryOutside;
    const Tint tint = isTask ? QUEST_COLOR : QUIET_TEXT_COLOR;
    const Mark mark = isTask ? Mark::Task : Mark::Place;
    // From far away one arrow for all that is still in the wreck, and from nearby one for each.
    constexpr float NEAR_UNITS = 230.0F;
    const auto distanceTo = [](const XMFLOAT2& _a, const XMFLOAT2& _b)
    { return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b)))); };
    const bool isNear = distanceTo(_state.ship.flight.position, wreck) < NEAR_UNITS;
    const bool isKnown = std::ranges::any_of(std::span(_state.finds).first<WRECK_FIND_COUNT>(),
                                             [](const Find& _find) { return _find.state != FindState::Unknown; });
    constexpr std::int32_t BELOW = 22;
    const std::optional<FindKind> explained = _hints.showsFind ? FindToExplain(_state) : std::nullopt;
    bool isWreckNamed = false; // One arrow to the same place is enough.
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const Find& find = _state.finds[i];
      const bool isInWreck = IsInWreck(find, i);
      if (isInWreck && !isNear)
      {
        if (!isWreckNamed)
        {
          static_cast<void>(AddEdgeArrow(_state, wreck, TextOf(isKnown ? TextId::PlaceWreck : TextId::PlaceSignal), mark, tint));
          isWreckNamed = true;
        }
        continue;
      }
      if (find.state != FindState::Floating)
      {
        continue;
      }
      const std::string_view name = TextOf(static_cast<FindKind>(i)).name;
      const XMFLOAT2 there = PlaceFromShip(_state, find.position);
      const XMINT2 place = OnScreen(there);
      if (AddEdgeArrow(_state, there, name, mark, tint) && explained != static_cast<FindKind>(i))
      {
        nameAt(name, place, BELOW, tint);
      }
    }
    for (const PartPile& pile : _state.piles)
    {
      constexpr float TOGETHER_UNITS = 1.0F;
      const auto apart = XMVectorSubtract(XMLoadFloat2(&pile.position), XMLoadFloat2(&_state.callerPlace));
      const bool isWithCaller =
        _state.story.caller == CallerState::Floating && XMVectorGetX(XMVector2Length(apart)) < TOGETHER_UNITS; // It has an arrow already.
      const std::string name = TextOf(pile.parts);
      const XMFLOAT2 there = PlaceFromShip(_state, pile.position);
      const XMINT2 place = OnScreen(there);
      if (isWithCaller || AddEdgeArrow(_state, there, name, Mark::Place, QUIET_TEXT_COLOR))
      {
        const std::int32_t below = isWithCaller ? 27 : 18;
        nameAt(name, place, below, TEXT_COLOR);
      }
    }
  }

  void BattleView::PrepareLocker(const BattleSnapshot& _state)
  {
    m_lockerLines.clear();
    const bool showsHold = ShowsHold(_state);
    m_lockerTop = showsHold ? HOLD_BOTTOM : HOLD_TOP;
    m_lockerBottom = showsHold ? HOLD_BOTTOM : 0;
    if (HasSalvage(_state.scenario) && HasWreckAtHome(_state.story) && _state.story.secondShip.IsInWork())
    {
      const auto missing = static_cast<std::int32_t>(std::ranges::count(_state.story.secondShip.isDone, false));
      m_lockerBottom = REPAIR_LIST_TOP + missing * HOLD_LINE_HEIGHT + 6; // The list of what is missing, in place of the locker.
      return;
    }
    if (!HasSalvage(_state.scenario) || !IsPlaying(_state) || IsLedByTheHand(_state) || (!m_showsLocker && m_lockerSeconds <= 0.0F))
    {
      return;
    }
    m_lockerLines.push_back({std::string(TextOf(TextId::LockerTitle)), QUEST_COLOR});
    m_lockerLines.push_back(_state.locker.IsEmpty() ? LockerLine{std::string(TextOf(TextId::LockerEmpty)), QUIET_TEXT_COLOR}
                                                    : LockerLine{TextOf(_state.locker), TEXT_COLOR});
    if (m_showsLocker)
    {
      if (!_state.storedParts.IsEmpty())
      {
        m_lockerLines.push_back({std::string(TextOf(TextId::LockerAtHome)), QUIET_TEXT_COLOR});
        m_lockerLines.push_back({TextOf(_state.storedParts), TEXT_COLOR});
      }
      for (std::size_t i = 0; i < PERSON_COUNT; ++i)
      {
        const auto person = static_cast<Person>(i);
        if (const Parts wanted = WantOf(_state.story, person); !wanted.IsEmpty())
        {
          m_lockerLines.push_back({FillText(TextOf(TextId::LockerWants), {{"person", std::string(NameOf(person))}}), QUIET_TEXT_COLOR});
          m_lockerLines.push_back({TextOf(wanted), TEXT_COLOR});
        }
      }
    }
    m_lockerBottom = m_lockerTop + static_cast<std::int32_t>(m_lockerLines.size()) * HOLD_LINE_HEIGHT + 6;
  }

  void BattleView::AddLocker()
  {
    if (m_lockerLines.empty())
    {
      return;
    }
    AddBar({0, m_lockerTop}, HOLD_WIDTH, m_lockerBottom - m_lockerTop, PANEL_COLOR);
    std::int32_t y = m_lockerTop + 4;
    for (const auto& [text, tint] : m_lockerLines)
    {
      AddText(Small(), text, {HOLD_LEFT, y}, tint);
      y += HOLD_LINE_HEIGHT;
    }
    AddTextRight(Small(), TextOf(m_showsLocker ? TextId::LockerClose : TextId::LockerMore), {HOLD_WIDTH - HOLD_LEFT, m_lockerTop + 4},
                 QUIET_TEXT_COLOR);
  }

  void BattleView::AddHold(const BattleSnapshot& _state)
  {
    if (!ShowsHold(_state))
    {
      return;
    }
    AddBar({0, HOLD_TOP}, HOLD_WIDTH, HOLD_BOTTOM - HOLD_TOP, PANEL_COLOR);
    const TextId title = m_pickupSeconds > 0.0F ? TextId::HoldPicked : TextId::HoldTitle;
    AddText(Small(), FillText(TextOf(title), {{"count", std::to_string(_state.ship.holdCount)}, {"size", std::to_string(HOLD_SIZE)}}),
            {HOLD_LEFT, HOLD_TOP + 4}, QUEST_COLOR);
    const std::string capacity =
      _state.ship.WholeShield() <= 0.0F
        ? std::string(TextOf(TextId::HoldNoShield))
        : FillText(TextOf(TextId::HoldShield), {{"percent", std::format("{:.0f}", ShieldLeft(_state.ship.holdCount) * 100.0F)}});
    AddTextRight(Small(), capacity, {HOLD_WIDTH - HOLD_LEFT, HOLD_TOP + 4}, SHIELD_COLOR);

    // In the order they went in. The framed last one is what G drops.
    std::vector<std::size_t> carried;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      if (_state.finds[i].state == FindState::Carried)
      {
        carried.push_back(i);
      }
    }
    std::ranges::sort(carried, {}, [&](std::size_t _index) { return _state.finds[_index].holdOrder; });
    const std::size_t last = LastTaken(_state.finds);
    for (std::int32_t slot = 0; slot < HOLD_SIZE; ++slot)
    {
      const XMINT2 corner{HOLD_LEFT + slot * (HOLD_SLOT_PIXELS + HOLD_SLOT_GAP), HOLD_SLOT_TOP};
      const auto index = static_cast<std::size_t>(slot);
      const bool isOccupied = index < carried.size();
      const bool isLast = isOccupied && carried[index] == last;
      AddPanel(*this, {corner, {HOLD_SLOT_PIXELS, HOLD_SLOT_PIXELS}},
               {.fill = EMPTY_BAR_COLOR, .frame = isLast ? QUEST_COLOR : QUIET_TEXT_COLOR});
      if (isOccupied)
      {
        constexpr float FLIGHT_SECONDS = 0.4F; // What was just taken comes from the ship, so that it is clear where it went.
        const XMINT2 end{corner.x + 1, corner.y + 1};
        XMINT2 place = end;
        const float left = isLast && !m_hasLessMotion ? 1.0F - (PICKUP_SEEN_SECONDS - m_pickupSeconds) / FLIGHT_SECONDS : 0.0F;
        if (m_pickupSeconds > 0.0F && left > 0.0F)
        {
          const XMINT2 ship = OnScreen(_state.ship.flight.position);
          const XMINT2 away{ship.x - ICON_PIXELS / 2 - end.x, ship.y - ICON_PIXELS / 2 - end.y};
          place = {end.x + WholePixel(static_cast<float>(away.x) * left * left),
                   end.y + WholePixel(static_cast<float>(away.y) * left * left)};
        }
        AddPart(TextureId::MvpUi, 0, FIND_ICONS[carried[index]], place);
      }
    }
    if (!carried.empty())
    {
      AddTextRight(Small(), TextOf(TextId::HoldDrop), {HOLD_WIDTH - HOLD_LEFT, HOLD_SLOT_TOP + 6}, QUIET_TEXT_COLOR);
    }
  }

  void BattleView::AddWork(const BattleSnapshot& _state, bool _showPrompt)
  {
    if (!IsPlaying(_state) || !HasSalvage(_state.scenario) || !IsInRegion(_state) || _state.ship.isPod || _state.isDocked)
    {
      return;
    }
    constexpr float RADIUS_PIXELS = 26.0F;
    const XMINT2 ship = OnScreen(_state.ship.flight.position);
    AddRing(ship, RADIUS_PIXELS, _state.workFraction, QUEST_COLOR);

    const std::string_view prompt = _showPrompt ? InteractionPrompt(_state) : std::string_view{};
    if (prompt.empty())
    {
      return;
    }
    constexpr std::int32_t ABOVE = 46;
    constexpr std::int32_t SIDE = 48;
    constexpr std::int32_t MARGIN = 6;
    constexpr std::int32_t HEIGHT = 13;
    const std::int32_t width = TextWidth(Large(), prompt) + 8;
    XMINT2 corner{ship.x - width / 2, ship.y - ABOVE - 3};
    if (corner.y < MARGIN)
    {
      const bool fitsRight = ship.x + SIDE + width <= SCREEN_WIDTH - MARGIN;
      const bool fitsLeft = ship.x - SIDE - width >= MARGIN;
      if (fitsRight || fitsLeft)
      {
        corner = {fitsRight ? ship.x + SIDE : ship.x - SIDE - width, ship.y - HEIGHT / 2};
      }
    }
    corner.x = std::clamp(corner.x, MARGIN, SCREEN_WIDTH - width - MARGIN);
    corner.y = std::clamp(corner.y, MARGIN, SCREEN_HEIGHT - HEIGHT - MARGIN);
    AddBar(corner, width, HEIGHT, PANEL_COLOR);
    AddText(Large(), prompt, {corner.x + 4, corner.y + 3}, TEXT_COLOR);
  }

  void BattleView::AddFindPanel(const BattleSnapshot& _state, std::int32_t _bottom, bool _compact)
  {
    const std::optional<FindKind> kind = FindToExplain(_state);
    if (!kind.has_value())
    {
      return;
    }
    const FindText& text = TextOf(*kind);
    const std::string title = FindPanelTitle(*kind);
    const std::string price = PickupShieldPrice(_state.ship);
    const std::int32_t height = _compact ? COMPACT_FIND_PANEL_HEIGHT : FIND_PANEL_HEIGHT;
    const std::int32_t top = _bottom - height;
    std::int32_t width = std::max(TextWidth(Large(), title), TextWidth(Large(), price));
    if (!_compact)
    {
      width = std::max({width, TextWidth(Small(), text.gain), TextWidth(Small(), text.cost)});
    }
    width += 2 * PANEL_MARGIN;
    AddBar({(SCREEN_WIDTH - width) / 2, top}, width, height, PANEL_COLOR);
    AddTextCentered(Large(), title, top + (_compact ? 3 : 5), QUEST_COLOR);
    if (!_compact)
    {
      AddTextCentered(Small(), text.gain, top + 17, HULL_COLOR);
      AddTextCentered(Small(), text.cost, top + 26, HOT_COLOR);
    }
    AddTextCentered(Large(), price, top + (_compact ? 14 : 37), SHIELD_COLOR); // The next capacity, not how much is charged.
  }

  bool BattleView::AreBarsAtShip() const noexcept
  {
    return m_dangerSeconds > 0.0F;
  }

  std::int32_t BattleView::CornerTop() const noexcept
  {
    return AreBarsAtShip() ? SCREEN_HEIGHT - 6 : SCREEN_HEIGHT - 2 - (m_isLed ? 3 : 4) * CORNER_LINE_HEIGHT;
  }

  void BattleView::AddShipBars(const BattleSnapshot& _state, const XMINT2& _mousePixel)
  {
    const CombatShip& player = _state.ship;
    if (_state.outcome == Outcome::Lost || player.isPod)
    {
      return;
    }
    const bool isAtShip = AreBarsAtShip();
    const std::int32_t width = isAtShip ? 40 : CORNER_BAR_WIDTH;
    constexpr std::int32_t BELOW = 29;
    const std::int32_t spacing = isAtShip ? 5 : CORNER_LINE_HEIGHT;
    constexpr float LOW_HULL = 0.3F;
    // At native size these small silhouettes say shield, ship and temperature even when a bar is empty.
    constexpr std::array<std::uint8_t, 5> SHIELD_SHAPE{0b11111, 0b10001, 0b10001, 0b01010, 0b00100};
    constexpr std::array<std::uint8_t, 5> HULL_SHAPE{0b00100, 0b01110, 0b01110, 0b11111, 0b10101};
    constexpr std::array<std::uint8_t, 5> HEAT_SHAPE{0b00100, 0b00100, 0b00100, 0b01110, 0b01110};
    constexpr std::array<std::uint8_t, 5> WARNING_SHAPE{0b00100, 0b00100, 0b00100, 0b00000, 0b00100};
    constexpr std::array<std::uint8_t, 5> OFF_SHAPE{0b10001, 0b01010, 0b00100, 0b01010, 0b10001};
    const XMINT2 ship = OnScreen(player.flight.position);
    const XMINT2 shield = isAtShip ? XMINT2{ship.x - width / 2, ship.y + BELOW} : XMINT2{CORNER_BAR_LEFT, CornerTop() + 2};
    const XMINT2 hull{shield.x, shield.y + spacing};
    const XMINT2 heat{shield.x, hull.y + spacing};
    const auto across = [width](float _fraction) { return WholePixel(std::clamp(_fraction, 0.0F, 1.0F) * static_cast<float>(width)); };

    const bool hasShield = player.WholeShield() > 0.0F;
    const std::int32_t capacityWidth = hasShield ? across(player.FullShield() / player.WholeShield()) : 0;
    if (hasShield)
    {
      AddBar(shield, width, 3, EMPTY_BAR_COLOR);
      constexpr Tint OFF_COLOR{58, 74, 104, 255}; // The towing cable takes its power.
      AddBar(shield, std::min(across(player.ShieldFraction()), capacityWidth), 3, player.isTowing ? OFF_COLOR : SHIELD_COLOR);
      // Capacity occupied by cargo has its own hatching. Empty shield that can come back stays plainly dark.
      constexpr Tint TAKEN_COLOR{92, 58, 66, 255};
      constexpr Tint HATCH_COLOR{146, 114, 132, 255};
      const std::int32_t takenWidth = width - capacityWidth;
      AddBar({shield.x + capacityWidth, shield.y}, takenWidth, 3, TAKEN_COLOR);
      for (std::int32_t y = 0; y < 3; ++y)
      {
        for (std::int32_t x = 2 - y; x < takenWidth; x += 3)
        {
          AddBar({shield.x + capacityWidth + x, shield.y + y}, 1, 1, HATCH_COLOR);
        }
      }
      if (player.holdCount < HOLD_SIZE && IsFindInReach(_state) && IsBlinkOn(_state.elapsedSeconds, 2.0F))
      {
        // Outline the next quarter that the cargo takes, without hiding how much shield is there right now.
        const std::int32_t then = across(ShieldLeft(player.holdCount + 1));
        AddBar({shield.x + then, shield.y}, capacityWidth - then, 1, WARM_COLOR);
        AddBar({shield.x + then, shield.y + 2}, capacityWidth - then, 1, WARM_COLOR);
      }
    }
    else
    {
      AddShape({shield.x + 2, shield.y - 1}, OFF_SHAPE, QUIET_TEXT_COLOR);
    }
    AddBar(hull, width, 3, EMPTY_BAR_COLOR);
    AddBar(hull, across(player.HullFraction()), 3, HULL_COLOR);
    AddBar(heat, width, 3, EMPTY_BAR_COLOR);
    if (!player.isOverheated || IsBlinkOn(_state.elapsedSeconds, 5.0F))
    {
      AddBar(heat, across(player.HeatFraction()), 3, ColorOf(player.Heat()));
    }

    AddShape({shield.x - 7, shield.y - 1}, SHIELD_SHAPE, hasShield ? SHIELD_COLOR : QUIET_TEXT_COLOR);
    AddShape({hull.x - 7, hull.y - 1}, HULL_SHAPE, HULL_COLOR);
    AddShape({heat.x - 7, heat.y - 1}, HEAT_SHAPE, ColorOf(player.Heat()));
    if (!isAtShip)
    {
      AddText(Small(), TextOf(TextId::VitalsShieldName), {CORNER_LEFT, shield.y - 1}, TEXT_COLOR);
      AddText(Small(), TextOf(TextId::VitalsHullName), {CORNER_LEFT, hull.y - 1}, TEXT_COLOR);
      AddText(Small(), TextOf(TextId::VitalsHeatName), {CORNER_LEFT, heat.y - 1}, TEXT_COLOR);
    }
    if (hasShield && (player.isTowing || (player.shield <= 0.0F && capacityWidth > 0)))
    {
      AddShape({shield.x + width + 2, shield.y - 1}, WARNING_SHAPE, player.isTowing ? WARM_COLOR : SHIELD_COLOR);
    }
    if (player.HullFraction() < LOW_HULL)
    {
      AddShape({hull.x + width + 2, hull.y - 1}, WARNING_SHAPE, HOT_COLOR);
    }
    if (player.isOverheated)
    {
      AddShape({heat.x + width + 2, heat.y - 1}, WARNING_SHAPE, HOT_COLOR);
    }

    // The full names and values are where a commander looks at a bar, so flying keeps the same small instrument.
    const ScreenArea bars{{shield.x - 7, shield.y - 1}, {width + 7, 3 * spacing}};
    if (!bars.Contains(_mousePixel) || m_isSteering)
    {
      return;
    }
    const auto number = [](float _value) { return std::format("{:.0f}", _value); };
    const auto row = (_mousePixel.y - bars.topLeft.y) / spacing;
    std::string text;
    if (row == 0)
    {
      if (!hasShield)
      {
        text = TextOf(TextId::VitalsShieldCallSign);
      }
      else
      {
        const TextId label =
          player.isTowing ? TextId::VitalsShieldTowing : (player.holdCount > 0 ? TextId::VitalsShieldCargo : TextId::VitalsShield);
        text = FillText(TextOf(label), {{"now", number(std::clamp(player.shield, 0.0F, player.FullShield()))},
                                        {"capacity", number(player.FullShield())},
                                        {"whole", number(player.WholeShield())}});
      }
    }
    else if (row == 1)
    {
      text = FillText(TextOf(TextId::VitalsHull),
                      {{"now", number(std::clamp(player.hull, 0.0F, player.FullHull()))}, {"capacity", number(player.FullHull())}});
    }
    else
    {
      text = FillText(TextOf(TextId::VitalsHeat), {{"percent", number(std::clamp(player.HeatFraction(), 0.0F, 1.0F) * 100.0F)}});
    }
    constexpr std::int32_t GAP = 9;
    constexpr std::int32_t HEIGHT = 12;
    const std::int32_t textWidth = TextWidth(Small(), text) + 8;
    const std::int32_t right = shield.x + width + GAP;
    const std::int32_t x = right + textWidth <= SCREEN_WIDTH ? right : std::max(0, bars.topLeft.x - textWidth - 3);
    const std::int32_t y = std::clamp(std::min(shield.y + row * spacing - 4, bars.Bottom() - HEIGHT), 0, SCREEN_HEIGHT - HEIGHT);
    AddBar({x, y}, textWidth, HEIGHT, PANEL_COLOR);
    AddText(Small(), text, {x + 4, y + 2}, TEXT_COLOR);
  }

  void BattleView::AddSilence(const BattleSnapshot& _state)
  {
    if (_state.outcome != Outcome::Fighting)
    {
      return;
    }
    const std::uint8_t targetIndex = m_selection.ContactIndex();
    const Silence silence = WhySilent(_state, targetIndex, m_isAttacking, m_rocks);
    const bool isAnybodySeen = IsInFight(_state); // Whoever only flies by is no reason to ask for an attack.
    // Whoever has not switched the attack on may only be looking, and hears no more than how it is done.
    const bool isWish =
      silence == Silence::NothingSelected ? isAnybodySeen : (m_isAttacking || CanUse(Ability::Cannon, _state, targetIndex));
    const std::string_view advice = isWish ? AdviceFor(silence, _state, targetIndex) : std::string_view{};
    const std::string_view text = advice.empty() && m_nobodySeconds > 0.0F ? TextOf(TextId::AdviceNobody) : advice;
    if (text.empty())
    {
      return;
    }
    constexpr std::int32_t BELOW = 43;
    constexpr std::int32_t ABOVE = 50;
    constexpr std::int32_t SIDE = 48;
    constexpr std::int32_t MARGIN = 6;
    constexpr std::int32_t HEIGHT = 13;
    const XMINT2 ship = OnScreen(_state.ship.flight.position);
    const std::int32_t width = TextWidth(Large(), text) + 6;
    XMINT2 corner{ship.x - width / 2, ship.y + BELOW};
    if (corner.y + HEIGHT > m_actionBarTop - MARGIN)
    {
      const bool fitsRight = ship.x + SIDE + width <= SCREEN_WIDTH - MARGIN;
      const bool fitsLeft = ship.x - SIDE - width >= MARGIN;
      corner = fitsRight || fitsLeft ? XMINT2{fitsRight ? ship.x + SIDE : ship.x - SIDE - width, ship.y - HEIGHT / 2}
                                     : XMINT2{corner.x, ship.y - ABOVE};
    }
    corner.x = std::clamp(corner.x, MARGIN, SCREEN_WIDTH - width - MARGIN);
    corner.y = std::clamp(corner.y, MARGIN, SCREEN_HEIGHT - HEIGHT - MARGIN);
    AddBar(corner, width, HEIGHT, PANEL_COLOR);
    AddText(Large(), text, {corner.x + 3, corner.y + 3}, m_isAttacking ? WARM_COLOR : TEXT_COLOR);
  }

  void BattleView::AddPreparations(const BattleSnapshot& _state)
  {
    constexpr std::int32_t HALF = 24;
    constexpr std::int32_t BAR_WIDTH = 2 * HALF + 1;
    constexpr std::int32_t BELOW = 26;
    for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
    {
      const Contact& contact = _state.contacts[i];
      if (contact.state != ContactState::Seen)
      {
        continue;
      }
      const XMINT2 place = OnScreen(contact.position);
      if (contact.castFraction > 0.0F)
      {
        // Orange is an attack that E can still stop.
        const XMINT2 bar{place.x - HALF, place.y + BELOW};
        AddBar({bar.x - 1, bar.y - 1}, BAR_WIDTH + 2, 6, TEXT_SHADOW_COLOR);
        AddBar(bar, WholePixel(contact.castFraction * static_cast<float>(BAR_WIDTH)), 4, HOT_COLOR);
        AddText(Small(), TextOf(contact.kind).attack, {bar.x, bar.y + 7}, HOT_COLOR);
      }
      if (contact.burnSeconds > 0.0F)
      {
        // Below its hull, as long as it still burns.
        AddBar({place.x - HALF, place.y - HALF - 4}, WholePixel(contact.burnSeconds / BURN_SECONDS * static_cast<float>(BAR_WIDTH)), 1,
               HOT_COLOR);
      }
    }
    const std::uint8_t targetIndex = m_selection.ContactIndex();
    if (targetIndex >= RAIDER_COUNT || _state.contacts[targetIndex].state != ContactState::Seen || _state.outcome != Outcome::Fighting ||
        !IsKnown(Ability::Lance, _state))
    {
      return;
    }

    // Above the hull of the target. Three blue ones, and the lance is at its best.
    const XMINT2 place = OnScreen(_state.contacts[targetIndex].position);
    constexpr std::int32_t PIP = 5;
    for (std::int32_t i = 0; i < MAX_AIM_POINTS; ++i)
    {
      const XMINT2 pip{place.x + HALF + 1 - (MAX_AIM_POINTS - i) * (PIP + 1) + 1, place.y - HALF - 8 - PIP - 2};
      AddBar({pip.x - 1, pip.y - 1}, PIP + 2, PIP + 2, TEXT_SHADOW_COLOR);
      AddBar(pip, PIP, PIP, i < _state.ship.abilities.aimPoints ? SCANNER_COLOR : EMPTY_BAR_COLOR);
    }
  }

  std::optional<ScreenArea> BattleView::SelectedArea(const BattleSnapshot& _state) const
  {
    const std::optional<XMFLOAT2> place = m_selection.Place(_state);
    const bool isRaider = m_selection.Kind() == SelectedKind::Raider;
    if (_state.outcome != Outcome::Fighting || IsLedByTheHand(_state) || !place.has_value() || (isRaider && !m_selection.ShowsDetails()))
    {
      return std::nullopt;
    }
    const std::optional<TargetText> text = DescribeSelected(_state, m_selection, m_isAttacking);
    if (!text.has_value())
    {
      return std::nullopt;
    }
    const bool isHidden = isRaider && _state.contacts[m_selection.Index()].state != ContactState::Seen;
    const std::string distance = DistanceText(_state.ship.flight.position, *place, isHidden);
    return LayoutSelected(Small(), Large(), *text, distance, OnScreen(*place),
                          SELECTED_HALVES[static_cast<std::size_t>(m_selection.Kind())], OnScreen(_state.ship.flight.position),
                          m_actionBarTop)
      .frame;
  }

  void BattleView::AddOdds(const BattleSnapshot& _state)
  {
    const Contact& contact = _state.contacts[m_selection.Index()];
    if (contact.state != ContactState::Seen)
    {
      return;
    }
    const XMINT2 place = OnScreen(contact.position);
    constexpr std::int32_t HALF = 24;
    const std::int32_t top = place.y - HALF - 26;
    AddPart(TextureId::MvpUi, 0, contact.isSeeingYou ? SEEN_ICON : UNSEEN_ICON, {place.x - HALF - 20, top + 3});
    if (contact.isUnderstood && contact.odds != Odds::Unknown)
    {
      // As blocks, because a color alone does not reach everybody. The word is among the details.
      constexpr std::int32_t BLOCK_COUNT = 5;
      constexpr std::int32_t BLOCK = 5;
      const auto lit = static_cast<std::int32_t>(contact.odds);
      const Tint tint = contact.odds <= Odds::Bad ? ENEMY_COLOR : (contact.odds == Odds::Even ? TEXT_COLOR : HULL_COLOR);
      AddBar({place.x - HALF - 1, top}, BLOCK_COUNT * (BLOCK + 2), BLOCK + 2, TEXT_SHADOW_COLOR);
      for (std::int32_t i = 0; i < BLOCK_COUNT; ++i)
      {
        AddBar({place.x - HALF + i * (BLOCK + 2), top + 1}, BLOCK, BLOCK, i < lit ? tint : EMPTY_BAR_COLOR);
      }
    }
  }

  void BattleView::AddSelected(const BattleSnapshot& _state)
  {
    const std::optional<TargetText> text = DescribeSelected(_state, m_selection, m_isAttacking);
    const std::optional<XMFLOAT2> place = m_selection.Place(_state);
    if (_state.outcome != Outcome::Fighting || !text.has_value() || !place.has_value())
    {
      return;
    }
    constexpr std::array<Tint, 6> TINTS{QUIET_TEXT_COLOR, ENEMY_COLOR, QUEST_COLOR, QUEST_COLOR, HULL_COLOR, QUEST_COLOR};
    const auto kind = static_cast<std::size_t>(m_selection.Kind());
    const bool isRaider = m_selection.Kind() == SelectedKind::Raider;
    const bool isHidden = isRaider && _state.contacts[m_selection.Index()].state != ContactState::Seen;
    const Tint tint = isHidden ? QUIET_TEXT_COLOR : TINTS[kind];
    const XMINT2 center = OnScreen(*place);
    AddCorners(center, SELECTED_HALVES[kind], tint);
    if (isRaider)
    {
      AddOdds(_state);
    }
    if (isRaider && !m_selection.ShowsDetails())
    {
      // How to learn more, as long as there is no fight that matters more.
      if (!IsInFight(_state) || !_state.contacts[m_selection.Index()].isUnderstood)
      {
        const std::string_view hint = TextOf(TextId::TargetLook);
        const std::int32_t width = TextWidth(Small(), hint);
        const std::int32_t right = center.x + SELECTED_HALVES[kind].x + 8;
        const std::int32_t x = right + width < SCREEN_WIDTH ? right : center.x - SELECTED_HALVES[kind].x - 8 - width;
        AddBar({x - 3, center.y - 6}, width + 6, 11, PANEL_COLOR);
        AddText(Small(), hint, {x, center.y - 3}, TEXT_COLOR);
      }
      return;
    }

    // Every line is something that is known; the rest is left out.
    constexpr std::array<Tint, 4> TONES{TEXT_COLOR, QUIET_TEXT_COLOR, HULL_COLOR, ENEMY_COLOR};
    const std::string distance = DistanceText(_state.ship.flight.position, *place, isHidden);
    const SelectedLayout layout = LayoutSelected(Small(), Large(), *text, distance, center, SELECTED_HALVES[kind],
                                                 OnScreen(_state.ship.flight.position), m_actionBarTop);
    const std::int32_t left = layout.frame.topLeft.x + SELECTED_MARGIN;
    AddBar(layout.frame.topLeft, layout.frame.size.x, layout.frame.size.y, PANEL_COLOR);
    AddBar(layout.frame.topLeft, 1, layout.frame.size.y, tint);
    if (layout.hasTitle)
    {
      AddText(Large(), text->title, layout.title, tint);
    }
    AddText(Small(), distance, layout.distance, QUIET_TEXT_COLOR);
    std::int32_t y = layout.firstLine;
    for (std::size_t i = 0; i < text->lines.size(); ++i)
    {
      const TargetText::Line& line = text->lines[i];
      const bool isOdds = i == text->oddsLine && text->odds != Odds::Unknown;
      if (isOdds && !layout.hasTitle)
      {
        // Beside the distance, as the blocks stand above the Raider.
        AddTextRight(Small(), line.text, {layout.frame.Right() - SELECTED_MARGIN, layout.distance.y},
                     TONES[static_cast<std::size_t>(line.tone)]);
        continue;
      }
      AddText(Small(), line.text, {left, y}, TONES[static_cast<std::size_t>(line.tone)]);
      y += SELECTED_LINE_HEIGHT;
    }
    if (text->lookFraction.has_value())
    {
      constexpr std::int32_t BAR_WIDTH = SELECTED_WIDTH - 2 * SELECTED_MARGIN;
      AddBar({left, y}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
      AddBar({left, y}, WholePixel(*text->lookFraction * static_cast<float>(BAR_WIDTH)), 2, SCANNER_COLOR);
    }
  }

  void BattleView::AddAbility(const BattleSnapshot& _state, Ability _ability, const XMINT2& _topLeft)
  {
    constexpr std::int32_t ICON_INSET = (ABILITY_SLOT_PIXELS - ABILITY_FIRST.width) / 2;
    const AbilityReadiness readiness = ReadinessOf(_ability, _state, m_selection.ContactIndex(), m_rocks);
    const bool isReachable = readiness.targetBlock == Silence::None;
    const bool isReady = isReachable && readiness.delay == AbilityDelay::None;
    const bool isMoment = (_ability == Ability::Cannon && m_isAttacking) || readiness.isMoment;

    Tint edge = isReady ? TEXT_COLOR : (isReachable ? QUIET_TEXT_COLOR : EMPTY_BAR_COLOR);
    edge = isMoment ? QUEST_COLOR : edge;
    AddBar({_topLeft.x - 1, _topLeft.y - 1}, ABILITY_SLOT_PIXELS + 2, ABILITY_SLOT_PIXELS + 2, edge);
    AddBar(_topLeft, ABILITY_SLOT_PIXELS, ABILITY_SLOT_PIXELS, TEXT_SHADOW_COLOR);
    SpriteRect icon = ABILITY_FIRST;
    icon.x += (static_cast<std::int32_t>(_ability) - 1) * icon.width;
    Add(icon, {_topLeft.x + ICON_INSET, _topLeft.y + ICON_INSET}, isReachable ? TEXT_COLOR : QUIET_TEXT_COLOR);
    // The shade goes down until the ability is ready.
    constexpr Tint SHADE{6, 6, 16, 190};
    const std::int32_t shadeHeight = WholePixel(readiness.waitFraction * static_cast<float>(ABILITY_SLOT_PIXELS));
    if (shadeHeight > 0)
    {
      AddBar({_topLeft.x, _topLeft.y + ABILITY_SLOT_PIXELS - shadeHeight}, ABILITY_SLOT_PIXELS, shadeHeight, SHADE);
    }
    // The timer is read without a color, and a cross says the selected target is in the way of using this button.
    constexpr std::int32_t BOTTOM_INSET = 7;
    const std::int32_t right = _topLeft.x + ABILITY_SLOT_PIXELS - 1;
    const std::int32_t bottom = _topLeft.y + ABILITY_SLOT_PIXELS - BOTTOM_INSET;
    if (readiness.delay != AbilityDelay::None)
    {
      const std::string seconds = AbilitySecondsText(readiness.waitSeconds);
      const std::int32_t width = TextWidth(Small(), seconds);
      AddBar({right - width - 1, bottom - 1}, width + 2, BOTTOM_INSET + 1, TEXT_SHADOW_COLOR);
      AddTextRight(Small(), seconds, {right, bottom}, TEXT_COLOR);
    }
    if (!isReachable)
    {
      AddTextRight(Small(), "x", {right, _topLeft.y + 2}, QUIET_TEXT_COLOR);
    }
    if (readiness.isHeatSlowed)
    {
      AddTextRight(Small(), "!", {right - (isReachable ? 0 : TextWidth(Small(), "x ")), _topLeft.y + 2}, HOT_COLOR);
    }
    if (readiness.isQueued)
    {
      constexpr std::array<std::uint8_t, 5> QUEUED_SHAPE{0b10000, 0b11000, 0b11100, 0b11000, 0b10000};
      AddShape({_topLeft.x + 1, bottom + 1}, QUEUED_SHAPE, QUEST_COLOR);
    }
    const AbilityText& text = TextOf(_ability);
    const std::string_view name = AbilityName(_ability, m_isAttacking);
    AddText(Small(), text.key, {_topLeft.x + 2, _topLeft.y + 2}, QUEST_COLOR);
    const std::int32_t middle = _topLeft.x + ABILITY_SLOT_PIXELS / 2;
    AddText(Small(), name, {middle - TextWidth(Small(), name) / 2, _topLeft.y + ABILITY_SLOT_PIXELS + 3},
            isMoment ? QUEST_COLOR : (isReady ? TEXT_COLOR : QUIET_TEXT_COLOR));
  }

  void BattleView::AddKnownAbilities(const BattleSnapshot& _state)
  {
    const AbilityBarLayout bar = KnownAbilityBar(_state, m_actionBarTop);
    for (std::size_t i = 0; i < bar.count; ++i)
    {
      AddAbility(_state, bar.buttons[i].ability, bar.buttons[i].area.topLeft);
    }
  }

  std::optional<Ability> BattleView::HoveredAbility(const BattleSnapshot& _state, const XMINT2& _mousePixel) const noexcept
  {
    if (_state.ship.isPod || _state.isDocked || _state.outcome == Outcome::Lost || (_state.outcome == Outcome::Won && !IsPlaying(_state)) ||
        m_showsKeys || m_showsSkills || m_isSteering)
    {
      return std::nullopt;
    }
    const AbilityBarLayout bar = KnownAbilityBar(_state, m_actionBarTop);
    for (std::size_t i = 0; i < bar.count; ++i)
    {
      if (bar.buttons[i].area.Contains(_mousePixel))
      {
        return bar.buttons[i].ability;
      }
    }
    return std::nullopt;
  }

  void BattleView::AddAbilityDetail(const BattleSnapshot& _state, Ability _ability, std::int32_t _bottom)
  {
    const AbilityReadiness readiness = ReadinessOf(_ability, _state, m_selection.ContactIndex(), m_rocks);
    const std::string detail = DescribeAbility(_ability, _state, readiness, m_isAttacking);
    const Alphabet& letters = TextWidth(Large(), detail) <= SCREEN_WIDTH - 2 * PANEL_MARGIN ? Large() : Small();
    const std::int32_t width = TextWidth(letters, detail) + 2 * PANEL_MARGIN;
    const std::int32_t top = _bottom - ABILITY_DETAIL_HEIGHT;
    AddBar({(SCREEN_WIDTH - width) / 2, top}, width, ABILITY_DETAIL_HEIGHT, PANEL_COLOR);
    const Tint tint = readiness.targetBlock != Silence::None ? WARM_COLOR : (readiness.isHeatSlowed ? HOT_COLOR : TEXT_COLOR);
    AddTextCentered(letters, detail, top + 3, tint);
  }

  void BattleView::AddActionBar(const BattleSnapshot& _state)
  {
    if (_state.outcome == Outcome::Lost || (_state.outcome == Outcome::Won && !IsPlaying(_state)))
    {
      return;
    }
    constexpr std::int32_t WIDTH = static_cast<std::int32_t>(ABILITY_COUNT) * ABILITY_PITCH_PIXELS + 2; // With all of them.
    constexpr std::int32_t LEFT = (SCREEN_WIDTH - WIDTH) / 2;
    AddKnownAbilities(_state);
    if (_state.story.IsCalling())
    {
      constexpr XMINT2 CALL{LEFT + WIDTH + PANEL_MARGIN + 6, ACTION_BAR_TOP + 7};
      const bool isReady = _state.callSeconds <= 0.0F;
      const std::string call =
        isReady ? std::string(TextOf(TextId::FightCall))
                : FillText(TextOf(TextId::FightCallAgain), {{"seconds", std::format("{:.0f}", std::ceil(_state.callSeconds))}});
      AddBar({CALL.x - 4, CALL.y - 4}, TextWidth(Large(), call) + 8, 15, PANEL_COLOR);
      AddText(Large(), call, CALL, isReady ? TEXT_COLOR : QUIET_TEXT_COLOR);
    }
  }

  void BattleView::AddListening(const BattleSnapshot& _state, bool _showPanel, std::int32_t _bottom)
  {
    constexpr float RADIUS_PIXELS = 30.0F;
    if (_state.hearing == Hearing::Listening)
    {
      AddRing(OnScreen(_state.ship.flight.position), RADIUS_PIXELS, _state.listenFraction, SCANNER_COLOR);
    }
    if (!_showPanel)
    {
      return;
    }
    constexpr std::int32_t LINE_HEIGHT = 11;
    constexpr std::int32_t WIDTH = 196;
    const XMINT2 area{(SCREEN_WIDTH - WIDTH) / 2, _bottom - LISTENING_PANEL_HEIGHT};
    const std::int32_t left = area.x + PANEL_MARGIN;
    AddBar(area, WIDTH, LISTENING_PANEL_HEIGHT, PANEL_COLOR);
    std::int32_t y = area.y + 4;
    AddText(Small(), TextOf(TextId::ListeningTitle), {left, y}, QUIET_TEXT_COLOR);
    for (const auto& [text, isMet] : ListeningConditions(_state))
    {
      y += LINE_HEIGHT;
      // A full box is done, and an empty one is not.
      AddBar({left, y + 1}, 7, 7, isMet ? SCANNER_COLOR : QUEST_COLOR);
      if (!isMet)
      {
        AddBar({left + 1, y + 2}, 5, 5, EMPTY_BAR_COLOR);
      }
      AddText(Large(), text, {left + 13, y}, isMet ? SCANNER_COLOR : QUEST_COLOR);
    }
    constexpr std::int32_t BAR_WIDTH = WIDTH - 2 * PANEL_MARGIN;
    AddBar({left, y + LINE_HEIGHT + 3}, BAR_WIDTH, 4, EMPTY_BAR_COLOR);
    AddBar({left, y + LINE_HEIGHT + 3}, WholePixel(_state.listenFraction * static_cast<float>(BAR_WIDTH)), 4, SCANNER_COLOR);
  }

  void BattleView::AddRing(const XMINT2& _center, float _radiusPixels, float _fraction, Tint _tint)
  {
    constexpr std::int32_t DOT_COUNT = 40;
    const std::int32_t lit = WholePixel(std::clamp(_fraction, 0.0F, 1.0F) * static_cast<float>(DOT_COUNT));
    for (std::int32_t i = 0; i < lit; ++i)
    {
      const float angle = XM_2PI * static_cast<float>(i) / static_cast<float>(DOT_COUNT) - XM_PIDIV2;
      AddBar({_center.x + WholePixel(std::cos(angle) * _radiusPixels), _center.y + WholePixel(std::sin(angle) * _radiusPixels)}, 2, 2,
             _tint);
    }
  }

  void BattleView::AddPointer(const XMINT2& _pixel)
  {
    if (!m_isSteering)
    {
      AddArrow(_pixel, TEXT_COLOR);
      return;
    }
    constexpr std::int32_t GAP = 3;
    constexpr std::int32_t ARM = 4;
    AddBar({_pixel.x - GAP - ARM + 1, _pixel.y}, ARM, 1, TEXT_COLOR);
    AddBar({_pixel.x + GAP, _pixel.y}, ARM, 1, TEXT_COLOR);
    AddBar({_pixel.x, _pixel.y - GAP - ARM + 1}, 1, ARM, TEXT_COLOR);
    AddBar({_pixel.x, _pixel.y + GAP}, 1, ARM, TEXT_COLOR);
  }

  void BattleView::AddFriendBars(const BattleSnapshot& _state)
  {
    constexpr std::int32_t WIDTH = 40;
    constexpr std::int32_t BELOW = 30;
    for (const Friend& other : _state.friends)
    {
      const XMINT2 ship = OnScreen(other.position);
      if (!AddEdgeArrow(_state, other.position, TextOf(TextId::PlaceFriend), Mark::Friend, FRIEND_COLOR))
      {
        continue;
      }
      AddBar({ship.x - WIDTH / 2, ship.y + BELOW}, WIDTH, 3, EMPTY_BAR_COLOR);
      AddBar({ship.x - WIDTH / 2, ship.y + BELOW}, WholePixel(other.hullFraction * static_cast<float>(WIDTH)), 3, HULL_COLOR);
    }
  }

  void BattleView::SetNotes(std::vector<std::string> _notes) noexcept
  {
    m_notes = std::move(_notes);
  }

  void BattleView::AddNotes()
  {
    const ScreenArea area = NotesArea(*this, m_notes);
    if (m_notes.empty())
    {
      return;
    }
    constexpr std::int32_t LINE_HEIGHT = 9;
    constexpr std::int32_t MARGIN = 6;
    AddBar(area.topLeft, area.size.x, area.size.y, PANEL_COLOR);
    std::int32_t y = 5;
    for (const std::string& note : m_notes)
    {
      AddText(Small(), note, {SCREEN_WIDTH - TextWidth(Small(), note) - MARGIN, y}, TEXT_COLOR);
      y += LINE_HEIGHT;
    }
  }

  BattleView::CrewRibbon BattleView::CrewOf(const BattleSnapshot& _state, const FlightHints& _hints) const
  {
    CrewRibbon ribbon;
    if (!IsPlaying(_state))
    {
      return ribbon;
    }
    std::string_view text;
    if (m_calloutIsWarning && !m_callout.empty())
    {
      text = m_callout;
      ribbon.tint = WARM_COLOR;
    }
    else if (_hints.prompt == LocalPrompt::Attack && !_hints.showsFind && !_hints.hoveredAbility.has_value())
    {
      // Results, new keys and explanations wait while there is something that needs doing.
      if (m_heardSeconds > 0.0F)
      {
        text = m_heard;
        ribbon.hasHeardLine = true;
      }
      else if (m_newKeySeconds > 0.0F)
      {
        text = TextOf(m_newKey);
        ribbon.hasNewKey = true;
        ribbon.tint = QUEST_COLOR;
      }
      else if (!m_growth.Headline().empty())
      {
        text = m_growth.Headline();
        ribbon.tint = QUEST_COLOR;
      }
      else
      {
        text = m_callout;
      }
    }
    if (text.empty())
    {
      return ribbon;
    }

    constexpr std::int32_t GAP = 5;
    constexpr std::int32_t MIN_LINE_WIDTH = 110;
    constexpr std::int32_t LINE_HEIGHT = 11;
    const ScreenArea quest = QuestArea(*this, QuestOf(_state));
    const ScreenArea notes = NotesArea(*this, m_notes);
    std::int32_t left = quest.Right() + GAP;
    std::int32_t right = SCREEN_WIDTH - GAP;
    if (!m_notes.empty())
    {
      right = std::min(right, notes.topLeft.x - GAP);
    }
    std::int32_t top = GAP;
    if (right - left < MIN_LINE_WIDTH + 2 * PANEL_MARGIN)
    {
      top = std::max({quest.Bottom(), notes.Bottom(), m_lockerBottom}) + GAP;
      left = GAP;
      right = SCREEN_WIDTH - GAP;
    }
    ribbon.lines = WrapText(Large(), text, right - left - 2 * PANEL_MARGIN);
    std::int32_t width = 0;
    for (const std::string_view line : ribbon.lines)
    {
      width = std::max(width, TextWidth(Large(), line));
    }
    width += 2 * PANEL_MARGIN;
    const std::int32_t x = std::max(left, std::min(CENTER_X - width / 2, right - width));
    ribbon.area = {{x, top}, {width, static_cast<std::int32_t>(ribbon.lines.size()) * LINE_HEIGHT + 7}};
    return ribbon;
  }

  void BattleView::ReserveInterface(const BattleSnapshot& _state, const CrewRibbon& _crew)
  {
    m_arrowObstacles.push_back(QuestArea(*this, QuestOf(_state)));
    if (m_lockerBottom > HOLD_TOP)
    {
      m_arrowObstacles.push_back({{0, HOLD_TOP}, {HOLD_WIDTH, m_lockerBottom - HOLD_TOP}});
    }
    if (!m_notes.empty())
    {
      m_arrowObstacles.push_back(NotesArea(*this, m_notes));
    }
    if (const std::optional<ScreenArea> selected = SelectedArea(_state); selected.has_value())
    {
      m_arrowObstacles.push_back(*selected);
    }
    if (!_crew.lines.empty())
    {
      m_arrowObstacles.push_back(_crew.area);
    }
  }

  void BattleView::ReserveDetails(const FlightHints& _hints)
  {
    if (_hints.showsFind)
    {
      const std::int32_t height = _hints.isFindCompact ? COMPACT_FIND_PANEL_HEIGHT : FIND_PANEL_HEIGHT;
      m_arrowObstacles.push_back({{CENTER_X - DETAIL_WIDTH / 2, _hints.findBottom - height}, {DETAIL_WIDTH, height}});
    }
    if (_hints.hoveredAbility.has_value())
    {
      m_arrowObstacles.push_back(
        {{CENTER_X - DETAIL_WIDTH / 2, _hints.abilityBottom - ABILITY_DETAIL_HEIGHT}, {DETAIL_WIDTH, ABILITY_DETAIL_HEIGHT}});
    }
    if (_hints.prompt == LocalPrompt::Listening)
    {
      constexpr std::int32_t WIDTH = 196;
      m_arrowObstacles.push_back(
        {{CENTER_X - WIDTH / 2, _hints.listeningBottom - LISTENING_PANEL_HEIGHT}, {WIDTH, LISTENING_PANEL_HEIGHT}});
    }
  }

  void BattleView::AddCrew(const CrewRibbon& _crew)
  {
    if (_crew.lines.empty())
    {
      return;
    }
    constexpr std::int32_t LINE_HEIGHT = 11;
    const ScreenArea& area = _crew.area;
    AddBar(area.topLeft, area.size.x, area.size.y, PANEL_COLOR);
    std::int32_t y = area.topLeft.y + 4;
    for (const std::string_view line : _crew.lines)
    {
      AddText(Large(), line, {area.Middle().x - TextWidth(Large(), line) / 2, y}, _crew.tint);
      y += LINE_HEIGHT;
    }
  }

  std::int32_t BattleView::GrowthTop() const noexcept
  {
    const auto lineCount = static_cast<std::int32_t>(m_growth.Lines().size());
    return CornerTop() - (lineCount > 0 ? lineCount * GROWTH_LINE_HEIGHT + 3 : 0);
  }

  void BattleView::AddGrowth(const BattleSnapshot& _state)
  {
    constexpr std::array<Tint, 3> TONES{TEXT_COLOR, SCANNER_COLOR, QUEST_COLOR};
    if (!AreBarsAtShip()) // In a fight nobody needs it.
    {
      const Progress& progress = _state.ship.progress;
      const std::int32_t top = CornerTop() + 3 * CORNER_LINE_HEIGHT + 2;
      AddText(Small(), FillText(TextOf(TextId::GrowthLevel), {{"level", std::to_string(progress.level)}}), {CORNER_LEFT, top - 1},
              QUEST_COLOR);
      const bool isHighest = progress.level >= HIGHEST_LEVEL;
      const float fraction = isHighest ? 1.0F : progress.experience / ExperienceNeeded(progress.level);
      AddBar({CORNER_BAR_LEFT, top + 1}, CORNER_BAR_WIDTH, 1, EMPTY_BAR_COLOR);
      AddBar({CORNER_BAR_LEFT, top + 1}, WholePixel(fraction * static_cast<float>(CORNER_BAR_WIDTH)), 1, QUEST_COLOR);
    }

    const std::span<const GrowthLines::Line> lines = m_growth.Lines();
    std::int32_t y = GrowthTop();
    for (const GrowthLines::Line& line : lines)
    {
      AddText(Small(), line.text, {CORNER_LEFT, y}, TONES[static_cast<std::size_t>(line.tone)]);
      y += GROWTH_LINE_HEIGHT;
    }
  }

  void BattleView::AddSkills(const Progress& _progress)
  {
    constexpr std::int32_t MARGIN = 16;
    constexpr std::int32_t HEAD_HEIGHT = 24;
    constexpr std::int32_t FIRST_TOP = 60;
    constexpr std::int32_t ROW_HEIGHT = 44;
    constexpr std::int32_t RIGHT = SCREEN_WIDTH - MARGIN;
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, GROUND_COLOR);
    AddBar({0, 0}, SCREEN_WIDTH, HEAD_HEIGHT, HEAD_COLOR);
    const std::string title = FillText(TextOf(TextId::SkillsTitle), {{"level", std::to_string(_progress.level)}});
    AddText(Large(), title, {MARGIN, 8}, QUEST_COLOR);
    const bool isHighest = _progress.level >= HIGHEST_LEVEL;
    const float needed = ExperienceNeeded(_progress.level);
    constexpr std::int32_t BAR_WIDTH = 120;
    const std::int32_t barLeft = MARGIN + TextWidth(Large(), title) + MARGIN;
    AddBar({barLeft, 9}, BAR_WIDTH, 5, TEXT_SHADOW_COLOR);
    AddBar({barLeft, 9}, WholePixel((isHighest ? 1.0F : _progress.experience / needed) * static_cast<float>(BAR_WIDTH)), 5, QUEST_COLOR);
    AddText(Small(),
            isHighest ? std::string(TextOf(TextId::SkillsHighest))
                      : FillText(TextOf(TextId::SkillsExperience), {{"points", std::format("{:.0f}", std::floor(_progress.experience))},
                                                                    {"needed", std::format("{:.0f}", needed)},
                                                                    {"level", std::to_string(_progress.level + 1)}}),
            {barLeft + BAR_WIDTH + 8, 9}, TEXT_COLOR);
    AddTextRight(Small(), TextOf(TextId::SkillsBack), {RIGHT, 9}, TEXT_COLOR);

    AddText(Small(),
            FillText(TextOf(TextId::SkillsLimit),
                     {{"level", std::to_string(_progress.level)}, {"limit", std::to_string(SkillLimitAt(_progress.level))}}),
            {MARGIN, 36}, QUIET_TEXT_COLOR);
    for (std::size_t i = 0; i < SKILL_COUNT; ++i)
    {
      AddSkill(_progress, static_cast<Skill>(i), FIRST_TOP + static_cast<std::int32_t>(i) * ROW_HEIGHT);
    }
    AddText(Small(), TextOf(TextId::SkillsGoesOn), {MARGIN, SCREEN_HEIGHT - 16}, QUIET_TEXT_COLOR);
  }

  void BattleView::AddSkill(const Progress& _progress, Skill _skill, std::int32_t _top)
  {
    constexpr std::int32_t LEFT = 16;
    constexpr std::int32_t BAR_LEFT = 100;
    constexpr std::int32_t BAR_WIDTH = 150;
    constexpr std::int32_t NUMBER_LEFT = BAR_LEFT + BAR_WIDTH + 8;
    constexpr std::int32_t TEXT_LEFT = 330;
    const SkillText& text = TextOf(_skill);
    const SkillProgress& skill = _progress.Of(_skill);
    const int limit = SkillLimitAt(_progress.level);
    const bool isAtLimit = skill.points >= limit;
    const auto barOf = [](float _fraction) { return WholePixel(_fraction * static_cast<float>(BAR_WIDTH)); };
    const bool isNewest = m_lastGrown == _skill; // What you learned last, so that it need not be looked for.
    if (isNewest)
    {
      constexpr std::int32_t HEIGHT = 32;
      AddPanel(*this, {{LEFT - 8, _top - 7}, {SCREEN_WIDTH - 2 * (LEFT - 8), HEIGHT}}, {.fill = HEAD_COLOR});
      AddBar({LEFT - 8, _top - 7}, 2, HEIGHT, QUEST_COLOR);
    }
    AddText(Large(), text.name, {LEFT, _top}, isNewest ? QUEST_COLOR : TEXT_COLOR);
    AddText(Small(), text.person, {LEFT, _top + 13}, QUIET_TEXT_COLOR);
    AddBar({BAR_LEFT, _top + 1}, BAR_WIDTH, 6, EMPTY_BAR_COLOR);
    AddBar({BAR_LEFT, _top + 1}, barOf(static_cast<float>(skill.points) / static_cast<float>(limit)), 6, SCANNER_COLOR);
    AddText(Small(), FillText(TextOf(TextId::SkillsPoints), {{"points", std::to_string(skill.points)}, {"limit", std::to_string(limit)}}),
            {NUMBER_LEFT, _top + 1}, TEXT_COLOR);
    AddBar({BAR_LEFT, _top + 14}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
    AddBar({BAR_LEFT, _top + 14}, barOf(isAtLimit ? 0.0F : skill.practice / PracticeNeeded(skill.points)), 2, QUEST_COLOR);
    AddText(Small(), TextOf(isAtLimit ? TextId::SkillsNextLevel : TextId::SkillsPractice), {NUMBER_LEFT, _top + 12}, QUIET_TEXT_COLOR);
    AddText(Small(), FillText(TextOf(TextId::SkillsGain), {{"gain", std::string(text.gain)}, {"percent", std::to_string(skill.points)}}),
            {TEXT_LEFT, _top + 1}, HULL_COLOR);
    AddText(Small(), text.practice, {TEXT_LEFT, _top + 12}, QUIET_TEXT_COLOR);
  }

  void BattleView::AddQuest(const BattleSnapshot& _state)
  {
    const QuestLines quest = QuestOf(_state);
    // A rock may pass behind it. Each line has its own ground, no wider than it needs.
    AddBar({0, 2}, TextWidth(Large(), quest.action) + 9, 13, PANEL_COLOR);
    AddBar({0, 15}, TextWidth(Small(), quest.visibility) + 9, 9, PANEL_COLOR);
    if (!quest.question.empty())
    {
      AddBar({0, 24}, TextWidth(Small(), quest.question) + 9, 9, PANEL_COLOR);
    }
    AddText(Large(), quest.action, {6, 5}, QUEST_COLOR);
    // Who is seen, and why, is the heart of this fight. So it is always on the screen.
    AddText(Small(), quest.visibility, {6, 17}, quest.seenTint);
    AddText(Small(), quest.question, {6, 26}, QUIET_TEXT_COLOR);
  }

  void BattleView::AddMessage(const BattleSnapshot& _state)
  {
    const bool isWaiting = _state.outcome == Outcome::Waiting;
    if (IsPlaying(_state) && !m_showsKeys)
    {
      return;
    }
    struct Line
    {
      std::string_view text;
      Tint tint;
    };
    std::vector<Line> lines;
    std::string result; // Holds what a line shows.
    const bool isSalvage = _state.scenario == Scenario::Salvage;
    if (isWaiting || m_showsKeys)
    {
      lines = {
        {!isSalvage ? TextOf(TextId::KeysThreeRaiders) : QuestionOf(_state), QUEST_COLOR},
        {TextOf(TextId::KeysFly), TEXT_COLOR},
        {TextOf(TextId::KeysSelect), TEXT_COLOR},
        {TextOf(TextId::KeysAttack), TEXT_COLOR},
        {TextOf(TextId::KeysLance), TEXT_COLOR},
        {TextOf(TextId::KeysVent), TEXT_COLOR},
        {TextOf(TextId::KeysWatch), TEXT_COLOR},
        {TextOf(TextId::KeysBurst), TEXT_COLOR},
      };
      if (isSalvage)
      {
        lines.push_back({TextOf(TextId::KeysTake), TEXT_COLOR});
      }
      lines.push_back({TextOf(TextId::KeysLearned), TEXT_COLOR});
      if (m_hasTestKeys)
      {
        lines.push_back({TextOf(TextId::KeysRounds), QUIET_TEXT_COLOR});
      }
      lines.push_back({TextOf(isWaiting ? TextId::KeysStart : TextId::KeysClose), QUIET_TEXT_COLOR});
    }
    else
    {
      const bool hasWon = _state.outcome == Outcome::Won;
      result = FillText(TextOf(TextId::OverResult), {{"seconds", std::format("{:.0f}", _state.elapsedSeconds)},
                                                     {"percent", std::format("{:.0f}", _state.ship.HullFraction() * 100.0F)}});
      lines = {
        {TextOf(hasWon ? TextId::OverWon : TextId::OverLost), hasWon ? QUEST_COLOR : ENEMY_COLOR},
        {result, TEXT_COLOR},
        {TextOf(TextId::OverNext), TEXT_COLOR},
        {TextOf(TextId::OverAgain), QUIET_TEXT_COLOR},
      };
    }
    constexpr std::int32_t LINE_HEIGHT = 13;
    constexpr std::int32_t TOP = 44;
    std::int32_t width = 0;
    for (const Line& line : lines)
    {
      width = std::max(width, TextWidth(Large(), line.text) + 2 * PANEL_MARGIN);
    }
    AddPanel(*this, {{(SCREEN_WIDTH - width) / 2, TOP}, {width, static_cast<std::int32_t>(lines.size()) * LINE_HEIGHT + 10}},
             {.fill = {10, 13, 26, 240}, .frame = FRAME_COLOR});
    std::int32_t y = TOP + 7;
    for (const Line& line : lines)
    {
      AddTextCentered(Large(), line.text, y, line.tint);
      y += LINE_HEIGHT;
    }
  }

} // namespace Game
