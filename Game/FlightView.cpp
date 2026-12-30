#include "pch.h"

#include "FlightView.h"

#include "SceneTarget.h"
#include "SpriteSheet.h"

#include <format>

namespace Game
{

namespace
{

using Engine::SpriteRect;
using Engine::Tint;

constexpr std::int32_t SCREEN_WIDTH = Engine::SCENE_WIDTH_PIXELS;
constexpr std::int32_t SCREEN_HEIGHT = Engine::SCENE_HEIGHT_PIXELS;
constexpr std::int32_t CENTER_X = SCREEN_WIDTH / 2;
constexpr std::int32_t CENTER_Y = SCREEN_HEIGHT / 2;

// The colors have a fixed meaning (Design/06-Art-Direction.md).
constexpr Tint TEXT_COLOR{232, 236, 248, 255};
constexpr Tint QUIET_TEXT_COLOR{146, 154, 184, 255};
constexpr Tint QUEST_COLOR{255, 206, 84, 255};
constexpr Tint SCANNER_COLOR{96, 210, 236, 255};
constexpr Tint PANEL_COLOR{10, 12, 28, 205};
constexpr Tint EMPTY_BAR_COLOR{34, 38, 60, 255};

/// The smallest whole number not below zero with the same remainder.
constexpr std::int32_t Wrap(std::int32_t _value, std::int32_t _size) noexcept
{
  const std::int32_t rest = _value % _size;
  return rest < 0 ? rest + _size : rest;
}

constexpr std::int32_t WholePixel(float _value) noexcept
{
  return static_cast<std::int32_t>(_value < 0.0F ? _value - 0.5F : _value + 0.5F);
}

std::int32_t TextWidth(std::string_view _text) noexcept
{
  return static_cast<std::int32_t>(_text.size()) * GLYPH_FIRST.width;
}

} // namespace

void FlightView::Follow(const ShipState& _ship, float _frameSeconds) noexcept
{
  // Look ahead in the direction of flight, but slowly, or every turn throws the picture around.
  constexpr float LEAD_SECONDS = 0.35F;
  constexpr float EASE_PER_SECOND = 2.0F;
  const Vector2 wanted = WorldToScreen(_ship.velocity) * LEAD_SECONDS;
  m_lead = m_lead + (wanted - m_lead) * (1.0F - std::exp(-EASE_PER_SECOND * _frameSeconds));

  // Ship and lead are rounded apart. Rounded together, the ship would shiver by a pixel while it flies.
  const Vector2 ship = WorldToScreen(_ship.position);
  m_camera = {WholePixel(ship.x) + WholePixel(m_lead.x), WholePixel(ship.y) + WholePixel(m_lead.y)};
}

std::span<const Engine::Sprite> FlightView::Build(const FlightCourse& _course)
{
  m_sprites.clear();
  AddBackground();
  AddGrid(_course.Ship().position);
  AddObjects(_course);
  AddTarget(_course);
  AddReadout(_course);
  return m_sprites;
}

FlightView::Pixel FlightView::OnScreen(Vector2 _world) const noexcept
{
  const Vector2 screen = WorldToScreen(_world);
  return {WholePixel(screen.x) - m_camera.x + CENTER_X, WholePixel(screen.y) - m_camera.y + CENTER_Y};
}

void FlightView::Add(const SpriteRect& _source, Pixel _topLeft, Tint _tint)
{
  const bool isVisible =
    _topLeft.x < SCREEN_WIDTH && _topLeft.y < SCREEN_HEIGHT && _topLeft.x + _source.width > 0 && _topLeft.y + _source.height > 0;
  if (isVisible)
  {
    m_sprites.push_back({_topLeft.x, _topLeft.y, _source.width, _source.height, _source, _tint});
  }
}

void FlightView::AddCentered(const SpriteRect& _source, Pixel _center, Tint _tint)
{
  Add(_source, {_center.x - _source.width / 2, _center.y - _source.height / 2}, _tint);
}

void FlightView::AddBar(Pixel _topLeft, std::int32_t _width, std::int32_t _height, Tint _tint)
{
  if (_width > 0)
  {
    m_sprites.push_back({_topLeft.x, _topLeft.y, _width, _height, WHITE, _tint});
  }
}

void FlightView::AddText(std::string_view _text, Pixel _topLeft, Tint _tint)
{
  for (const char character : _text)
  {
    if (character > ' ' && character <= '_')
    {
      SpriteRect glyph = GLYPH_FIRST;
      glyph.x += (character - ' ') * glyph.width;
      Add(glyph, _topLeft, _tint);
    }
    _topLeft.x += GLYPH_FIRST.width;
  }
}

void FlightView::AddTextCentered(std::string_view _text, std::int32_t _y, Tint _tint)
{
  AddText(_text, {(SCREEN_WIDTH - TextWidth(_text)) / 2, _y}, _tint);
}

void FlightView::AddBackground()
{
  // Three layers of stars. The further away, the darker and the slower they pass.
  constexpr std::int32_t LAYER_COUNT = 3;
  constexpr std::int32_t STARS_PER_LAYER = 130;
  for (std::int32_t layer = 0; layer < LAYER_COUNT; ++layer)
  {
    const std::int32_t slowness = 12 - layer * 4;
    const auto brightness = static_cast<std::uint8_t>(90 + layer * 65);
    const Tint tint{brightness, brightness, 240, 255};
    std::uint32_t dice = 77U + static_cast<std::uint32_t>(layer);
    for (std::int32_t i = 0; i < STARS_PER_LAYER; ++i)
    {
      dice = dice * 1664525U + 1013904223U;
      const auto x = static_cast<std::int32_t>(dice >> 12U);
      dice = dice * 1664525U + 1013904223U;
      const auto y = static_cast<std::int32_t>(dice >> 12U);
      AddBar({Wrap(x - m_camera.x / slowness, SCREEN_WIDTH), Wrap(y - m_camera.y / slowness, SCREEN_HEIGHT)}, 1, 1, tint);
    }
  }

  constexpr std::int32_t PLANET_SLOWNESS = 20;
  constexpr Pixel PLANET_AT_START{-190, 200};
  Add(PLANET, {PLANET_AT_START.x - m_camera.x / PLANET_SLOWNESS, PLANET_AT_START.y - m_camera.y / PLANET_SLOWNESS});
}

void FlightView::AddGrid(Vector2 _around)
{
  // Faint and only near the ship: it shows speed and direction where there is nothing else to see it by.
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
      const Vector2 top{static_cast<float>(i) * CELL_UNITS, static_cast<float>(j) * CELL_UNITS};
      const float fade = 1.0F - Length(top - _around) / REACH_UNITS;
      if (fade > 0.0F)
      {
        const Pixel corner = OnScreen(top);
        Add(GRID_CELL, {corner.x - GRID_CELL.width / 2, corner.y}, {40, 170, 220, static_cast<std::uint8_t>(fade * BRIGHTEST)});
      }
    }
  }
}

