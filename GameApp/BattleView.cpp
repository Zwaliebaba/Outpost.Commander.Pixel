#include "pch.h"

#include "BattleView.h"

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
using DirectX::XMVectorReplicate;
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
constexpr Tint ENEMY_COLOR{240, 78, 66, 255};
constexpr Tint HULL_COLOR{94, 214, 120, 255};
constexpr Tint SHIELD_COLOR{92, 170, 255, 255};
constexpr Tint COLD_COLOR{92, 140, 255, 255};
constexpr Tint WARM_COLOR{255, 206, 84, 255};
constexpr Tint HOT_COLOR{255, 112, 48, 255};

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

/// The sprite of a ship that points along a heading.
SpriteRect Facing(SpriteRect _first, float _headingRadians, std::int32_t _row) noexcept
{
  constexpr float FACINGS_PER_RADIAN = static_cast<float>(FACING_COUNT) / DirectX::XM_2PI;
  _first.x += Wrap(WholePixel(_headingRadians * FACINGS_PER_RADIAN), FACING_COUNT) * _first.width;
  _first.y += _row * _first.height;
  return _first;
}

/// Changes a few times per second, for flames and warnings.
bool IsBlinkOn(float _seconds, float _timesPerSecond) noexcept
{
  return Wrap(static_cast<std::int32_t>(_seconds * _timesPerSecond * 2.0F), 2) == 0;
}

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

std::string_view NameOf(HeatState _heat) noexcept
{
  constexpr std::array<std::string_view, 4> NAMES{"COLD", "WARM", "HOT", "OVERHEATED"};
  return NAMES[static_cast<std::size_t>(_heat)];
}

std::string_view NameOf(RaiderKind _kind) noexcept
{
  constexpr std::array<std::string_view, 3> NAMES{"?", "RAM", "LURKER"};
  return NAMES[static_cast<std::size_t>(_kind)];
}

/// What the commander reads below the target, so that nobody has to guess why the cannon is silent.
std::string_view NameOf(AimState _aim) noexcept
{
  constexpr std::array<std::string_view, 9> NAMES{"",        "NOT IN SIGHT", "TOO FAR",      "TURN TO IT", "ROCK IN THE WAY",
                                                  "ARMORED", "FIRING",       "HOLDING FIRE", "CANNON OFF"};
  return NAMES[static_cast<std::size_t>(_aim)];
}

} // namespace

BattleView::BattleView()
  : m_rocks(BuildRockField())
{
}

void BattleView::Follow(const ShipState& _ship, float _frameSeconds) noexcept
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

std::span<const Neuron::Sprite> BattleView::Build(const BattleSnapshot& _state)
{
  m_sprites.clear();
  AddBackground();
  AddGrid(_state.ship.position);
  AddObjects(_state);
  AddShots(_state);
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    AddContact(_state, i);
  }
  AddShipPanel(_state);
  AddStations(_state);
  AddQuest(_state);
  AddMessage(_state);
  return m_sprites;
}

XMINT2 BattleView::OnScreen(const XMFLOAT2& _world) const noexcept
{
  const XMINT2 screen = WholePixels(WorldToScreen(XMLoadFloat2(&_world)));
  return {screen.x - m_camera.x + CENTER_X, screen.y - m_camera.y + CENTER_Y};
}

void BattleView::Add(const SpriteRect& _source, const XMINT2& _topLeft, Tint _tint)
{
  const bool isVisible =
    _topLeft.x < SCREEN_WIDTH && _topLeft.y < SCREEN_HEIGHT && _topLeft.x + _source.width > 0 && _topLeft.y + _source.height > 0;
  if (isVisible)
  {
    m_sprites.push_back({_topLeft.x, _topLeft.y, _source.width, _source.height, _source, _tint});
  }
}

void BattleView::AddCentered(const SpriteRect& _source, const XMINT2& _center, Tint _tint)
{
  Add(_source, {_center.x - _source.width / 2, _center.y - _source.height / 2}, _tint);
}

