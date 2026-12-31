#include "pch.h"

#include "BattleView.h"

#include "AbilityTexts.h"
#include "GameTextures.h"
#include "RandomSequence.h"
#include "SalvageTexts.h"
#include "SceneTarget.h"
#include "SkillTexts.h"
#include "TargetTexts.h"

#include <format>
#include <functional>

namespace Game
{

using DirectX::FXMVECTOR;
using DirectX::XMFLOAT2;
using DirectX::XMINT2;
using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Dot;
using DirectX::XMVector2Length;
using DirectX::XMVector2Orthogonal;
using DirectX::XMVectorAdd;
using DirectX::XMVectorClamp;
using DirectX::XMVECTORF32;
using DirectX::XMVectorGetX;
using DirectX::XMVectorLerp;
using DirectX::XMVectorMultiply;
using DirectX::XMVectorMultiplyAdd;
using DirectX::XMVectorNegate;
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
constexpr Tint TEXT_SHADOW_COLOR{6, 6, 16, 255}; // Keeps letters apart from what they lie over.
constexpr Tint QUIET_TEXT_COLOR{146, 154, 184, 255};
constexpr std::int32_t LEVEL_TOP = SCREEN_HEIGHT - 18; // The level and its bar, below left. What was learned stands on it.
constexpr std::int32_t GROWTH_LINE_HEIGHT = 9;
constexpr Tint QUEST_COLOR{255, 206, 84, 255};
constexpr Tint SCANNER_COLOR{96, 210, 236, 255};
constexpr Tint PANEL_COLOR{10, 12, 28, 205};
constexpr Tint EMPTY_BAR_COLOR{34, 38, 60, 255};
constexpr Tint ENEMY_COLOR{240, 78, 66, 255};
constexpr Tint HULL_COLOR{94, 214, 120, 255};
constexpr Tint SHIELD_COLOR{92, 170, 255, 255};
constexpr Tint FRIEND_COLOR{140, 190, 255, 255};
constexpr Tint COLD_COLOR{92, 140, 255, 255};
constexpr Tint WARM_COLOR{255, 206, 84, 255};
constexpr Tint HOT_COLOR{255, 112, 48, 255};

constexpr std::int32_t PANEL_MARGIN = 8; // Beside a text on a panel.

constexpr std::int32_t ABILITY_SLOT_PIXELS = 22;
constexpr std::int32_t ACTION_BAR_TOP = SCREEN_HEIGHT - 35;

constexpr float BURST_SECONDS = 0.5F; // How long an explosion is seen.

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

/// The picture of a ship that points along a heading. Every row has all facings.
std::uint32_t FacingSlice(float _headingRadians, std::int32_t _row) noexcept
{
  constexpr float FACINGS_PER_RADIAN = static_cast<float>(FACING_COUNT) / DirectX::XM_2PI;
  return static_cast<std::uint32_t>(_row * FACING_COUNT + Wrap(WholePixel(_headingRadians * FACINGS_PER_RADIAN), FACING_COUNT));
}

/// The row of pictures of a Wren that shows what is fitted to it.
std::int32_t WrenRow(bool _hasScanner, bool _hasRadiator, std::int32_t _flame) noexcept
{
  return ((_hasScanner ? 1 : 0) + (_hasRadiator ? 2 : 0)) * FLAME_COUNT + _flame;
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

std::string_view NameOf(RaiderKind _kind) noexcept
{
  constexpr std::array<std::string_view, 3> NAMES{"?", "Ram", "Lurker"};
  return NAMES[static_cast<std::size_t>(_kind)];
}

/// Somebody looks at the ship, and nobody is sure enough to attack it yet.
bool IsWatched(const BattleSnapshot& _state) noexcept
{
  const auto isUnsure = [](const Contact& _contact) { return _contact.isSeeingYou && _contact.noticeFraction < 1.0F; };
  const auto isSure = [](const Contact& _contact) { return _contact.isSeeingYou && _contact.noticeFraction >= 1.0F; };
  return std::ranges::any_of(_state.contacts, isUnsure) && std::ranges::none_of(_state.contacts, isSure);
}

/// What somebody on the bridge would shout now. Empty when there is nothing to say.
std::string_view CalloutFor(const BattleSnapshot& _state, std::uint8_t _targetIndex, bool _isAttacking) noexcept
{
  constexpr float JUST_HIT_SECONDS = 3.0F;
  constexpr float LOW_HULL = 0.3F;
  constexpr float WARN_FROM_HEAT = 0.85F;
  if (_state.outcome != Outcome::Fighting)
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
      return "Suri: Behind us!";
    }
  }
  if (const std::string_view callout = VolleyCallout(_state, _targetIndex); !callout.empty())
  {
    return callout;
  }
  if (!_isAttacking && _state.ship.sinceHurtSeconds < JUST_HIT_SECONDS)
  {
    return "Suri: We are hit! Press 1 to attack";
  }
  if (IsWatched(_state))
  {
    return "Suri: It is watching us. Get out of its sight, or strike first";
  }
  if (_state.ship.isOverheated || _state.ship.HeatFraction() > WARN_FROM_HEAT)
  {
    return "Engine room: Too hot! 4 turns it into shield";
  }
  if (std::ranges::any_of(_state.contacts, &Contact::isOpen))
  {
    return "Suri: It is open. Hit it now!";
  }
  return _state.ship.HullFraction() < LOW_HULL ? "Engine room: The hull will not take much more" : SalvageCallout(_state);
}

} // namespace

BattleView::BattleView(const GameTextures& _textures)
  : m_large(MeasureAlphabet(_textures.images[static_cast<std::size_t>(TextureId::Interface)], LARGE_GLYPH_FIRST, 3)),
    m_small(MeasureAlphabet(_textures.images[static_cast<std::size_t>(TextureId::Interface)], SMALL_GLYPH_FIRST, 2)),
    m_rocks(BuildRockField())
{
  for (std::size_t i = 0; i < TEXTURE_COUNT; ++i)
  {
    const Neuron::Image& image = _textures.images[i];
    m_pictureSizes[i] = {static_cast<std::int32_t>(image.widthPixels), static_cast<std::int32_t>(image.heightPixels)};
  }
}