void FlightView::AddObjects(const FlightCourse& _course)
{
  struct Object
  {
    Vector2 position;
    SpriteRect source;
  };
  std::vector<Object> objects;
  objects.reserve(_course.Rocks().size() + FlightCourse::BEACON_COUNT + 1);
  for (const Rock& rock : _course.Rocks())
  {
    SpriteRect source = ROCK_FIRST;
    source.x += static_cast<std::int32_t>(rock.spriteIndex) * source.width;
    objects.push_back({rock.position, source});
  }
  for (std::size_t i = _course.ScannedCount(); i < FlightCourse::BEACON_COUNT; ++i)
  {
    objects.push_back({_course.BeaconPosition(i), BEACON});
  }

  const ShipState& ship = _course.Ship();
  constexpr float FACINGS_PER_RADIAN = static_cast<float>(WREN_FACING_COUNT) / (2.0F * std::numbers::pi_v<float>);
  SpriteRect wren = WREN_FIRST;
  wren.x += Wrap(WholePixel(ship.headingRadians * FACINGS_PER_RADIAN), WREN_FACING_COUNT) * wren.width;
  // The full flame flickers, which costs one sprite and keeps the engine alive.
  const bool isFlickering = Wrap(WholePixel(_course.ElapsedSeconds() * 24.0F), 3) == 0;
  wren.y += (ship.isThrusting ? (isFlickering ? 1 : 2) : 0) * wren.height;
  objects.push_back({ship.position, wren});

  // What is nearer to the viewer is drawn later.
  std::ranges::sort(objects, {}, [](const Object& _object) { return _object.position.x + _object.position.y; });
  for (const Object& object : objects)
  {
    AddCentered(object.source, OnScreen(object.position));
  }
}

