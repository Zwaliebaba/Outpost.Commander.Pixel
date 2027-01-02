#include "pch.h"

#include "MapView.h"

#include "FirstEvening.h"
#include "GameTexts.h"
#include "GameTextures.h"
#include "RandomSequence.h"
#include "Warren.h"

using namespace DirectX;
using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr std::int32_t HEAD_HEIGHT = 20;
    constexpr std::int32_t MARGIN = 12;

    // The region is an ellipse, so that left on the map is left on the screen.
    constexpr XMINT2 MIDDLE{CENTER_X, 190};
    constexpr float PICTURE_PIXELS_PER_PIXEL = 9.0F;
    constexpr std::int32_t HALF_WIDTH = static_cast<std::int32_t>(ExploredRegion::HALF_WIDTH_PIXELS / PICTURE_PIXELS_PER_PIXEL);
    constexpr std::int32_t HALF_HEIGHT = HALF_WIDTH / 2;
    constexpr auto CELL_WIDTH = static_cast<std::int32_t>(ExploredRegion::CELL_WIDTH_PIXELS / PICTURE_PIXELS_PER_PIXEL);
    constexpr auto CELL_HEIGHT = static_cast<std::int32_t>(ExploredRegion::CELL_HEIGHT_PIXELS / PICTURE_PIXELS_PER_PIXEL);

    constexpr Tint SPACE_COLOR{7, 7, 16, 255};
    constexpr Tint DARK_COLOR{10, 11, 26, 255}; // Nobody has been there.
    constexpr Tint KNOWN_COLOR{18, 22, 46, 255};
    constexpr Tint KNOWN_EDGE_COLOR{36, 46, 84, 255};
    constexpr Tint GRID_COLOR{22, 40, 66, 255};
    constexpr Tint REGION_EDGE_COLOR{64, 84, 140, 255};
    constexpr Tint ROCK_COLOR{150, 140, 138, 255};
    constexpr Tint ROCK_SHADE_COLOR{74, 68, 76, 255};

    /// Half as wide as the region is this far above or below its middle. Zero outside it.
    std::int32_t HalfWidthAt(std::int32_t _y) noexcept
    {
      const float part = (static_cast<float>(_y) + 0.5F) / static_cast<float>(HALF_HEIGHT);
      return static_cast<std::int32_t>(std::sqrt(std::max(1.0F - part * part, 0.0F)) * static_cast<float>(HALF_WIDTH));
    }

    /// Calls for every stretch of cells that hang together, with where it begins and ends on the map, from the middle of the region and not
    /// wider than the region is there.
    template <typename Fn> void ForEachStretch(const ExploredRegion::Row& _row, std::int32_t _halfWidth, const Fn& _call)
    {
      for (std::size_t x = 0; x < _row.size(); ++x)
      {
        if (!_row[x])
        {
          continue;
        }
        const std::size_t first = x;
        while (x < _row.size() && _row[x])
        {
          ++x;
        }
        const std::int32_t left = std::max(static_cast<std::int32_t>(first) * CELL_WIDTH - HALF_WIDTH, -_halfWidth);
        const std::int32_t right = std::min(static_cast<std::int32_t>(x) * CELL_WIDTH - HALF_WIDTH, _halfWidth);
        if (left < right)
        {
          _call(left, right);
        }
      }
    }

    bool IsAttacked(const BattleSnapshot& _state) noexcept
    {
      return !_state.marks.empty() ||
             std::ranges::any_of(_state.contacts,
                                 [](const Contact& _contact) {
                                   return _contact.state == ContactState::Seen && _contact.isSeeingYou && _contact.noticeFraction >= 1.0F;
                                 });
    }

  } // namespace

  MapView::MapView(const GameTextures& _textures)
    : GameCanvas(_textures),
      m_rocks(BuildRockField())
  {
  }

  void MapView::Step(const BattleSnapshot& _state, const MapInput& _input) noexcept
  {
    constexpr float CORRECTION_SECONDS = 0.25F; // The server may set the clock of the client back a little, and that is no hit.
    const bool isAttacked = IsAttacked(_state);
    const bool isHit = _state.ship.sinceHurtSeconds < m_sinceHurtSeconds - CORRECTION_SECONDS;
    // Only the moment closes it, so in the middle of a fight it can be opened again.
    const bool isAlarm = (isAttacked && !m_wasAttacked) || isHit;
    m_wasAttacked = isAttacked;
    m_sinceHurtSeconds = _state.ship.sinceHurtSeconds;
    m_isOpen = _input.toggles != m_isOpen;
    if (_input.closes || isAlarm || _state.isDocked || !HasSalvage(_state.scenario) || _state.outcome == Outcome::Lost)
    {
      m_isOpen = false;
    }
  }

  XMINT2 MapView::PixelOf(const XMFLOAT2& _place) noexcept
  {
    const XMFLOAT2 picture = PictureOf(_place);
    const float across = picture.x / PICTURE_PIXELS_PER_PIXEL;
    const float down = picture.y / PICTURE_PIXELS_PER_PIXEL;
    const float outwards = std::hypot(across, 2.0F * down) / static_cast<float>(HALF_WIDTH);
    const float shrink = 1.0F / std::max(outwards, 1.0F);
    return {MIDDLE.x + static_cast<std::int32_t>(std::lround(across * shrink)),
            MIDDLE.y + static_cast<std::int32_t>(std::lround(down * shrink))};
  }

  std::span<const Sprite> MapView::Build(const BattleSnapshot& _state, const ExploredRegion& _explored, const XMINT2& _mousePixel)
  {
    Clear();
    AddStars();
    AddRegion(_explored);
    AddRocks(_explored);
    AddBar({0, 0}, SCREEN_WIDTH, HEAD_HEIGHT, EMPTY_BAR_COLOR);
    AddText(Large(), TextOf(TextId::MapTitle), {MARGIN, 7}, QUEST_COLOR);
    AddTextRight(Small(), TextOf(TextId::MapClose), {SCREEN_WIDTH - MARGIN, 8}, TEXT_COLOR);
    AddTextCentered(Large(), TextOf(TextId::MapRegion), MIDDLE.y - HALF_HEIGHT - 14, FRIEND_COLOR);
    AddEarth();
    AddPlaces(_state);
    AddShip(_state);
    if (const std::optional<EveningText> text = EveningOnMap(_state); text.has_value())
    {
      AddEveningBox(*this, *text);
    }
    else
    {
      AddText(Small(), TextOf(TextId::MapGoesOn), {MARGIN, SCREEN_HEIGHT - 13}, QUIET_TEXT_COLOR);
    }
    AddArrow(_mousePixel, TEXT_COLOR);
    return Sprites();
  }

  void MapView::AddStars()
  {
    constexpr std::uint32_t SEED = 3;
    constexpr int STAR_COUNT = 200;
    constexpr std::array<Tint, 3> COLORS{{{40, 42, 70, 255}, {58, 60, 92, 255}, {30, 30, 54, 255}}};
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, SPACE_COLOR);
    RandomSequence random(SEED);
    for (int i = 0; i < STAR_COUNT; ++i)
    {
      const auto x = static_cast<std::int32_t>(random.Below(SCREEN_WIDTH));
      const auto y = static_cast<std::int32_t>(random.Below(SCREEN_HEIGHT));
      AddBar({x, y}, 1, 1, COLORS[random.Below(static_cast<std::uint32_t>(COLORS.size()))]);
    }
  }

  void MapView::AddRegion(const ExploredRegion& _explored)
  {
    const auto& rows = _explored.Rows();
    for (std::int32_t y = -HALF_HEIGHT; y < HALF_HEIGHT; ++y)
    {
      const std::int32_t half = HalfWidthAt(y);
      const std::int32_t screenY = MIDDLE.y + y;
      const auto bar = [&](std::int32_t _left, std::int32_t _right, Tint _tint)
      { AddBar({MIDDLE.x + _left, screenY}, _right - _left, 1, _tint); };
      bar(-half, half, DARK_COLOR);

      const auto index = static_cast<std::size_t>((y + HALF_HEIGHT) / CELL_HEIGHT);
      const ExploredRegion::Row& row = rows[index];
      ForEachStretch(row, half,
                     [&](std::int32_t _left, std::int32_t _right)
                     {
                       bar(_left, _right, KNOWN_COLOR);
                       // Faint lines along the two directions of the region, as around the ship in flight. Every other row is enough.
                       constexpr std::int32_t LINE_GAP = 96;
                       for (std::int32_t side = y % 2 == 0 ? -1 : 2; side <= 1; side += 2)
                       {
                         const std::int32_t start = _left + (((side * 2 * y - _left) % LINE_GAP) + LINE_GAP) % LINE_GAP;
                         for (std::int32_t x = start; x + 1 < _right; x += LINE_GAP)
                         {
                           bar(x, x + 2, GRID_COLOR);
                         }
                       }
                       bar(_left, _left + 1, KNOWN_EDGE_COLOR);
                       bar(_right - 1, _right, KNOWN_EDGE_COLOR);
                     });
      // Where the cell above or below is dark, its side of this one is an edge too.
      const bool isTop = (y + HALF_HEIGHT) % CELL_HEIGHT == 0;
      const bool hasNeighbor = isTop ? index > 0 : index + 1 < rows.size();
      const ExploredRegion::Row neighbor = hasNeighbor ? rows[isTop ? index - 1 : index + 1] : ExploredRegion::Row{};
      ForEachStretch(row & ~neighbor, half, [&](std::int32_t _left, std::int32_t _right) { bar(_left, _right, KNOWN_EDGE_COLOR); });

      // The edge of the region runs on until the next row outwards begins.
      const std::int32_t next = HalfWidthAt(y < 0 ? y - 1 : y + 1);
      const std::int32_t length = std::max(half - next, 1);
      bar(-half, -half + length, REGION_EDGE_COLOR);
      bar(half - length, half, REGION_EDGE_COLOR);
    }
  }

  void MapView::AddRocks(const ExploredRegion& _explored)
  {
    for (const Rock& rock : m_rocks)
    {
      if (!_explored.Has(rock.position))
      {
        continue;
      }
      const auto size = static_cast<std::int32_t>(
        std::ranges::count_if(ROCK_RADIUS_UNITS, [&](float _radiusUnits) { return rock.radiusUnits >= _radiusUnits; }));
      const XMINT2 pixel = PixelOf(rock.position);
      AddBar(pixel, size, size, size > 1 ? ROCK_SHADE_COLOR : ROCK_COLOR);
      AddBar(pixel, std::max(size - 1, 1), std::max(size - 1, 1), ROCK_COLOR);
    }
  }

  void MapView::AddPlaces(const BattleSnapshot& _state)
  {
    AddPlace(OUTPOST_PLACE, Mark::Home, TextOf(_state.story.power == Power::Dark ? TextId::PlaceOutpost : TextId::PlaceHome), TEXT_COLOR);
    if (_state.story.trail >= Trail::WarrenSeen)
    {
      AddPlace(WARREN_PLACE, Mark::Raider, TextOf(TextId::MapHidingPlace), ENEMY_COLOR);
    }

    if (const std::optional<XMFLOAT2> courier = CourierOnMap(_state); courier.has_value())
    {
      constexpr std::int32_t DOT_COUNT = 24;
      const XMINT2 from = PixelOf(DOCK_PLACE);
      const XMINT2 to = PixelOf(*courier);
      for (std::int32_t i = 2; i < DOT_COUNT; ++i) // Not below the marks at its ends.
      {
        AddBar({from.x + (to.x - from.x) * i / (DOT_COUNT + 1), from.y + (to.y - from.y) * i / (DOT_COUNT + 1)}, 2, 1, QUEST_COLOR);
      }
      AddPlace(*courier, Mark::Task, TextOf(TextId::CourierName), QUEST_COLOR);
    }

    if (HasWreckAtHome(_state.story) && _state.story.secondShip.NeedsIce())
    {
      AddPlace(ICE_PLACE, Mark::Task, TextOf(TextId::RepairIce), QUEST_COLOR);
    }

    // The signal alone is no place yet. It has a name once somebody was there, for the breaker or for a find.
    const bool isSearched = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state != FindState::Unknown; });
    if (!isSearched && _state.story.power < Power::BreakerAboard)
    {
      return;
    }
    std::size_t leftCount = 0;
    std::optional<XMFLOAT2> lost;
    for (std::size_t i = 0; isSearched && i < FIND_COUNT; ++i)
    {
      const Find& find = _state.finds[i];
      if (IsInWreck(find, i))
      {
        ++leftCount;
      }
      else if (find.state == FindState::Floating)
      {
        lost = find.position; // What falls together lies together, so one mark says enough.
      }
    }
    AddPlace(WRECK_PLACE, Mark::Place, TextOf(TextId::PlaceWreck), leftCount > 0 ? TEXT_COLOR : QUIET_TEXT_COLOR);
    if (leftCount > 0)
    {
      const std::string text = leftCount == 1 ? std::string(TextOf(TextId::MapFindLeft))
                                              : FillText(TextOf(TextId::MapFindsLeft), {{"count", std::to_string(leftCount)}});
      const XMINT2 pixel = PixelOf(WRECK_PLACE);
      AddText(Small(), text, {pixel.x - TextWidth(Small(), text) / 2, pixel.y - 24}, QUEST_COLOR);
    }
    if (lost.has_value())
    {
      AddPlace(*lost, Mark::Task, TextOf(TextId::PlaceLeftBehind), QUEST_COLOR);
    }
  }

  void MapView::AddPlace(const XMFLOAT2& _place, Mark _mark, std::string_view _name, Tint _tint)
  {
    constexpr std::int32_t HALF_MARK = 3;
    const XMINT2 pixel = PixelOf(_place);
    AddMark({pixel.x - HALF_MARK, pixel.y - HALF_MARK}, _mark, _tint);
    AddText(Large(), _name, {pixel.x - TextWidth(Large(), _name) / 2, pixel.y - 14}, _tint);
  }

  void MapView::AddEarth()
  {
    // So far away that it is a direction and no place. It says where in the universe this is.
    constexpr std::int32_t TOP = 30;
    constexpr std::int32_t TEXT_RIGHT = SCREEN_WIDTH - MARGIN - 16;
    Add(ARROW_FIRST, {SCREEN_WIDTH - MARGIN - ARROW_FIRST.width, TOP - 2}, QUIET_TEXT_COLOR);
    AddTextRight(Large(), TextOf(TextId::MapEarth), {TEXT_RIGHT, TOP}, QUIET_TEXT_COLOR);
    AddTextRight(Small(), TextOf(TextId::MapFromEarth), {TEXT_RIGHT, TOP + 11}, QUIET_TEXT_COLOR);
  }

  void MapView::AddShip(const BattleSnapshot& _state)
  {
    const XMINT2 pixel = PixelOf(ShipInRegion(_state));
    const float heading = _state.ship.flight.headingRadians;
    const XMFLOAT2 ahead = PictureOf({std::cos(heading), std::sin(heading)});
    constexpr float ARROWS_PER_RADIAN = static_cast<float>(ARROW_COUNT) / XM_2PI;
    const auto turn = static_cast<std::int32_t>(std::lround(std::atan2(ahead.y, ahead.x) * ARROWS_PER_RADIAN));
    SpriteRect arrow = ARROW_FIRST;
    arrow.x += (turn + ARROW_COUNT) % ARROW_COUNT * arrow.width;
    AddCentered(arrow, pixel, HULL_COLOR);
    const std::string_view name = TextOf(TextId::MapYou);
    AddText(Large(), name, {pixel.x - TextWidth(Large(), name) / 2, pixel.y + 9}, HULL_COLOR);
  }

} // namespace Game
