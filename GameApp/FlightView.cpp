#include "pch.h"

#include "FlightView.h"

#include "RandomSequence.h"
#include "SceneTarget.h"
#include "SpriteSheet.h"

#include <format>

namespace Game
{

using DirectX::FXMVECTOR;
using DirectX::XMFLOAT2;
using DirectX::XMINT2;
using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Length;
using DirectX::XMVECTORF32;
using DirectX::XMVectorGetX;
using DirectX::XMVectorLerp;
using DirectX::XMVectorMultiply;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorRound;
using DirectX::XMVectorScale;
using DirectX::XMVectorSplatX;
using DirectX::XMVectorSplatY;
using DirectX::XMVectorSubtract;

namespace
{

using Neuron::SpriteRect;
using Neuron::Tint;

constexpr std::int32_t SCREEN_WIDTH = Neuron::SCENE_WIDTH_PIXELS;
constexpr std::int32_t SCREEN_HEIGHT = Neuron::SCENE_HEIGHT_PIXELS;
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

std::int32_t TextWidth(std::string_view _text) noexcept
{
  return static_cast<std::int32_t>(_text.size()) * GLYPH_FIRST.width;
}

} // namespace

FlightView::FlightView()
  : m_rocks(BuildRockField())
{
}

void FlightView::Follow(const ShipState& _ship, float _frameSeconds) noexcept
{
  // Look ahead in the direction of flight, but slowly, or every turn throws the picture around.
  constexpr float LEAD_SECONDS = 0.35F;
  constexpr float EASE_PER_SECOND = 2.0F;
  const XMVECTOR wanted = XMVectorScale(WorldToScreen(XMLoadFloat2(&_ship.velocity)), LEAD_SECONDS);
  XMStoreFloat2(&m_lead, XMVectorLerp(XMLoadFloat2(&m_lead), wanted, 1.0F - std::exp(-EASE_PER_SECOND * _frameSeconds)));

  // Ship and lead are rounded apart. Rounded together, the ship would shiver by a pixel while it flies.
  const XMINT2 ship = WholePixels(WorldToScreen(XMLoadFloat2(&_ship.position)));
  const XMINT2 lead = WholePixels(XMLoadFloat2(&m_lead));
  m_camera = {ship.x + lead.x, ship.y + lead.y};
}

std::span<const Neuron::Sprite> FlightView::Build(const FlightSnapshot& _state)
{
  m_sprites.clear();
  AddBackground();
  AddGrid(_state.ship.position);
  AddObjects(_state);
  AddTarget(_state);
  AddReadout(_state);
  return m_sprites;
}

XMINT2 FlightView::OnScreen(const XMFLOAT2& _world) const noexcept
{
  const XMINT2 screen = WholePixels(WorldToScreen(XMLoadFloat2(&_world)));
  return {screen.x - m_camera.x + CENTER_X, screen.y - m_camera.y + CENTER_Y};
}

void FlightView::Add(const SpriteRect& _source, const XMINT2& _topLeft, Tint _tint)
{
  const bool isVisible =
    _topLeft.x < SCREEN_WIDTH && _topLeft.y < SCREEN_HEIGHT && _topLeft.x + _source.width > 0 && _topLeft.y + _source.height > 0;
  if (isVisible)
  {
    m_sprites.push_back({_topLeft.x, _topLeft.y, _source.width, _source.height, _source, _tint});
  }
}

void FlightView::AddCentered(const SpriteRect& _source, const XMINT2& _center, Tint _tint)
{
  Add(_source, {_center.x - _source.width / 2, _center.y - _source.height / 2}, _tint);
}

void FlightView::AddBar(const XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Tint _tint)
{
  if (_width > 0)
  {
    m_sprites.push_back({_topLeft.x, _topLeft.y, _width, _height, WHITE, _tint});
  }
}

void FlightView::AddText(std::string_view _text, const XMINT2& _topLeft, Tint _tint)
{
  std::int32_t x = _topLeft.x;
  for (const char character : _text)
  {
    if (character > ' ' && character <= '_')
    {
      SpriteRect glyph = GLYPH_FIRST;
      glyph.x += (character - ' ') * glyph.width;
      Add(glyph, {x, _topLeft.y}, _tint);
    }
    x += GLYPH_FIRST.width;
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
    Neuron::RandomSequence random(77U + static_cast<std::uint32_t>(layer));
    for (std::int32_t i = 0; i < STARS_PER_LAYER; ++i)
    {
      const auto x = static_cast<std::int32_t>(random.Below(SCREEN_WIDTH));
      const auto y = static_cast<std::int32_t>(random.Below(SCREEN_HEIGHT));
      AddBar({Wrap(x - m_camera.x / slowness, SCREEN_WIDTH), Wrap(y - m_camera.y / slowness, SCREEN_HEIGHT)}, 1, 1, tint);
    }
  }

  constexpr std::int32_t PLANET_SLOWNESS = 20;
  constexpr XMINT2 PLANET_AT_START{-190, 200};
  Add(PLANET, {PLANET_AT_START.x - m_camera.x / PLANET_SLOWNESS, PLANET_AT_START.y - m_camera.y / PLANET_SLOWNESS});
}

void FlightView::AddGrid(const XMFLOAT2& _around)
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
      const XMFLOAT2 top{static_cast<float>(i) * CELL_UNITS, static_cast<float>(j) * CELL_UNITS};
      const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&top), XMLoadFloat2(&_around));
      const float fade = 1.0F - XMVectorGetX(XMVector2Length(apart)) / REACH_UNITS;
      if (fade > 0.0F)
      {
        const XMINT2 corner = OnScreen(top);
        Add(GRID_CELL, {corner.x - GRID_CELL.width / 2, corner.y}, {40, 170, 220, static_cast<std::uint8_t>(fade * BRIGHTEST)});
      }
    }
  }
}