void FlightView::AddTarget(const FlightCourse& _course)
{
  if (_course.IsFinished())
  {
    return;
  }
  const Pixel beacon = OnScreen(_course.BeaconPosition(_course.ScannedCount()));
  constexpr std::int32_t MARGIN = 12;
  const bool isInside = beacon.x >= MARGIN && beacon.x < SCREEN_WIDTH - MARGIN && beacon.y >= MARGIN && beacon.y < SCREEN_HEIGHT - MARGIN;
  if (!isInside)
  {
    // An arrow where the line from the middle of the screen to the beacon crosses the edge.
    const auto dx = static_cast<float>(beacon.x - CENTER_X);
    const auto dy = static_cast<float>(beacon.y - CENTER_Y);
    constexpr float HALF_WIDTH = static_cast<float>(CENTER_X - MARGIN);
    constexpr float HALF_HEIGHT = static_cast<float>(CENTER_Y - MARGIN);
    const float shrink = std::min(HALF_WIDTH / std::max(std::abs(dx), 1.0F), HALF_HEIGHT / std::max(std::abs(dy), 1.0F));
    constexpr float ARROWS_PER_RADIAN = static_cast<float>(ARROW_COUNT) / (2.0F * std::numbers::pi_v<float>);
    SpriteRect arrow = ARROW_FIRST;
    arrow.x += Wrap(WholePixel(std::atan2(dy, dx) * ARROWS_PER_RADIAN), ARROW_COUNT) * arrow.width;
    AddCentered(arrow, {CENTER_X + WholePixel(dx * shrink), CENTER_Y + WholePixel(dy * shrink)}, QUEST_COLOR);
    return;
  }

  // Four corner angles, in the color of the scanner while it is working.
  constexpr std::int32_t HALF = 18;
  constexpr std::int32_t ARM = 7;
  const Tint tint = _course.IsScanning() ? SCANNER_COLOR : QUEST_COLOR;
  for (const std::int32_t side : {-1, 1})
  {
    for (const std::int32_t end : {-1, 1})
    {
      const Pixel corner{beacon.x + side * HALF, beacon.y + end * HALF};
      AddBar({side < 0 ? corner.x : corner.x - ARM + 1, corner.y}, ARM, 1, tint);
      AddBar({corner.x, end < 0 ? corner.y : corner.y - ARM + 1}, 1, ARM, tint);
    }
  }
  constexpr std::int32_t BAR_WIDTH = 2 * HALF + 1;
  AddBar({beacon.x - HALF, beacon.y + HALF + 4}, BAR_WIDTH, 3, EMPTY_BAR_COLOR);
  AddBar({beacon.x - HALF, beacon.y + HALF + 4}, WholePixel(_course.ScanFraction() * static_cast<float>(BAR_WIDTH)), 3, SCANNER_COLOR);
}

void FlightView::AddReadout(const FlightCourse& _course)
{
  const bool isShipSteering = _course.Steering() == SteeringMode::Ship;

  constexpr std::int32_t PANEL_WIDTH = 178;
  AddBar({0, 0}, PANEL_WIDTH, 28, PANEL_COLOR);
  AddText(std::format("SCAN THE BEACONS  {}/{}", _course.ScannedCount(), FlightCourse::BEACON_COUNT), {6, 5}, QUEST_COLOR);
  AddText(std::format("TIME {:.1f}   HITS {}", _course.ElapsedSeconds(), _course.HitCount()), {6, 16}, TEXT_COLOR);

  AddBar({0, SCREEN_HEIGHT - 28}, SCREEN_WIDTH, 28, PANEL_COLOR);
  AddText(isShipSteering ? "STEERING 1: TURN THE SHIP" : "STEERING 2: FLY TO A SIDE OF THE SCREEN", {6, SCREEN_HEIGHT - 23}, TEXT_COLOR);
  AddText(isShipSteering ? "W THRUST   S BRAKE   A D TURN" : "W A S D DIRECTION   SHIFT TURN WITHOUT THRUST", {6, SCREEN_HEIGHT - 12},
          QUIET_TEXT_COLOR);
  constexpr std::string_view KEYS = "TAB OTHER STEERING   R RESTART";
  AddText(KEYS, {SCREEN_WIDTH - 6 - TextWidth(KEYS), SCREEN_HEIGHT - 12}, QUIET_TEXT_COLOR);

  if (!_course.IsFinished())
  {
    return;
  }
  constexpr std::int32_t RESULT_WIDTH = 300;
  constexpr std::int32_t RESULT_TOP = 60;
  AddBar({(SCREEN_WIDTH - RESULT_WIDTH) / 2, RESULT_TOP}, RESULT_WIDTH, 66, PANEL_COLOR);
  AddTextCentered(std::format("ALL BEACONS SCANNED IN {:.1f} SECONDS", _course.ElapsedSeconds()), RESULT_TOP + 8, QUEST_COLOR);
  const auto addBest = [&](std::string_view _name, SteeringMode _mode, std::int32_t _y)
  {
    const float best = _course.BestSeconds(_mode);
    AddTextCentered(best > 0.0F ? std::format("BEST WITH {}: {:.1f}", _name, best) : std::format("{}: NOT FLOWN YET", _name), _y,
                    TEXT_COLOR);
  };
  addBest("STEERING 1", SteeringMode::Ship, RESULT_TOP + 24);
  addBest("STEERING 2", SteeringMode::Screen, RESULT_TOP + 35);
  AddTextCentered("TAB: TRY THE OTHER STEERING", RESULT_TOP + 51, QUIET_TEXT_COLOR);
}

} // namespace Game