void BattleView::Follow(const BattleSnapshot& _state, const XMINT2& _mousePixel, float _frameSeconds)
{
  // Look towards the mouse, because that is where the fight is. Only in part, or the ship would leave the picture.
  constexpr float LEAD = 0.3F;
  constexpr float EASE_PER_SECOND = 6.0F;
  const XMFLOAT2 fromMiddle{static_cast<float>(_mousePixel.x - CENTER_X), static_cast<float>(_mousePixel.y - CENTER_Y)};
  XMVECTOR wanted = XMVectorScale(XMLoadFloat2(&fromMiddle), LEAD);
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
  else if (!m_isSteering)
  {
    // The mouse is looking for something to select. A picture that moves along would take it away.
    constexpr float NOSE_LEAD_UNITS = 45.0F;
    wanted = WorldToScreen(XMVectorScale(DirectionOf(_state.ship.flight.headingRadians), NOSE_LEAD_UNITS));
  }
  XMStoreFloat2(&m_lead, XMVectorLerp(XMLoadFloat2(&m_lead), wanted, 1.0F - std::exp(-EASE_PER_SECOND * _frameSeconds)));

  // Ship and lead are rounded apart. Rounded together, the ship would shiver by a pixel while it flies.
  const XMINT2 ship = WholePixels(WorldToScreen(XMLoadFloat2(&_state.ship.flight.position)));
  const XMINT2 lead = WholePixels(XMLoadFloat2(&m_lead));
  m_camera = {ship.x + lead.x, ship.y + lead.y};

  constexpr float SHAKE_SECONDS = 0.25F;
  constexpr float SHAKE_PIXELS = 5.0F;
  const float shake = std::max(0.0F, 1.0F - _state.ship.sinceHurtSeconds / SHAKE_SECONDS) * SHAKE_PIXELS;
  m_shake = {WholePixel(std::sin(_state.ship.sinceHurtSeconds * 95.0F) * shake),
             WholePixel(std::cos(_state.ship.sinceHurtSeconds * 70.0F) * shake)};

  NoteHits(_state, _frameSeconds);
  m_growth.Step(_state, _frameSeconds);

  // Whatever is said stays long enough to be read.
  constexpr float CALLOUT_SECONDS = 1.4F;
  m_calloutSeconds -= _frameSeconds;
  m_nobodySeconds = std::max(0.0F, m_nobodySeconds - _frameSeconds);
  std::string_view callout = CalloutFor(_state, targetIndex, m_isAttacking);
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
  if (callout.empty() && m_learnedSeconds > 0.0F)
  {
    callout = AdviceAgainst(m_learnedKind);
  }
  // A volley is about a key to press now, so it does not wait for its turn.
  const bool isUrgent = !callout.empty() && callout == VolleyCallout(_state, targetIndex);
  if (callout != m_callout && (isUrgent || m_calloutSeconds <= 0.0F || _state.outcome != Outcome::Fighting))
  {
    m_callout = callout;
    m_calloutSeconds = CALLOUT_SECONDS;
  }
}

std::span<const Neuron::Sprite> BattleView::Build(const BattleSnapshot& _state, const XMINT2& _mousePixel)
{
  m_sprites.clear();
  m_arrowNames.clear();
  m_arrows.clear();
  AddBackground();
  AddGrid(_state.ship.flight.position);
  AddDockLights(_state);
  AddScannerArc(_state);
  AddMarks(_state);
  AddObjects(_state);
  AddShots(_state);
  AddLights(_state);
  AddFriendBars(_state);
  AddShipBars(_state);
  AddGunArc(_state);
  AddSilence(_state);
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    AddContact(_state, i);
  }
  AddHitNumbers();
  AddPlaces(_state);
  AddWork(_state);
  AddPreparations(_state);
  AddActionBar(_state);
  AddSelected(_state);
  AddQuest(_state);
  AddNotes();
  AddCrew();
  AddGrowth(_state);
  AddMessage(_state);
  if (m_showsSkills)
  {
    AddSkills(_state.ship.progress);
  }
  AddPointer(_mousePixel);
  return m_sprites;
}

std::span<const Neuron::Sprite> BattleView::BuildArtPreview(TextureId _texture, std::uint32_t _slice, bool _lightsOn)
{
  m_sprites.clear();
  m_lights.clear();
  m_camera = {};
  m_shake = {};
  AddBackground();
  const TextureDescription& description = DescribeTexture(_texture);
  const XMINT2& size = m_pictureSizes[static_cast<std::size_t>(_texture)];
  AddPicture(_texture, _slice, {CENTER_X - size.x / 2, CENTER_Y - size.y / 2});
  if (_lightsOn && description.isSurface)
  {
    const float reach = std::max(64.0F, static_cast<float>(std::max(size.x, size.y)) * 0.7F);
    m_lights.push_back({.position = {CENTER_X - reach * 0.35F, CENTER_Y + reach * 0.25F},
                        .reachPixels = reach,
                        .strength = 0.85F,
                        .color = {1.0F, 0.65F, 0.32F}});
  }
  AddBar({0, 0}, SCREEN_WIDTH, 32, PANEL_COLOR);
  AddTextCentered(m_large, std::format("MVP Art: {}", description.name), 5, TEXT_COLOR);
  AddTextCentered(m_small,
                  std::format("{} x {} | picture {} of {} | {}", size.x, size.y, _slice + 1, description.sliceCount,
                              description.isSurface ? "surface" : "plain color"),
                  21, QUEST_COLOR);
  AddBar({0, SCREEN_HEIGHT - 32}, SCREEN_WIDTH, 32, PANEL_COLOR);
  AddTextCentered(m_small, "Up/Down: texture    Left/Right: picture    Space: animate    L: light", SCREEN_HEIGHT - 25, TEXT_COLOR);
  AddTextCentered(m_small, "Home: fleet lineup    Esc: close    F11: display size", SCREEN_HEIGHT - 13, TEXT_COLOR);
  return m_sprites;
}