void FlightView::AddObjects(const FlightSnapshot& _state)
{
  struct Object
  {
    XMFLOAT2 position;
    SpriteRect source;
  };
  std::vector<Object> objects;
  objects.reserve(m_rocks.size() + BEACON_COUNT + 1);
  for (const Rock& rock : m_rocks)
  {
    SpriteRect source = ROCK_FIRST;
    source.x += static_cast<std::int32_t>(rock.shapeIndex) * source.width;
    objects.push_back({rock.position, source});
  }
  for (std::size_t i = _state.scannedCount; i < BEACON_COUNT; ++i)
  {
    objects.push_back({_state.beaconPositions[i], BEACON});
  }

  const ShipState& ship = _state.ship;
  constexpr float FACINGS_PER_RADIAN = static_cast<float>(WREN_FACING_COUNT) / DirectX::XM_2PI;
  SpriteRect wren = WREN_FIRST;
  wren.x += Wrap(WholePixel(ship.headingRadians * FACINGS_PER_RADIAN), WREN_FACING_COUNT) * wren.width;
  // The full flame flickers, which costs one sprite and keeps the engine alive.
  const bool isFlickering = Wrap(WholePixel(_state.elapsedSeconds * 24.0F), 3) == 0;
  wren.y += (ship.isThrusting ? (isFlickering ? 1 : 2) : 0) * wren.height;
  objects.push_back({ship.position, wren});

  // What is nearer to the viewer is drawn later.
  std::ranges::sort(objects, {}, [](const Object& _object) { return _object.position.x + _object.position.y; });
  for (const Object& object : objects)
  {
    AddCentered(object.source, OnScreen(object.position));
  }
}