void BattleView::AddBar(const XMINT2& _topLeft, std::int32_t _width, std::int32_t _height, Tint _tint)
{
  if (_width > 0)
  {
    m_sprites.push_back({_topLeft.x, _topLeft.y, _width, _height, WHITE, _tint});
  }
}

void BattleView::AddText(std::string_view _text, const XMINT2& _topLeft, Tint _tint)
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

void BattleView::AddTextCentered(std::string_view _text, std::int32_t _y, Tint _tint)
{
  AddText(_text, {(SCREEN_WIDTH - TextWidth(_text)) / 2, _y}, _tint);
}

void BattleView::AddBackground()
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

void BattleView::AddGrid(const XMFLOAT2& _around)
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

void BattleView::AddObjects(const BattleSnapshot& _state)
{
  struct Object
  {
    XMFLOAT2 position;
    SpriteRect source;
  };
  std::vector<Object> objects;
  objects.reserve(m_rocks.size() + RAIDER_COUNT + 2);
  for (const Rock& rock : m_rocks)
  {
    SpriteRect source = ROCK_FIRST;
    source.x += static_cast<std::int32_t>(rock.shapeIndex) * source.width;
    objects.push_back({rock.position, source});
  }
  for (const Contact& contact : _state.contacts)
  {
    if (contact.state == ContactState::Seen)
    {
      const SpriteRect& first = contact.kind == RaiderKind::Ram ? RAM_FIRST : LURKER_FIRST;
      objects.push_back({contact.position, Facing(first, contact.headingRadians, contact.isThrusting ? 1 : 0)});
    }
  }
  if (_state.isDecoyOut)
  {
    objects.push_back({_state.decoyPosition, DECOY});
  }
  if (_state.outcome != Outcome::Lost)
  {
    // The full flame flickers, which costs one sprite and keeps the engine alive.
    const std::int32_t flame = IsBlinkOn(_state.elapsedSeconds, 12.0F) ? 2 : 1;
    objects.push_back({_state.ship.position, Facing(WREN_FIRST, _state.ship.headingRadians, _state.ship.isThrusting ? flame : 0)});
  }

  // What is nearer to the viewer is drawn later.
  std::ranges::sort(objects, {}, [](const Object& _object) { return _object.position.x + _object.position.y; });
  for (const Object& object : objects)
  {
    AddCentered(object.source, OnScreen(object.position));
  }
}