std::span<const Neuron::Sprite> BattleView::BuildArtLineup(bool _lightsOn)
{
  m_sprites.clear();
  m_lights.clear();
  m_camera = {};
  m_shake = {};
  AddBackground();
  const auto show = [this](TextureId _texture, std::uint32_t _slice, const XMINT2& _center, std::string_view _name, std::int32_t _labelY)
  {
    const XMINT2& size = m_pictureSizes[static_cast<std::size_t>(_texture)];
    AddPicture(_texture, _slice, {_center.x - size.x / 2, _center.y - size.y / 2});
    AddText(m_small, _name, {_center.x - TextWidth(m_small, _name) / 2, _labelY}, TEXT_COLOR);
  };
  show(TextureId::Outpost, 2, {176, 108}, "Supplied outpost", 194);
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
  AddTextCentered(m_large, "MVP art | Native-scale fleet and props", 7, TEXT_COLOR);
  AddBar({0, SCREEN_HEIGHT - 21}, SCREEN_WIDTH, 21, PANEL_COLOR);
  AddTextCentered(m_small, "Up/Down: inspect textures    L: lights    Esc: close", SCREEN_HEIGHT - 15, QUEST_COLOR);
  return m_sprites;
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
  constexpr std::int32_t REACH_PIXELS = 10;
  for (const EdgeArrow& arrow : m_arrows)
  {
    if (std::abs(arrow.pixel.x - _scenePixel.x) <= REACH_PIXELS && std::abs(arrow.pixel.y - _scenePixel.y) <= REACH_PIXELS)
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

void BattleView::AddPicture(TextureId _texture, std::uint32_t _slice, const XMINT2& _topLeft, Tint _tint)
{
  const XMINT2& size = m_pictureSizes[static_cast<std::size_t>(_texture)];
  const std::size_t before = m_sprites.size();
  Add({0, 0, size.x, size.y}, _topLeft, _tint);
  if (m_sprites.size() > before)
  {
    Neuron::Sprite& sprite = m_sprites.back();
    sprite.textureIndex = static_cast<std::uint32_t>(_texture);
    sprite.slice = _slice;
    sprite.isSurface = DescribeTexture(_texture).isSurface ? 1U : 0U;
  }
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

void BattleView::AddText(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topLeft, Tint _tint)
{
  std::int32_t x = _topLeft.x;
  for (const char character : _text)
  {
    const std::int32_t index = character - ' ';
    if (index <= 0 || index >= static_cast<std::int32_t>(GLYPH_COUNT))
    {
      x += _alphabet.spacePixels;
      continue;
    }
    SpriteRect glyph = _alphabet.first;
    glyph.x += index * glyph.width;
    glyph.width = _alphabet.widthPixels[static_cast<std::size_t>(index)];
    Add(glyph, {x + 1, _topLeft.y + 1}, TEXT_SHADOW_COLOR);
    Add(glyph, {x, _topLeft.y}, _tint);
    x += glyph.width + 1;
  }
}

void BattleView::AddTextCentered(const Alphabet& _alphabet, std::string_view _text, std::int32_t _y, Tint _tint)
{
  AddText(_alphabet, _text, {(SCREEN_WIDTH - TextWidth(_alphabet, _text)) / 2, _y}, _tint);
}

void BattleView::AddTextRight(const Alphabet& _alphabet, std::string_view _text, const XMINT2& _topRight, Tint _tint)
{
  AddText(_alphabet, _text, {_topRight.x - TextWidth(_alphabet, _text), _topRight.y}, _tint);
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
  AddPicture(TextureId::Planet, 0, {PLANET_AT_START.x - m_camera.x / PLANET_SLOWNESS, PLANET_AT_START.y - m_camera.y / PLANET_SLOWNESS});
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
  constexpr float HIT_FLASH_SECONDS = 0.06F;
  struct Object
  {
    XMFLOAT2 position;
    TextureId texture;
    std::uint32_t slice;
    Tint tint{};
  };
  std::vector<Object> objects;
  objects.reserve(m_rocks.size() + RAIDER_COUNT + MAX_COMMANDERS + FIND_COUNT + 2);
  for (const Rock& rock : m_rocks)
  {
    objects.push_back({rock.position, TextureId::Rock, rock.shapeIndex});
  }
  if (_state.scenario == Scenario::Salvage)
  {
    objects.push_back({OUTPOST_PLACE, TextureId::Outpost, 0});
    objects.push_back({WRECK_PLACE, TextureId::Wreck, 0});
    for (std::uint32_t i = 0; i < FIND_COUNT; ++i)
    {
      if (_state.finds[i].state == FindState::Floating)
      {
        objects.push_back({_state.finds[i].position, TextureId::Finds, i});
      }
    }
  }
  for (const Contact& contact : _state.contacts)
  {
    if (contact.state == ContactState::Seen)
    {
      const TextureId texture = contact.kind == RaiderKind::Ram ? TextureId::Ram : TextureId::Lurker;
      const bool isHit = contact.sinceHitSeconds < HIT_FLASH_SECONDS;
      objects.push_back(
        {contact.position, texture, FacingSlice(contact.headingRadians, contact.isThrusting ? 1 : 0), isHit ? HOT_COLOR : Tint{}});
    }
  }
  for (const Friend& other : _state.friends)
  {
    // The same ship in another light, so that nobody takes it for their own.
    const std::int32_t row = WrenRow(other.hasScanner, other.hasRadiator, other.isThrusting ? 1 : 0);
    objects.push_back({other.position, TextureId::Wren, FacingSlice(other.headingRadians, row), FRIEND_COLOR});
  }
  if (_state.outcome != Outcome::Lost)
  {
    // The full flame flickers, which costs one sprite and keeps the engine alive.
    const std::int32_t flame = IsBlinkOn(_state.elapsedSeconds, 12.0F) ? 2 : 1;
    const CombatShip& ship = _state.ship;
    const std::int32_t row = WrenRow(ship.hasScanner, ship.hasRadiator, ship.flight.isThrusting ? flame : 0);
    objects.push_back({ship.flight.position, TextureId::Wren, FacingSlice(ship.flight.headingRadians, row)});
  }

  // What is nearer to the viewer is drawn later.
  std::ranges::sort(objects, {}, [](const Object& _object) { return _object.position.x + _object.position.y; });
  for (const Object& object : objects)
  {
    const XMINT2& size = m_pictureSizes[static_cast<std::size_t>(object.texture)];
    const XMINT2 center = OnScreen(object.position);
    AddPicture(object.texture, object.slice, {center.x - size.x / 2, center.y - size.y / 2}, object.tint);
  }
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
    for (std::int32_t i = 0; i < look.trailLength; ++i)
    {
      XMFLOAT2 point;
      const float back = -look.trailSeconds * static_cast<float>(i);
      XMStoreFloat2(&point, XMVectorMultiplyAdd(XMLoadFloat2(&shot.velocity), XMVectorReplicate(back), XMLoadFloat2(&shot.position)));
      const XMINT2 pixel = OnScreen(point);
      AddBar({pixel.x - look.size / 2, pixel.y - look.size / 2}, look.size, look.size, i == 0 ? TEXT_COLOR : look.tint);
    }
  }

  // Sparks that fly apart and fade. Their number and spread say how bad it was.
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

void BattleView::AddLight(const XMFLOAT2& _place, float _reachPixels, float _strength, Tint _color)
{
  constexpr float FULL = 255.0F;
  const XMINT2 pixel = OnScreen(_place);
  const auto reach = static_cast<std::int32_t>(_reachPixels);
  if (pixel.x > -reach && pixel.x < SCREEN_WIDTH + reach && pixel.y > -reach && pixel.y < SCREEN_HEIGHT + reach)
  {
    m_lights.push_back(
      {.position = {static_cast<float>(pixel.x), static_cast<float>(pixel.y)},
       .reachPixels = _reachPixels,
       .strength = _strength,
       .color = {static_cast<float>(_color.red) / FULL, static_cast<float>(_color.green) / FULL, static_cast<float>(_color.blue) / FULL}});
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
  std::ranges::sort(m_lights, std::greater{}, &Neuron::Light::reachPixels);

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
}

bool BattleView::AddEdgeArrow(const XMFLOAT2& _place, std::string_view _name, Tint _tint)
{
  constexpr std::int32_t MARGIN = 14;
  constexpr std::int32_t TOP_MARGIN = 38;    // Below the task.
  constexpr std::int32_t BOTTOM_MARGIN = 40; // Above what the crew says.
  constexpr std::int32_t MIDDLE_Y = (SCREEN_HEIGHT - BOTTOM_MARGIN + TOP_MARGIN) / 2;
  const XMINT2 pixel = OnScreen(_place);
  const bool isInside =
    pixel.x >= MARGIN && pixel.x < SCREEN_WIDTH - MARGIN && pixel.y >= TOP_MARGIN && pixel.y < SCREEN_HEIGHT - BOTTOM_MARGIN;
  if (!isInside)
  {
    // An arrow where the line from the middle of the screen to the place crosses the edge, with its name beside it.
    const auto dx = static_cast<float>(pixel.x - CENTER_X);
    const auto dy = static_cast<float>(pixel.y - MIDDLE_Y);
    constexpr float HALF_WIDTH = static_cast<float>(CENTER_X - MARGIN);
    constexpr float HALF_HEIGHT = static_cast<float>(MIDDLE_Y - TOP_MARGIN);
    const float shrink = std::min(HALF_WIDTH / std::max(std::abs(dx), 1.0F), HALF_HEIGHT / std::max(std::abs(dy), 1.0F));
    constexpr float ARROWS_PER_RADIAN = static_cast<float>(ARROW_COUNT) / DirectX::XM_2PI;
    SpriteRect arrow = ARROW_FIRST;
    arrow.x += Wrap(WholePixel(std::atan2(dy, dx) * ARROWS_PER_RADIAN), ARROW_COUNT) * arrow.width;
    XMINT2 edge{CENTER_X + WholePixel(dx * shrink), MIDDLE_Y + WholePixel(dy * shrink)};
    constexpr std::int32_t GROWTH_RIGHT = 160;
    if (edge.x < GROWTH_RIGHT)
    {
      edge.y = std::min(edge.y, GrowthTop() - MARGIN); // Whoever is after you matters more than what you learned.
    }
    AddCentered(arrow, edge, _tint);
    m_arrows.push_back({edge, _place});
    const std::int32_t nameX = edge.x > CENTER_X ? edge.x - 10 - TextWidth(m_small, _name) : edge.x + 10;
    // Two arrows to about the same place would write their names over each other. The later one moves down.
    constexpr std::int32_t LINE_HEIGHT = 8;
    XMINT2 text{nameX, edge.y - 3};
    const auto isTaken = [&](const XMINT2& _other)
    { return std::abs(_other.y - text.y) < LINE_HEIGHT && (_other.x > CENTER_X) == (text.x > CENTER_X); };
    for (auto taken = std::ranges::find_if(m_arrowNames, isTaken); taken != m_arrowNames.end();
         taken = std::ranges::find_if(m_arrowNames, isTaken))
    {
      text.y = taken->y + LINE_HEIGHT;
    }
    m_arrowNames.push_back(text);
    AddText(m_small, _name, text, _tint);
  }
  return isInside;
}

void BattleView::AddContact(const BattleSnapshot& _state, std::size_t _index)
{
  const Contact& contact = _state.contacts[_index];
  if (contact.state == ContactState::Unknown || contact.state == ContactState::Destroyed)
  {
    return;
  }
  const bool isSeen = contact.state == ContactState::Seen;
  const Tint tint = isSeen ? ENEMY_COLOR : WARM_COLOR;
  const XMINT2 place = OnScreen(contact.position);

  if (!AddEdgeArrow(contact.position, NameOf(contact.kind), tint))
  {
    return;
  }
  if (!isSeen)
  {
    // Something warm behind this rock, or the last place it was seen.
    const bool isTrace = contact.state == ContactState::Trace;
    if (!isTrace || IsBlinkOn(_state.elapsedSeconds, 2.0F))
    {
      AddText(m_large, "?", {place.x - 2, place.y - 4}, tint);
    }
    const std::string_view text = isTrace ? "Heat" : "Last seen";
    AddText(m_small, text, {place.x - TextWidth(m_small, text) / 2, place.y + 8}, tint);
    return;
  }

  // Its name and its hull above it.
  constexpr std::int32_t HALF = 24;
  constexpr std::int32_t BAR_WIDTH = 2 * HALF + 1;
  const std::int32_t top = place.y - HALF - 8;
  // While it is open, that word blinks in place of the name. Beside each other they do not fit.
  const bool showsOpen = contact.isOpen && IsBlinkOn(_state.elapsedSeconds, 5.0F);
  if (showsOpen)
  {
    AddText(m_large, "Open", {place.x - HALF, top - 9}, QUEST_COLOR);
  }
  else
  {
    AddText(m_small, NameOf(contact.kind), {place.x - HALF, top - 7}, TEXT_COLOR);
  }
  // Its level beside the hull, so that whoever looks for somebody to fight sees it without selecting them.
  AddTextRight(m_small, std::format("{}", contact.level), {place.x - HALF - 2, top - 1}, QUEST_COLOR);
  AddNotice(contact, {place.x - HALF, place.y + HALF + 2}, _state.elapsedSeconds);
  AddBar({place.x - HALF, top}, BAR_WIDTH, 3, EMPTY_BAR_COLOR);
  AddBar({place.x - HALF, top}, WholePixel(contact.hullFraction * static_cast<float>(BAR_WIDTH)), 3, ENEMY_COLOR);
}

void BattleView::NoteHits(const BattleSnapshot& _state, float _frameSeconds)
{
  constexpr float NUMBER_SECONDS = 0.9F;
  for (HitNumber& number : m_hitNumbers)
  {
    number.ageSeconds += _frameSeconds;
  }
  std::erase_if(m_hitNumbers, [](const HitNumber& _number) { return _number.ageSeconds > NUMBER_SECONDS; });
  for (std::size_t i = 0; i < RAIDER_COUNT; ++i)
  {
    const Contact& now = _state.contacts[i];
    const Contact& before = m_contactsBefore[i];
    const bool isDestroyed = now.state == ContactState::Destroyed;
    // What burns loses hull all the time. Only a hit starts the clock again.
    const bool isHit = now.state == ContactState::Seen && now.sinceHitSeconds < before.sinceHitSeconds;
    const float lost = (before.hullFraction - (isDestroyed ? 0.0F : now.hullFraction)) * FullHullOf(before.kind, before.level);
    if (before.state == ContactState::Seen && (isHit || isDestroyed) && lost >= 1.0F)
    {
      m_hitNumbers.push_back({.position = before.position, .damage = WholePixel(lost)});
    }
    m_contactsBefore[i] = now;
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
    AddText(m_large, std::format("{}", number.damage), {place.x + BESIDE, place.y - 6 - rise}, QUEST_COLOR);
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
    AddText(m_small, _contact.isSeeingYou ? "Watching" : "Unsure", {_place.x, _place.y + 7}, WARM_COLOR);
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
  constexpr auto DOT_COUNT = static_cast<std::int32_t>((GUN_REACH_UNITS - FIRST_UNITS) / STEP_UNITS);
  constexpr Tint LINE_COLOR{244, 200, 80, 170};
  const ShipState& flight = _state.ship.flight;
  for (const float side : {-GUN_HALF_ARC_RADIANS, GUN_HALF_ARC_RADIANS})
  {
    const XMVECTOR direction = DirectionOf(flight.headingRadians + side);
    for (std::int32_t i = 0; i < DOT_COUNT; ++i)
    {
      const float units = FIRST_UNITS + STEP_UNITS * static_cast<float>(i);
      XMFLOAT2 point;
      XMStoreFloat2(&point, XMVectorMultiplyAdd(direction, XMVectorReplicate(units), XMLoadFloat2(&flight.position)));
      AddBar(OnScreen(point), 2, 1, LINE_COLOR);
    }
  }
}

void BattleView::AddDockLights(const BattleSnapshot& _state)
{
  if (!HasSalvage(_state.scenario))
  {
    return;
  }
  // A ring of lamps in the plane the ships fly in. They blink when there is something to fit.
  constexpr std::int32_t LAMP_COUNT = 16;
  for (std::int32_t i = 0; i < LAMP_COUNT; ++i)
  {
    const float angle = DirectX::XM_2PI * static_cast<float>(i) / static_cast<float>(LAMP_COUNT);
    const XMINT2 pixel = OnScreen({DOCK_PLACE.x + std::cos(angle) * DOCK_RADIUS_UNITS, DOCK_PLACE.y + std::sin(angle) * DOCK_RADIUS_UNITS});
    const bool isLit = _state.ship.isLoaded && IsBlinkOn(_state.elapsedSeconds + static_cast<float>(i % 2) * 0.25F, 2.0F);
    AddBar({pixel.x - 1, pixel.y - 1}, 2, 2, isLit ? QUEST_COLOR : QUIET_TEXT_COLOR);
  }
}

void BattleView::AddScannerArc(const BattleSnapshot& _state)
{
  if (!_state.ship.hasScanner || _state.outcome == Outcome::Lost)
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

void BattleView::AddPlaces(const BattleSnapshot& _state)
{
  if (!HasSalvage(_state.scenario) || _state.outcome != Outcome::Fighting)
  {
    return;
  }
  // Yellow is where the task is. The rest stays quiet, but it is always there to go back to.
  const bool isLoaded = _state.ship.isLoaded;
  const bool isTaskDone = _state.ship.hasScanner || _state.ship.hasRadiator;
  static_cast<void>(AddEdgeArrow(DOCK_PLACE, "Home", isLoaded ? QUEST_COLOR : QUIET_TEXT_COLOR));
  const Tint tint = isLoaded || isTaskDone ? QUIET_TEXT_COLOR : QUEST_COLOR;
  if (std::ranges::all_of(_state.finds, [](const Find& _find) { return _find.state == FindState::Unknown; }))
  {
    static_cast<void>(AddEdgeArrow(WRECK_PLACE, "Signal", tint));
    return;
  }
  constexpr std::int32_t BELOW = 22;
  for (std::size_t i = 0; i < FIND_COUNT; ++i)
  {
    if (_state.finds[i].state != FindState::Floating)
    {
      continue;
    }
    const std::string_view name = TextOf(static_cast<FindKind>(i)).name;
    const XMINT2 place = OnScreen(_state.finds[i].position);
    if (AddEdgeArrow(_state.finds[i].position, name, tint))
    {
      AddText(m_small, name, {place.x - TextWidth(m_small, name) / 2, place.y + BELOW}, tint);
    }
  }
}

void BattleView::AddWork(const BattleSnapshot& _state)
{
  if (_state.outcome != Outcome::Fighting || !HasSalvage(_state.scenario))
  {
    return;
  }
  if (const std::optional<FindKind> kind = FindToExplain(_state))
  {
    constexpr std::int32_t TOP = ACTION_BAR_TOP - 48;
    constexpr std::int32_t HEIGHT = 36;
    const FindText& text = TextOf(*kind);
    const std::int32_t width =
      std::max({TextWidth(m_large, text.name), TextWidth(m_small, text.gain), TextWidth(m_small, text.cost)}) + 2 * PANEL_MARGIN;
    AddBar({(SCREEN_WIDTH - width) / 2, TOP}, width, HEIGHT, PANEL_COLOR);
    AddTextCentered(m_large, text.name, TOP + 5, QUEST_COLOR);
    AddTextCentered(m_small, text.gain, TOP + 17, HULL_COLOR);
    AddTextCentered(m_small, text.cost, TOP + 26, HOT_COLOR);
  }

  const std::string_view prompt = WorkPrompt(_state);
  if (prompt.empty())
  {
    return;
  }
  constexpr std::int32_t ABOVE = 46;
  constexpr float RADIUS_PIXELS = 26.0F;
  const XMINT2 ship = OnScreen(_state.ship.flight.position);
  const std::int32_t width = TextWidth(m_large, prompt) + 8;
  AddBar({ship.x - width / 2, ship.y - ABOVE - 3}, width, 13, PANEL_COLOR);
  AddText(m_large, prompt, {ship.x - width / 2 + 4, ship.y - ABOVE}, TEXT_COLOR);
  AddRing(ship, RADIUS_PIXELS, _state.workFraction, QUEST_COLOR);
}

void BattleView::AddShipBars(const BattleSnapshot& _state)
{
  if (_state.outcome == Outcome::Lost)
  {
    return;
  }
  constexpr std::int32_t WIDTH = 40;
  constexpr std::int32_t BELOW = 30;
  const XMINT2 ship = OnScreen(_state.ship.flight.position);
  const XMINT2 shield{ship.x - WIDTH / 2, ship.y + BELOW};
  const XMINT2 hull{shield.x, shield.y + 4};
  AddBar(shield, WIDTH, 3, EMPTY_BAR_COLOR);
  AddBar(shield, WholePixel(_state.ship.ShieldFraction() * static_cast<float>(WIDTH)), 3, SHIELD_COLOR);
  AddBar(hull, WIDTH, 3, EMPTY_BAR_COLOR);
  AddBar(hull, WholePixel(_state.ship.HullFraction() * static_cast<float>(WIDTH)), 3, HULL_COLOR);
  const XMINT2 heat{shield.x, hull.y + 4};
  AddBar(heat, WIDTH, 3, EMPTY_BAR_COLOR);
  if (!_state.ship.isOverheated || IsBlinkOn(_state.elapsedSeconds, 5.0F))
  {
    AddBar(heat, WholePixel(_state.ship.HeatFraction() * static_cast<float>(WIDTH)), 3, ColorOf(_state.ship.Heat()));
  }
}

void BattleView::AddSilence(const BattleSnapshot& _state)
{
  if (_state.outcome != Outcome::Fighting)
  {
    return;
  }
  const std::uint8_t targetIndex = m_selection.ContactIndex();
  const Silence silence = WhySilent(_state, targetIndex, m_isAttacking, m_rocks);
  const bool isAnybodySeen = std::ranges::any_of(_state.contacts, [](const Contact& _c) { return _c.state == ContactState::Seen; });
  // Whoever has not switched the attack on may only be looking, and hears no more than how it is done.
  const bool isWish = silence == Silence::NothingSelected ? isAnybodySeen : (m_isAttacking || CanUse(Ability::Cannon, _state, targetIndex));
  const std::string_view advice = isWish ? AdviceFor(silence, _state, targetIndex) : std::string_view{};
  const std::string_view text = advice.empty() && m_nobodySeconds > 0.0F ? "Nobody to attack: no Raider is known yet" : advice;
  if (text.empty())
  {
    return;
  }
  constexpr std::int32_t BELOW = 46;
  const XMINT2 ship = OnScreen(_state.ship.flight.position);
  const std::int32_t width = TextWidth(m_large, text);
  AddBar({ship.x - width / 2 - 3, ship.y + BELOW - 3}, width + 6, 13, PANEL_COLOR);
  AddText(m_large, text, {ship.x - width / 2, ship.y + BELOW}, m_isAttacking ? WARM_COLOR : TEXT_COLOR);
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
      AddText(m_small, contact.kind == RaiderKind::Ram ? "Charge" : "Volley", {bar.x, bar.y + 7}, HOT_COLOR);
    }
    if (contact.burnSeconds > 0.0F)
    {
      // Below its hull, as long as it still burns.
      AddBar({place.x - HALF, place.y - HALF - 4}, WholePixel(contact.burnSeconds / BURN_SECONDS * static_cast<float>(BAR_WIDTH)), 1,
             HOT_COLOR);
    }
  }
  const std::uint8_t targetIndex = m_selection.ContactIndex();
  if (targetIndex >= RAIDER_COUNT || _state.contacts[targetIndex].state != ContactState::Seen || _state.outcome != Outcome::Fighting)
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

void BattleView::AddCorners(const XMINT2& _center, const XMINT2& _half, Tint _tint)
{
  constexpr std::int32_t CORNER = 6;
  for (const std::int32_t y : {-_half.y, _half.y})
  {
    AddBar({_center.x - _half.x, _center.y + y}, CORNER, 1, _tint);
    AddBar({_center.x + _half.x - CORNER + 1, _center.y + y}, CORNER, 1, _tint);
    const std::int32_t top = _center.y + (y < 0 ? y : y - CORNER + 1);
    AddBar({_center.x - _half.x, top}, 1, CORNER, _tint);
    AddBar({_center.x + _half.x, top}, 1, CORNER, _tint);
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
  // In the order of SelectedKind. About as large as the thing itself.
  struct Look
  {
    XMINT2 half;
    Tint tint;
  };
  constexpr std::array<Look, 5> LOOKS{{
    {{}, QUIET_TEXT_COLOR},
    {{27, 27}, ENEMY_COLOR},
    {{18, 18}, QUEST_COLOR},
    {{74, 40}, QUEST_COLOR},
    {{112, 86}, HULL_COLOR},
  }};
  const Look& look = LOOKS[static_cast<std::size_t>(m_selection.Kind())];
  const bool isRaider = m_selection.Kind() == SelectedKind::Raider;
  const bool isHidden = isRaider && _state.contacts[m_selection.Index()].state != ContactState::Seen;
  const Tint tint = isHidden ? QUIET_TEXT_COLOR : look.tint;
  AddCorners(OnScreen(*place), look.half, tint);

  // The window. Every line is something that is known; the rest is left out.
  constexpr std::int32_t WIDTH = 134;
  constexpr std::int32_t MARGIN = 6;
  constexpr std::int32_t LINE_HEIGHT = 10;
  constexpr std::int32_t NOTE_HEIGHT = 9;
  constexpr std::int32_t PIP = 5;
  constexpr std::array<Tint, 4> TONES{TEXT_COLOR, QUIET_TEXT_COLOR, HULL_COLOR, ENEMY_COLOR};
  const std::int32_t left = SCREEN_WIDTH - WIDTH - 4;
  const std::int32_t top = m_notes.empty() ? 4 : static_cast<std::int32_t>(m_notes.size()) * NOTE_HEIGHT + 11;
  const std::int32_t barHeight = (text->hullFraction.has_value() ? 6 : 0) + (text->lookFraction.has_value() ? 5 : 0);
  const std::int32_t height = 19 + barHeight + static_cast<std::int32_t>(text->lines.size()) * LINE_HEIGHT;
  AddBar({left - 1, top - 1}, WIDTH + 2, height + 2, tint);
  AddBar({left, top}, WIDTH, height, TEXT_SHADOW_COLOR);
  AddText(m_large, text->title, {left + MARGIN, top + 5}, tint);
  constexpr float UNITS_PER_STEP = 10.0F; // Finer than this the number only flickers.
  const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&*place), XMLoadFloat2(&_state.ship.flight.position));
  const std::string distance = std::format("{:.0f}", std::round(XMVectorGetX(XMVector2Length(apart)) / UNITS_PER_STEP) * UNITS_PER_STEP);
  AddText(m_small, distance, {left + WIDTH - MARGIN - TextWidth(m_small, distance), top + 6}, QUIET_TEXT_COLOR);
  std::int32_t y = top + 16;
  constexpr std::int32_t BAR_WIDTH = WIDTH - 2 * MARGIN;
  if (text->hullFraction.has_value())
  {
    AddBar({left + MARGIN, y}, BAR_WIDTH, 3, EMPTY_BAR_COLOR);
    AddBar({left + MARGIN, y}, WholePixel(*text->hullFraction * static_cast<float>(BAR_WIDTH)), 3, ENEMY_COLOR);
    y += 6;
  }
  for (std::size_t i = 0; i < text->lines.size(); ++i)
  {
    const TargetText::Line& line = text->lines[i];
    AddText(m_small, line.text, {left + MARGIN, y}, TONES[static_cast<std::size_t>(line.tone)]);
    if (i == 1 && text->odds != Odds::Unknown)
    {
      // As blocks as well, because a color alone does not reach everybody.
      constexpr std::int32_t PIP_COUNT = 5;
      for (std::int32_t pip = 0; pip < PIP_COUNT; ++pip)
      {
        const bool isLit = pip < static_cast<std::int32_t>(text->odds);
        AddBar({left + WIDTH - MARGIN - (PIP_COUNT - pip) * (PIP + 2) + 2, y}, PIP, PIP, isLit ? TEXT_COLOR : EMPTY_BAR_COLOR);
      }
    }
    y += LINE_HEIGHT;
  }
  if (text->lookFraction.has_value())
  {
    AddBar({left + MARGIN, y}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
    AddBar({left + MARGIN, y}, WholePixel(*text->lookFraction * static_cast<float>(BAR_WIDTH)), 2, SCANNER_COLOR);
  }
}

void BattleView::AddAbility(const BattleSnapshot& _state, Ability _ability, const XMINT2& _topLeft)
{
  constexpr std::int32_t ICON_INSET = (ABILITY_SLOT_PIXELS - ABILITY_FIRST.width) / 2;
  const float fullSeconds = _ability == Ability::Jam ? JAM_COOLDOWN_SECONDS : SHARED_COOLDOWN_SECONDS;
  const float waitSeconds = WaitSeconds(_state.ship, _ability);
  const bool isVentWaiting = _ability == Ability::Vent && _state.ship.abilities.ventSeconds > _state.ship.abilities.sharedSeconds;
  const float waitFraction = std::min(1.0F, waitSeconds / (isVentWaiting ? VENT_COOLDOWN_SECONDS : fullSeconds));
  const std::uint8_t targetIndex = m_selection.ContactIndex();
  const bool isAttack = _ability == Ability::Cannon;
  const bool isReachable = CanUse(_ability, _state, targetIndex);
  const bool isMoment = (isAttack && m_isAttacking) || (isReachable && IsMomentFor(_ability, _state, targetIndex));

  Tint edge = isReachable ? QUIET_TEXT_COLOR : EMPTY_BAR_COLOR;
  edge = isMoment ? QUEST_COLOR : edge;
  AddBar({_topLeft.x - 1, _topLeft.y - 1}, ABILITY_SLOT_PIXELS + 2, ABILITY_SLOT_PIXELS + 2, edge);
  AddBar(_topLeft, ABILITY_SLOT_PIXELS, ABILITY_SLOT_PIXELS, TEXT_SHADOW_COLOR);
  SpriteRect icon = ABILITY_FIRST;
  icon.x += (static_cast<std::int32_t>(_ability) - 1) * icon.width;
  Add(icon, {_topLeft.x + ICON_INSET, _topLeft.y + ICON_INSET}, isReachable ? TEXT_COLOR : QUIET_TEXT_COLOR);
  // The shade goes down until the ability is ready.
  constexpr Tint SHADE{6, 6, 16, 190};
  const std::int32_t shadeHeight = WholePixel(waitFraction * static_cast<float>(ABILITY_SLOT_PIXELS));
  if (shadeHeight > 0)
  {
    AddBar({_topLeft.x, _topLeft.y + ABILITY_SLOT_PIXELS - shadeHeight}, ABILITY_SLOT_PIXELS, shadeHeight, SHADE);
  }
  const AbilityText& text = TextOf(_ability);
  const std::string_view name = isAttack && m_isAttacking ? "Attack on" : text.name;
  AddText(m_small, text.key, {_topLeft.x + 2, _topLeft.y + 2}, QUEST_COLOR);
  const std::int32_t middle = _topLeft.x + ABILITY_SLOT_PIXELS / 2;
  AddText(m_small, name, {middle - TextWidth(m_small, name) / 2, _topLeft.y + ABILITY_SLOT_PIXELS + 3},
          isMoment ? QUEST_COLOR : QUIET_TEXT_COLOR);
}

void BattleView::AddActionBar(const BattleSnapshot& _state)
{
  if (_state.outcome == Outcome::Lost || _state.outcome == Outcome::Won)
  {
    return;
  }
  constexpr std::int32_t PITCH = ABILITY_SLOT_PIXELS + 6;
  constexpr std::int32_t JAM_GAP = 8; // It does not share the cooldown of the others, so it stands apart.
  constexpr std::int32_t WIDTH = static_cast<std::int32_t>(ABILITY_COUNT) * PITCH - 6 + JAM_GAP;
  constexpr std::int32_t LEFT = (SCREEN_WIDTH - WIDTH) / 2;
  AddBar({LEFT - PANEL_MARGIN, ACTION_BAR_TOP - 5}, WIDTH + 2 * PANEL_MARGIN, SCREEN_HEIGHT - ACTION_BAR_TOP + 5, PANEL_COLOR);
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(ABILITY_COUNT); ++i)
  {
    const auto ability = static_cast<Ability>(i + 1);
    AddAbility(_state, ability, {LEFT + i * PITCH + (ability == Ability::Jam ? JAM_GAP : 0), ACTION_BAR_TOP});
  }
}

void BattleView::AddRing(const XMINT2& _center, float _radiusPixels, float _fraction, Tint _tint)
{
  constexpr std::int32_t DOT_COUNT = 40;
  const std::int32_t lit = WholePixel(std::clamp(_fraction, 0.0F, 1.0F) * static_cast<float>(DOT_COUNT));
  for (std::int32_t i = 0; i < lit; ++i)
  {
    const float angle = DirectX::XM_2PI * static_cast<float>(i) / static_cast<float>(DOT_COUNT) - DirectX::XM_PIDIV2;
    AddBar({_center.x + WholePixel(std::cos(angle) * _radiusPixels), _center.y + WholePixel(std::sin(angle) * _radiusPixels)}, 2, 2, _tint);
  }
}

void BattleView::AddPointer(const XMINT2& _pixel)
{
  if (!m_isSteering)
  {
    // An arrow that points at things, and not a crosshair: a click selects now.
    constexpr std::array<std::int32_t, 10> WIDTHS{1, 2, 3, 4, 5, 6, 7, 4, 2, 1};
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(WIDTHS.size()); ++i)
    {
      const std::int32_t width = WIDTHS[static_cast<std::size_t>(i)];
      AddBar({_pixel.x - 1, _pixel.y + i}, width + 2, 1, TEXT_SHADOW_COLOR);
      AddBar({_pixel.x, _pixel.y + i}, width, 1, TEXT_COLOR);
    }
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
    if (!AddEdgeArrow(other.position, "Friend", FRIEND_COLOR))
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
  if (m_notes.empty())
  {
    return;
  }
  constexpr std::int32_t LINE_HEIGHT = 9;
  constexpr std::int32_t MARGIN = 6;
  std::int32_t width = 0;
  for (const std::string& note : m_notes)
  {
    width = std::max(width, TextWidth(m_small, note));
  }
  AddBar({SCREEN_WIDTH - width - 2 * MARGIN, 0}, width + 2 * MARGIN, static_cast<std::int32_t>(m_notes.size()) * LINE_HEIGHT + 7,
         PANEL_COLOR);
  std::int32_t y = 5;
  for (const std::string& note : m_notes)
  {
    AddText(m_small, note, {SCREEN_WIDTH - TextWidth(m_small, note) - MARGIN, y}, TEXT_COLOR);
    y += LINE_HEIGHT;
  }
}

void BattleView::AddCrew()
{
  const bool isNewLevel = !m_growth.Headline().empty();
  const std::string_view text = isNewLevel ? std::string_view(m_growth.Headline()) : m_callout;
  if (!text.empty())
  {
    constexpr std::int32_t TOP = 6;
    const std::int32_t width = TextWidth(m_large, text) + 2 * PANEL_MARGIN;
    AddBar({(SCREEN_WIDTH - width) / 2, TOP}, width, 18, PANEL_COLOR);
    AddTextCentered(m_large, text, TOP + 5, isNewLevel ? QUEST_COLOR : TEXT_COLOR);
  }
}

std::int32_t BattleView::GrowthTop() const noexcept
{
  const auto lineCount = static_cast<std::int32_t>(m_growth.Lines().size());
  return LEVEL_TOP - (lineCount > 0 ? lineCount * GROWTH_LINE_HEIGHT + 9 : 0);
}

void BattleView::AddGrowth(const BattleSnapshot& _state)
{
  constexpr std::int32_t LEFT = 4;
  constexpr std::int32_t BAR_WIDTH = 70;
  constexpr std::int32_t MARGIN = 6;
  constexpr std::array<Tint, 3> TONES{TEXT_COLOR, SCANNER_COLOR, QUEST_COLOR};
  const Progress& progress = _state.ship.progress;
  const std::string level = std::format("Level {}", progress.level);
  const std::int32_t barLeft = LEFT + MARGIN + TextWidth(m_small, level) + MARGIN;
  AddBar({LEFT, LEVEL_TOP}, barLeft + BAR_WIDTH + MARGIN - LEFT, 14, PANEL_COLOR);
  AddText(m_small, level, {LEFT + MARGIN, LEVEL_TOP + 4}, QUEST_COLOR);
  const bool isHighest = progress.level >= HIGHEST_LEVEL;
  const float fraction = isHighest ? 1.0F : progress.experience / ExperienceNeeded(progress.level);
  AddBar({barLeft, LEVEL_TOP + 5}, BAR_WIDTH, 4, EMPTY_BAR_COLOR);
  AddBar({barLeft, LEVEL_TOP + 5}, WholePixel(fraction * static_cast<float>(BAR_WIDTH)), 4, QUEST_COLOR);

  const std::span<const GrowthLines::Line> lines = m_growth.Lines();
  if (lines.empty())
  {
    return;
  }
  std::int32_t width = 0;
  for (const GrowthLines::Line& line : lines)
  {
    width = std::max(width, TextWidth(m_small, line.text));
  }
  std::int32_t y = GrowthTop();
  AddBar({LEFT, y}, width + 2 * MARGIN, LEVEL_TOP - 2 - y, PANEL_COLOR);
  y += 5;
  for (const GrowthLines::Line& line : lines)
  {
    AddText(m_small, line.text, {LEFT + MARGIN, y}, TONES[static_cast<std::size_t>(line.tone)]);
    y += GROWTH_LINE_HEIGHT;
  }
}

void BattleView::AddSkills(const Progress& _progress)
{
  constexpr Tint BEHIND{10, 12, 28, 240};
  constexpr std::int32_t MARGIN = 16;
  constexpr std::int32_t HEAD_HEIGHT = 24;
  constexpr std::int32_t FIRST_TOP = 60;
  constexpr std::int32_t ROW_HEIGHT = 44;
  constexpr std::int32_t RIGHT = SCREEN_WIDTH - MARGIN;
  AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, BEHIND);
  AddBar({0, 0}, SCREEN_WIDTH, HEAD_HEIGHT, EMPTY_BAR_COLOR);
  const std::string title = std::format("Commander, level {}", _progress.level);
  AddText(m_large, title, {MARGIN, 8}, QUEST_COLOR);
  const bool isHighest = _progress.level >= HIGHEST_LEVEL;
  const float needed = ExperienceNeeded(_progress.level);
  constexpr std::int32_t BAR_WIDTH = 120;
  const std::int32_t barLeft = MARGIN + TextWidth(m_large, title) + MARGIN;
  AddBar({barLeft, 9}, BAR_WIDTH, 5, TEXT_SHADOW_COLOR);
  AddBar({barLeft, 9}, WholePixel((isHighest ? 1.0F : _progress.experience / needed) * static_cast<float>(BAR_WIDTH)), 5, QUEST_COLOR);
  AddText(m_small,
          isHighest ? "The highest level for now"
                    : std::format("{:.0f} of {:.0f} experience to level {}", std::floor(_progress.experience), needed, _progress.level + 1),
          {barLeft + BAR_WIDTH + 8, 9}, TEXT_COLOR);
  AddTextRight(m_small, "K or Esc: back", {RIGHT, 9}, TEXT_COLOR);

  AddText(m_small,
          std::format("At level {} a skill goes up to {}. Every level adds 5 to that, and 5% to your hull", _progress.level,
                      SkillLimitAt(_progress.level)),
          {MARGIN, 36}, QUIET_TEXT_COLOR);
  for (std::size_t i = 0; i < SKILL_COUNT; ++i)
  {
    AddSkill(_progress, static_cast<Skill>(i), FIRST_TOP + static_cast<std::int32_t>(i) * ROW_HEIGHT);
  }
  AddText(m_small, "The fight goes on while you read this. A Raider far below your level teaches little, one above it teaches more",
          {MARGIN, SCREEN_HEIGHT - 16}, QUIET_TEXT_COLOR);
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
  AddText(m_large, text.name, {LEFT, _top}, TEXT_COLOR);
  AddText(m_small, text.person, {LEFT, _top + 13}, QUIET_TEXT_COLOR);
  AddBar({BAR_LEFT, _top + 1}, BAR_WIDTH, 6, EMPTY_BAR_COLOR);
  AddBar({BAR_LEFT, _top + 1}, barOf(static_cast<float>(skill.points) / static_cast<float>(limit)), 6, SCANNER_COLOR);
  AddText(m_small, std::format("{} of {}", skill.points, limit), {NUMBER_LEFT, _top + 1}, TEXT_COLOR);
  AddBar({BAR_LEFT, _top + 14}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
  AddBar({BAR_LEFT, _top + 14}, barOf(isAtLimit ? 0.0F : skill.practice / PracticeNeeded(skill.points)), 2, QUEST_COLOR);
  AddText(m_small, isAtLimit ? "next level" : "practice", {NUMBER_LEFT, _top + 12}, QUIET_TEXT_COLOR);
  AddText(m_small, std::format("{}: +{}%", text.gain, skill.points), {TEXT_LEFT, _top + 1}, HULL_COLOR);
  AddText(m_small, text.practice, {TEXT_LEFT, _top + 12}, QUIET_TEXT_COLOR);
}

void BattleView::AddQuest(const BattleSnapshot& _state)
{
  const std::string quest = QuestText(_state);
  AddBar({0, 0}, TextWidth(m_large, quest) + 2 * PANEL_MARGIN, 28, PANEL_COLOR);
  AddText(m_large, quest, {6, 5}, QUEST_COLOR);
  // Who is seen, and why, is the heart of this fight. So it is always on the screen.
  const bool isWatched = IsWatched(_state);
  const Tint seenTint = isWatched ? WARM_COLOR : ENEMY_COLOR;
  AddText(m_large, isWatched ? "You are watched" : (_state.isSeen ? "They see you" : "Unseen"), {6, 16},
          _state.isSeen ? seenTint : COLD_COLOR);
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
  const bool isSalvage = _state.scenario == Scenario::Salvage;
  if (_state.outcome == Outcome::Waiting)
  {
    lines = {
      {isSalvage ? "Something of ours is drifting out there. See what is left of it"
                 : "Three Raiders are between these rocks. Take them one by one",
       QUEST_COLOR},
      {"W: forward   S: back   A D: turn   Hold right: turn with the mouse", TEXT_COLOR},
      {"Click, or Tab for a Raider: select   C: look closer   Esc: let go", TEXT_COLOR},
      {"1 Attack: the cannon fires by itself, and aims better each time, up to three", TEXT_COLOR},
      {"2 Lance: uses all of that aim   3 Burner: burns for 8 seconds", TEXT_COLOR},
      {"4 Vent: turns your heat into shield   E Jam: stops an attack that is orange", TEXT_COLOR},
      {"A Raider watches before it attacks. Get out of its sight, or strike first", TEXT_COLOR},
      {"Space: burst out of the way of what is marked red, with A or D to that side", TEXT_COLOR},
    };
    if (isSalvage)
    {
      lines.push_back({"Hold F: take what is in reach, or fit it at home   G: drop it", TEXT_COLOR});
    }
    lines.push_back({"K: what your crew has learned. They get better by doing it", TEXT_COLOR});
    lines.push_back({"F1: start over   F2: be the server   F3: join   F5 F6: delay   F7: loss", QUIET_TEXT_COLOR});
    lines.push_back({"F9: fight log   F11: window   Esc twice: quit   W to start", QUIET_TEXT_COLOR});
  }
  else if (_state.outcome == Outcome::Lost && isSalvage)
  {
    const bool hasLeftSomething = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state == FindState::Floating; });
    lines = {
      {"Your ship is lost. The crew is safe", ENEMY_COLOR},
      {hasLeftSomething ? "What it carried floats where it fell, and waits for you" : "Nothing is lost but time", TEXT_COLOR},
      {"R: a new Wren at home", QUIET_TEXT_COLOR},
    };
  }
  else
  {
    const bool hasWon = _state.outcome == Outcome::Won;
    lines = {
      {hasWon ? "All Raiders destroyed" : "Your ship is lost", hasWon ? QUEST_COLOR : ENEMY_COLOR},
      {std::format("{:.0f} seconds, hull {:.0f}%", _state.elapsedSeconds, _state.ship.HullFraction() * 100.0F), TEXT_COLOR},
      {"The next three: one of your level, one 2 above and one 4 above", TEXT_COLOR},
      {isSalvage ? "R: from the start, and perhaps the other find   K: skills" : "R: fight again   K: skills", QUIET_TEXT_COLOR},
    };
  }
  constexpr std::int32_t LINE_HEIGHT = 13;
  constexpr std::int32_t TOP = 44;
  std::int32_t width = 0;
  for (const Line& line : lines)
  {
    width = std::max(width, TextWidth(m_large, line.text) + 2 * PANEL_MARGIN);
  }
  AddBar({(SCREEN_WIDTH - width) / 2, TOP}, width, static_cast<std::int32_t>(lines.size()) * LINE_HEIGHT + 10, PANEL_COLOR);
  std::int32_t y = TOP + 7;
  for (const Line& line : lines)
  {
    AddTextCentered(m_large, line.text, y, line.tint);
    y += LINE_HEIGHT;
  }
}

} // namespace Game