void FlightView::AddTarget(const FlightSnapshot& _state)
{
  if (_state.IsFinished())
  {
    return;
  }
  const XMINT2 beacon = OnScreen(_state.beaconPositions[_state.scannedCount]);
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
    constexpr float ARROWS_PER_RADIAN = static_cast<float>(ARROW_COUNT) / DirectX::XM_2PI;
    SpriteRect arrow = ARROW_FIRST;
    arrow.x += Wrap(WholePixel(std::atan2(dy, dx) * ARROWS_PER_RADIAN), ARROW_COUNT) * arrow.width;
    AddCentered(arrow, {CENTER_X + WholePixel(dx * shrink), CENTER_Y + WholePixel(dy * shrink)}, QUEST_COLOR);
    return;
  }

  // Four corner angles, in the color of the scanner while it is working.
  constexpr std::int32_t HALF = 18;
  constexpr std::int32_t ARM = 7;
  const Tint tint = _state.isScanning ? SCANNER_COLOR : QUEST_COLOR;
  for (const std::int32_t side : {-1, 1})
  {
    for (const std::int32_t end : {-1, 1})
    {
      const XMINT2 corner{beacon.x + side * HALF, beacon.y + end * HALF};
      AddBar({side < 0 ? corner.x : corner.x - ARM + 1, corner.y}, ARM, 1, tint);
      AddBar({corner.x, end < 0 ? corner.y : corner.y - ARM + 1}, 1, ARM, tint);
    }
  }
  constexpr std::int32_t BAR_WIDTH = 2 * HALF + 1;
  AddBar({beacon.x - HALF, beacon.y + HALF + 4}, BAR_WIDTH, 3, EMPTY_BAR_COLOR);
  AddBar({beacon.x - HALF, beacon.y + HALF + 4}, WholePixel(_state.scanFraction * static_cast<float>(BAR_WIDTH)), 3, SCANNER_COLOR);
}

void FlightView::AddReadout(const FlightSnapshot& _state)
{
  constexpr std::int32_t PANEL_WIDTH = 178;
  AddBar({0, 0}, PANEL_WIDTH, 28, PANEL_COLOR);
  AddText(std::format("SCAN THE BEACONS  {}/{}", _state.scannedCount, BEACON_COUNT), {6, 5}, QUEST_COLOR);
  AddText(std::format("TIME {:.1f}   HITS {}", _state.elapsedSeconds, _state.hitCount), {6, 16}, TEXT_COLOR);

  constexpr std::int32_t KEYS_HEIGHT = 17;
  constexpr std::string_view FLIGHT_KEYS = "W THRUST   S BRAKE   A D TURN";
  constexpr std::string_view OTHER_KEYS = "R RESTART   F11 WINDOW   ESC QUIT";
  AddBar({0, SCREEN_HEIGHT - KEYS_HEIGHT}, SCREEN_WIDTH, KEYS_HEIGHT, PANEL_COLOR);
  AddText(FLIGHT_KEYS, {6, SCREEN_HEIGHT - 12}, QUIET_TEXT_COLOR);
  AddText(OTHER_KEYS, {SCREEN_WIDTH - 6 - TextWidth(OTHER_KEYS), SCREEN_HEIGHT - 12}, QUIET_TEXT_COLOR);

  if (!_state.IsFinished())
  {
    return;
  }
  constexpr std::int32_t RESULT_WIDTH = 300;
  constexpr std::int32_t RESULT_TOP = 60;
  AddBar({(SCREEN_WIDTH - RESULT_WIDTH) / 2, RESULT_TOP}, RESULT_WIDTH, 50, PANEL_COLOR);
  AddTextCentered(std::format("ALL BEACONS SCANNED IN {:.1f} SECONDS", _state.elapsedSeconds), RESULT_TOP + 8, QUEST_COLOR);
  AddTextCentered(std::format("YOUR BEST TIME: {:.1f}", _state.bestSeconds), RESULT_TOP + 22, TEXT_COLOR);
  AddTextCentered("R: FLY AGAIN", RESULT_TOP + 35, QUIET_TEXT_COLOR);
}

} // namespace Game