void BattleView::AddShots(const BattleSnapshot& _state)
{
  constexpr std::int32_t TRAIL_LENGTH = 6;
  constexpr float TRAIL_STEP_SECONDS = 0.004F;
  for (const Bolt& bolt : _state.bolts)
  {
    const Tint tint = bolt.isHostile ? ENEMY_COLOR : QUEST_COLOR;
    const std::int32_t size = bolt.isHeavy ? 4 : 2;
    for (std::int32_t i = 0; i < TRAIL_LENGTH; ++i)
    {
      XMFLOAT2 point;
      const float back = -TRAIL_STEP_SECONDS * static_cast<float>(i);
      XMStoreFloat2(&point, XMVectorMultiplyAdd(XMLoadFloat2(&bolt.velocity), XMVectorReplicate(back), XMLoadFloat2(&bolt.position)));
      const XMINT2 pixel = OnScreen(point);
      AddBar({pixel.x - size / 2, pixel.y - size / 2}, size, size, i == 0 ? TEXT_COLOR : tint);
    }
  }

  // Sparks that fly apart and fade. Their number and spread say how bad it was.
  constexpr float BURST_SECONDS = 0.5F;
  constexpr float SPARKS_PER_UNIT = 1.4F;
  for (const Burst& burst : _state.bursts)
  {
    const float age = std::min(burst.ageSeconds / BURST_SECONDS, 1.0F);
    const auto sparkCount = static_cast<std::uint32_t>(burst.radiusUnits * SPARKS_PER_UNIT) + 4;
    const XMINT2 center = OnScreen(burst.position);
    Neuron::RandomSequence random(sparkCount);
    const auto alpha = static_cast<std::uint8_t>(255.0F * (1.0F - age));
    for (std::uint32_t i = 0; i < sparkCount; ++i)
    {
      const float angle = random.Between(0.0F, DirectX::XM_2PI);
      const float reach = random.Between(0.3F, 1.0F) * burst.radiusUnits * (0.3F + age);
      const std::int32_t size = burst.radiusUnits > 20.0F && age < 0.5F ? 3 : 2;
      const Tint tint = i % 2 == 0 ? Tint{255, 236, 180, alpha} : Tint{255, 128, 56, alpha};
      AddBar({center.x + WholePixel(std::cos(angle) * reach), center.y + WholePixel(std::sin(angle) * reach)}, size, size, tint);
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
  const bool isMarked = _index == _state.markedIndex;
  const bool isSeen = contact.state == ContactState::Seen;
  const Tint tint = isSeen ? ENEMY_COLOR : WARM_COLOR;
  const XMINT2 place = OnScreen(contact.position);

  constexpr std::int32_t MARGIN = 14;
  constexpr std::int32_t BOTTOM_MARGIN = 58; // Above the panels.
  constexpr std::int32_t MIDDLE_Y = (SCREEN_HEIGHT - BOTTOM_MARGIN + MARGIN) / 2;
  const bool isInside =
    place.x >= MARGIN && place.x < SCREEN_WIDTH - MARGIN && place.y >= MARGIN && place.y < SCREEN_HEIGHT - BOTTOM_MARGIN;
  if (!isInside)
  {
    // An arrow where the line from the middle of the screen to the contact crosses the edge, with its name beside it.
    const auto dx = static_cast<float>(place.x - CENTER_X);
    const auto dy = static_cast<float>(place.y - MIDDLE_Y);
    constexpr float HALF_WIDTH = static_cast<float>(CENTER_X - MARGIN);
    constexpr float HALF_HEIGHT = static_cast<float>(MIDDLE_Y - MARGIN);
    const float shrink = std::min(HALF_WIDTH / std::max(std::abs(dx), 1.0F), HALF_HEIGHT / std::max(std::abs(dy), 1.0F));
    constexpr float ARROWS_PER_RADIAN = static_cast<float>(ARROW_COUNT) / DirectX::XM_2PI;
    SpriteRect arrow = ARROW_FIRST;
    arrow.x += Wrap(WholePixel(std::atan2(dy, dx) * ARROWS_PER_RADIAN), ARROW_COUNT) * arrow.width;
    const XMINT2 edge{CENTER_X + WholePixel(dx * shrink), MIDDLE_Y + WholePixel(dy * shrink)};
    AddCentered(arrow, edge, tint);
    const std::string_view name = NameOf(contact.kind);
    const std::int32_t nameX = edge.x > CENTER_X ? edge.x - 10 - TextWidth(name) : edge.x + 10;
    AddText(name, {nameX, edge.y - 4}, tint);
    return;
  }
  if (!isSeen)
  {
    // Something warm behind this rock, or the last place it was seen.
    const bool isTrace = contact.state == ContactState::Trace;
    if (!isTrace || IsBlinkOn(_state.elapsedSeconds, 2.0F))
    {
      AddText("?", {place.x - 2, place.y - 4}, tint);
    }
    const std::string_view text = isTrace ? "HEAT" : "LAST SEEN";
    AddText(text, {place.x - TextWidth(text) / 2, place.y + 8}, tint);
    return;
  }

  // Four corner angles around the marked one, its name and its hull above.
  constexpr std::int32_t HALF = 28;
  constexpr std::int32_t ARM = 6;
  const std::string_view name = NameOf(contact.kind);
  AddText(name, {place.x - HALF, place.y - HALF - 12}, isMarked ? TEXT_COLOR : QUIET_TEXT_COLOR);
  constexpr std::int32_t BAR_WIDTH = 2 * HALF + 1;
  AddBar({place.x - HALF, place.y - HALF - 3}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
  AddBar({place.x - HALF, place.y - HALF - 3}, WholePixel(contact.hullFraction * static_cast<float>(BAR_WIDTH)), 2, ENEMY_COLOR);
  if (contact.isCharging && IsBlinkOn(_state.elapsedSeconds, 6.0F))
  {
    constexpr std::string_view WARNING = "CHARGE!";
    AddText(WARNING, {place.x - TextWidth(WARNING) / 2, place.y - HALF - 23}, HOT_COLOR);
  }
  if (!isMarked)
  {
    return;
  }
  const Tint cornerTint = _state.aim == AimState::OnTarget ? QUEST_COLOR : ENEMY_COLOR;
  for (const std::int32_t side : {-1, 1})
  {
    for (const std::int32_t end : {-1, 1})
    {
      const XMINT2 corner{place.x + side * HALF, place.y + end * HALF};
      AddBar({side < 0 ? corner.x : corner.x - ARM + 1, corner.y}, ARM, 1, cornerTint);
      AddBar({corner.x, end < 0 ? corner.y : corner.y - ARM + 1}, 1, ARM, cornerTint);
    }
  }
  const std::string_view aim = NameOf(_state.aim);
  AddText(aim, {place.x - TextWidth(aim) / 2, place.y + HALF + 5}, cornerTint);
}

void BattleView::AddShipPanel(const BattleSnapshot& _state)
{
  constexpr std::int32_t WIDTH = 172;
  constexpr std::int32_t HEIGHT = 44;
  constexpr std::int32_t TOP = SCREEN_HEIGHT - HEIGHT;
  constexpr std::int32_t BAR_X = 48;
  constexpr std::int32_t BAR_WIDTH = 50;
  constexpr std::int32_t NOTE_X = BAR_X + BAR_WIDTH + 6;
  AddBar({0, TOP}, WIDTH, HEIGHT, PANEL_COLOR);
  const auto addRow = [&](std::int32_t _row, std::string_view _name, float _fraction, Tint _tint)
  {
    const std::int32_t y = TOP + 6 + _row * 12;
    AddText(_name, {6, y}, QUIET_TEXT_COLOR);
    AddBar({BAR_X, y + 1}, BAR_WIDTH, 5, EMPTY_BAR_COLOR);
    AddBar({BAR_X, y + 1}, WholePixel(std::clamp(_fraction, 0.0F, 1.0F) * static_cast<float>(BAR_WIDTH)), 5, _tint);
  };
  addRow(0, "SHIELD", _state.shieldFraction, SHIELD_COLOR);
  addRow(1, "HULL", _state.hullFraction, HULL_COLOR);
  addRow(2, "HEAT", _state.heatFraction, ColorOf(_state.heatState));
  AddText(NameOf(_state.heatState), {NOTE_X, TOP + 30}, ColorOf(_state.heatState));

  // A slot is mentioned only when something is wrong with it.
  const auto addSlot = [&](std::int32_t _row, std::string_view _name, SlotState _slot)
  {
    if (_slot != SlotState::Working)
    {
      AddText(std::format("{} {}", _name, _slot == SlotState::Off ? "OFF" : "HALF"), {NOTE_X, TOP + 6 + _row * 12},
              _slot == SlotState::Off ? ENEMY_COLOR : WARM_COLOR);
    }
  };
  addSlot(0, "CANNON", _state.cannon);
  addSlot(1, "ENGINE", _state.engine);
}

void BattleView::AddStations(const BattleSnapshot& _state)
{
  constexpr std::int32_t LEFT = 180;
  constexpr std::int32_t WIDTH = 112;
  constexpr std::int32_t HEIGHT = 20;
  constexpr std::int32_t TOP = SCREEN_HEIGHT - HEIGHT;
  const bool hasSlotOff = _state.cannon == SlotState::Off || _state.engine == SlotState::Off;
  const std::array<std::string, STATION_COUNT> names{
    hasSlotOff ? "1 REPAIR SLOT" : "1 PATCH HULL",
    _state.isHeavyShotReady ? "2 SHOT READY" : "2 HEAVY SHOT",
    std::format("3 DECOY {}", _state.decoyCount),
    _state.focusSeconds > 0.0F ? std::format("4 FOCUS {:.0f}", _state.focusSeconds) : "4 FOCUS",
  };
  const std::array<bool, STATION_COUNT> isActive{false, _state.isHeavyShotReady, _state.isDecoyOut, _state.focusSeconds > 0.0F};
  for (std::size_t i = 0; i < STATION_COUNT; ++i)
  {
    const std::int32_t x = LEFT + static_cast<std::int32_t>(i) * (WIDTH + 3);
    const bool isBusy = _state.orderFractions[i] > 0.0F;
    AddBar({x, TOP}, WIDTH, HEIGHT, PANEL_COLOR);
    const Tint idleTint = isActive[i] ? SCANNER_COLOR : QUIET_TEXT_COLOR;
    AddText(names[i], {x + 5, TOP + 4}, isBusy ? TEXT_COLOR : idleTint);
    AddBar({x + 5, TOP + 14}, WIDTH - 10, 2, EMPTY_BAR_COLOR);
    AddBar({x + 5, TOP + 14}, WholePixel(_state.orderFractions[i] * static_cast<float>(WIDTH - 10)), 2, SCANNER_COLOR);
  }
}

void BattleView::AddQuest(const BattleSnapshot& _state)
{
  const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
  AddBar({0, 0}, 178, 28, PANEL_COLOR);
  AddText(std::format("DESTROY THE RAIDERS  {}/{}", destroyedCount, RAIDER_COUNT), {6, 5}, QUEST_COLOR);
  // Who is seen, and why, is the heart of this fight. So it is always on the screen.
  AddText(_state.isSeen ? "THEY SEE YOU" : "UNSEEN", {6, 16}, _state.isSeen ? ENEMY_COLOR : COLD_COLOR);
  if (_state.aim == AimState::HoldingFire)
  {
    AddText("HOLDING FIRE", {96, 16}, WARM_COLOR);
  }
}

void BattleView::AddMessage(const BattleSnapshot& _state)
{
  if (_state.outcome == Outcome::Fighting)
  {
    return;
  }
  struct Line
  {
    std::string text;
    Tint tint;
  };
  std::vector<Line> lines;
  if (_state.outcome == Outcome::Waiting)
  {
    lines = {
      {"TWO RAIDERS ARE BETWEEN THESE ROCKS", QUEST_COLOR},
      {"W THRUST   S BRAKE   A D TURN   TAB NEXT TARGET   F HOLD FIRE", TEXT_COLOR},
      {"THE CANNON FIRES BY ITSELF AT WHAT IS IN FRONT OF YOU", TEXT_COLOR},
      {"HEAT GIVES YOU AWAY. ROCKS STOP SHOTS AND EYES, YOURS AS WELL", TEXT_COLOR},
      {"1 TO 4 GIVE THE CREW AN ORDER. THE FIGHT GOES ON MEANWHILE", TEXT_COLOR},
      {"R RESTART   F11 WINDOW   ESC QUIT   ANY OTHER KEY STARTS", QUIET_TEXT_COLOR},
    };
  }
  else
  {
    const bool hasWon = _state.outcome == Outcome::Won;
    lines = {
      {hasWon ? "BOTH RAIDERS DESTROYED" : "YOUR SHIP IS LOST", hasWon ? QUEST_COLOR : ENEMY_COLOR},
      {std::format("{:.0f} SECONDS, HULL {:.0f} OF 100", _state.elapsedSeconds, _state.hullFraction * 100.0F), TEXT_COLOR},
      {"R: FIGHT AGAIN", QUIET_TEXT_COLOR},
    };
  }
  constexpr std::int32_t LINE_HEIGHT = 13;
  constexpr std::int32_t WIDTH = 400;
  constexpr std::int32_t TOP = 44;
  AddBar({(SCREEN_WIDTH - WIDTH) / 2, TOP}, WIDTH, static_cast<std::int32_t>(lines.size()) * LINE_HEIGHT + 10, PANEL_COLOR);
  std::int32_t y = TOP + 7;
  for (const Line& line : lines)
  {
    AddTextCentered(line.text, y, line.tint);
    y += LINE_HEIGHT;
  }
}

} // namespace Game
