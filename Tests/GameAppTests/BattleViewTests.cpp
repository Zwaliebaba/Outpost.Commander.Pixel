#include "pch.h"

#include "BattleView.h"
#include "FirstEvening.h"
#include "FrameCapture.h"
#include "GameTexts.h"
#include "GameTextures.h"
#include "PartsTexts.h"
#include "SalvageTexts.h"
#include "StoryTexts.h"
#include "Warren.h"
#include "TestTextures.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace NeuronClientTests;
using namespace Neuron;
using namespace Game;
using namespace DirectX;

namespace GameAppTests
{

  namespace
  {

    std::span<const std::byte> PictureBytes(const Image& _image, std::uint32_t _slice)
    {
      const std::size_t bytesPerPicture = std::size_t{_image.widthPixels} * _image.heightPixels * 4;
      return std::span(_image.bytes).subspan(_slice * bytesPerPicture, bytesPerPicture);
    }

    std::size_t MaterialPixels(std::span<const std::byte> _picture, std::byte _material)
    {
      std::size_t count = 0;
      for (std::size_t i = 0; i < _picture.size(); i += 4)
      {
        count += _picture[i] == _material ? 1U : 0U;
      }
      return count;
    }

    std::vector<Sprite> SpritesOf(std::span<const Sprite> _frame, TextureId _texture)
    {
      std::vector<Sprite> sprites;
      for (const Sprite& sprite : _frame)
      {
        if (sprite.textureIndex == static_cast<std::uint32_t>(_texture))
        {
          sprites.push_back(sprite);
        }
      }
      return sprites;
    }

    std::uint32_t OutpostSlice(BattleView& _view, const BattleSnapshot& _state)
    {
      const auto station = SpritesOf(_view.Build(_state, {}), TextureId::Outpost);
      Assert::AreEqual(std::size_t{1}, station.size());
      return station.front().slice;
    }

    bool SameTint(const Tint& _left, const Tint& _right) noexcept
    {
      return _left.red == _right.red && _left.green == _right.green && _left.blue == _right.blue && _left.alpha == _right.alpha;
    }

    bool HasLook(const Sprite& _sprite, Look _look) noexcept
    {
      return _sprite.palette == static_cast<std::uint32_t>(_look) + 1;
    }

    bool HasText(const GameTextures& _textures, std::span<const Sprite> _frame, std::string_view _text, Tint _tint, bool _large = false)
    {
      GameCanvas expected(_textures);
      expected.AddInk(_large ? expected.Large() : expected.Small(), _text, {0, 0}, _tint);
      const auto sameGlyph = [](const Sprite& _a, const Sprite& _b)
      {
        return _a.textureIndex == _b.textureIndex && _a.source.x == _b.source.x && _a.source.y == _b.source.y &&
               _a.source.width == _b.source.width && SameTint(_a.tint, _b.tint);
      };
      return !std::ranges::search(_frame, expected.Sprites(), sameGlyph).empty();
    }

    bool HasSmallText(const GameTextures& _textures, std::span<const Sprite> _frame, std::string_view _text, Tint _tint)
    {
      return HasText(_textures, _frame, _text, _tint);
    }

    std::vector<Sprite> DockLamps(std::span<const Sprite> _frame)
    {
      // The guidance ring has 16 two-pixel lamps. The test snapshots have no scanner or work progress ring.
      auto lamps = SpritesOf(_frame, TextureId::Interface);
      std::erase_if(lamps, [](const Sprite& _sprite)
                    { return _sprite.width != 2 || _sprite.height != 2 || _sprite.source.x != WHITE.x || _sprite.source.y != WHITE.y; });
      return lamps;
    }

    /// The evening is over, and every key has come by.
    Story StoryAfterTheEvening()
    {
      Story story;
      story.power = Power::Full;
      story.Learn(Word::MadeBeds);
      story.raiderCount = MOST_RAIDERS;
      story.hasReadLog = true;
      return story;
    }

    /// Nobody leads by the hand any more, and the whole interface is there.
    void EndTheLeading(BattleSnapshot& _state)
    {
      _state.story = StoryAfterTheEvening();
      _state.story.trail = Trail::CourierSent;
      _state.story.secondShip = {.isLookedAt = true, .isDone = {true, true, true, true}, .hasChosen = true};
      _state.finds[WRECK_FIND_COUNT - 1].state = FindState::Stored;
      _state.finds[static_cast<std::size_t>(FindKind::HeatStore)].state = FindState::Stored;
      _state.courier.state = CourierState::Nowhere;
    }

  } // namespace

  TEST_CLASS(BattleViewTests)
  {
  public:
    TEST_METHOD(WithoutAStateThePictureIsBlack)
    {
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      const GameTextures textures = LoadTextures();
      SpriteRenderer sprites(graphics, textures.images, textures.palette);
      BattleView view(textures);
      const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, view.BuildBlank());
      Assert::IsTrue(std::ranges::all_of(pixels, [](std::uint32_t _pixel) { return _pixel == 0xFF000000U; }));
      view.SetNotes({"Connecting"});
      Assert::IsTrue(view.BuildBlank().size() > 1); // Who waits for another server still reads that.
    }

    TEST_METHOD(TheViewDrawsAFullPicture)
    {
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      const GameTextures textures = LoadTextures();
      SpriteRenderer sprites(graphics, textures.images, textures.palette);
      BattleSnapshot state;
      state.contacts[0] = {.kind = RaiderKind::Ram,
                           .state = ContactState::Seen,
                           .position = {80.0F, -60.0F},
                           .headingRadians = 2.0F,
                           .hullFraction = 0.5F,
                           .isThrusting = true,
                           .isOpen = true,
                           .sinceHitSeconds = 1.0F};
      state.marks.push_back(
        {.from = {80.0F, -60.0F}, .headingRadians = 2.0F, .lengthUnits = 200.0F, .halfWidthUnits = 14.0F, .progress = 0.5F});
      BattleView view(textures);
      view.Follow(state, {320, 180}, 0.0F);
      const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, view.Build(state, {}));

      // Planet, rocks, ship and text together use far more colors than a frame in which one of them is missing its texture.
      const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
      Assert::IsTrue(colors.size() > 60);
      // The Wren sits in the middle of the screen, so that is not empty space.
      Assert::AreNotEqual(pixels[2 * SCENE_WIDTH_PIXELS + 400],
                          pixels[SCENE_HEIGHT_PIXELS / 2 * SCENE_WIDTH_PIXELS + SCENE_WIDTH_PIXELS / 2]);
    }

    TEST_METHOD(ThePictureIsTheSameOnBothSidesOfTheEdgeOfASector)
    {
      // One place has two names, one in each sector. The ship, the stars and the grid must not jump when the other name begins.
      const GameTextures textures = LoadTextures();
      const auto draw = [&](const Sector& _sector, const XMFLOAT2& _place)
      {
        BattleSnapshot state;
        state.outcome = Outcome::Fighting;
        state.region = {3, 40};
        state.ship.sector = _sector;
        state.ship.flight.position = _place;
        BattleView view(textures);
        view.Follow(state, {320, 180}, 0.0F);
        const std::span<const Sprite> sprites = view.Build(state, {});
        return std::vector<Sprite>(sprites.begin(), sprites.end());
      };
      const auto compare = [&](const Sector& _a, const XMFLOAT2& _placeA, const Sector& _b, const XMFLOAT2& _placeB)
      {
        const std::vector<Sprite> a = draw(_a, _placeA);
        const std::vector<Sprite> b = draw(_b, _placeB);
        Assert::AreEqual(a.size(), b.size());
        for (std::size_t i = 0; i < a.size(); ++i)
        {
          Assert::IsTrue(a[i].x == b[i].x && a[i].y == b[i].y);
        }
      };
      constexpr float EDGE_UNITS = SECTOR_UNITS / 2.0F;
      compare({-5, 2}, {EDGE_UNITS, 100.0F}, {-4, 2}, {-EDGE_UNITS, 100.0F});
      compare({9, -1}, {70.0F, EDGE_UNITS}, {9, 0}, {70.0F, -EDGE_UNITS});
    }

    TEST_METHOD(TheShipShowsShieldDamageSeparatelyFromCargoCapacity)
    {
      BattleSnapshot state;
      state.scenario = Scenario::FightOnly;
      state.outcome = Outcome::Fighting;
      state.ship.fitted.Add(FindKind::DeepShield);
      state.ship.holdCount = 2;
      state.ship.shield = 16.0F; // Eight of the forty pixels, with twenty occupied by the cargo.
      state.ship.hull = 20.0F;
      state.ship.heat = 100.0F;
      state.ship.isOverheated = true;
      state.elapsedSeconds = 0.15F; // The overheated bar blinks, the resource icon and warning do not.
      const GameTextures textures = LoadTextures();
      BattleView view(textures);
      view.Follow(state, {320, 180}, 0.0F);
      const auto hasBar = [](std::span<const Sprite> _frame, const XMINT2& _topLeft, const XMINT2& _size, Tint _tint)
      {
        return std::ranges::any_of(_frame,
                                   [&](const Sprite& _sprite)
                                   {
                                     return _sprite.textureIndex == static_cast<std::uint32_t>(TextureId::Interface) &&
                                            _sprite.source.x == WHITE.x && _sprite.source.y == WHITE.y && _sprite.x == _topLeft.x &&
                                            _sprite.y == _topLeft.y && _sprite.width == _size.x && _sprite.height == _size.y &&
                                            SameTint(_sprite.tint, _tint);
                                   });
      };
      const auto frame = view.Build(state, {303, 210});
      Assert::IsTrue(hasBar(frame, {300, 209}, {8, 3}, SHIELD_COLOR)); // Shield damage is the dark space before the capacity hatching.
      constexpr Tint TAKEN{92, 58, 66, 255};
      constexpr Tint HATCH{146, 114, 132, 255};
      Assert::IsTrue(hasBar(frame, {320, 209}, {20, 3}, TAKEN));
      Assert::IsTrue(hasBar(frame, {322, 209}, {1, 1}, HATCH));
      Assert::IsTrue(hasBar(frame, {293, 208}, {5, 1}, SHIELD_COLOR)); // The shield icon persists whatever its fill.
      Assert::IsTrue(hasBar(frame, {344, 213}, {1, 1}, HOT_COLOR));    // Critical hull warning.
      Assert::IsTrue(hasBar(frame, {344, 218}, {1, 1}, HOT_COLOR));    // Overheated warning even while the bar is dark.
      Assert::IsTrue(HasSmallText(textures, frame, "Shield 16/40 (80 without cargo)", TEXT_COLOR));

      state.ship.holdCount = 0;
      state.ship.shield = state.ship.WholeShield();
      const auto full = view.Build(state, {303, 210});
      Assert::IsTrue(hasBar(full, {300, 209}, {40, 3}, SHIELD_COLOR));
      Assert::IsFalse(hasBar(full, {320, 209}, {20, 3}, TAKEN));
      Assert::IsTrue(HasSmallText(textures, full, "Shield 80/80", TEXT_COLOR));

      state.ship.holdCount = HOLD_SIZE;
      state.ship.shield = 0.0F;
      const auto loaded = view.Build(state, {303, 210});
      Assert::IsTrue(hasBar(loaded, {300, 209}, {40, 3}, TAKEN));
      Assert::IsFalse(hasBar(loaded, {300, 209}, {40, 3}, SHIELD_COLOR));
      Assert::IsTrue(HasSmallText(textures, loaded, "Shield 0/0 (80 without cargo)", TEXT_COLOR));

      state.ship.kind = OwnShip::RamWithCallSign;
      state.ship.fitted = {};
      state.ship.holdCount = 2;
      const auto disguised = view.Build(state, {303, 210});
      Assert::IsFalse(hasBar(disguised, {300, 209}, {40, 3}, TAKEN));
      Assert::IsFalse(hasBar(disguised, {300, 209}, {40, 3}, SHIELD_COLOR));
      Assert::IsFalse(hasBar(disguised, {320, 209}, {20, 3}, TAKEN));
      Assert::IsTrue(HasSmallText(textures, disguised, "No shield (call sign)", TEXT_COLOR));

      state.ship.kind = OwnShip::Wren;
      state.ship.fitted.Add(FindKind::DeepShield);
      state.ship.holdCount = 0;
      state.ship.shield = state.ship.WholeShield();
      state.ship.isTowing = true;
      constexpr Tint INACTIVE{58, 74, 104, 255};
      const auto towing = view.Build(state, {303, 210});
      Assert::IsTrue(hasBar(towing, {300, 209}, {40, 3}, INACTIVE));
      Assert::IsFalse(hasBar(towing, {300, 209}, {40, 3}, SHIELD_COLOR));
      Assert::IsTrue(hasBar(towing, {344, 208}, {1, 1}, WARM_COLOR));
      Assert::IsTrue(HasSmallText(textures, towing, "Shield 80/80 (off while towing)", TEXT_COLOR));
    }

    TEST_METHOD(EdgeArrowsShowOnlyKnownDistancesAndCanBeClickedEvenWhenPackedTogether)
    {
      const GameTextures textures = LoadTextures();
      BattleSnapshot state;
      state.scenario = Scenario::FightOnly;
      state.outcome = Outcome::Fighting;
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {1000.0F, -1000.0F}};
      state.contacts[1] = {.state = ContactState::Trace, .position = {900.0F, -900.0F}};
      state.contacts[2] = {.kind = RaiderKind::Lurker, .state = ContactState::LastKnown, .position = {800.0F, -800.0F}};
      BattleView view(textures);
      view.Follow(state, {320, 180}, 0.0F);
      const auto frame = view.Build(state, {});
      Assert::IsTrue(HasSmallText(textures, frame, "Ram 1410 u", ENEMY_COLOR));
      Assert::IsTrue(HasSmallText(textures, frame, "Heat about 1270 u", WARM_COLOR));
      Assert::IsTrue(HasSmallText(textures, frame, "Lurker about 1130 u", WARM_COLOR));

      std::vector<XMINT2> arrows;
      for (const Sprite& sprite : frame)
      {
        if (sprite.textureIndex == static_cast<std::uint32_t>(TextureId::Interface) && sprite.source.y == ARROW_FIRST.y &&
            sprite.source.x < ARROW_COUNT * ARROW_FIRST.width && sprite.width == ARROW_FIRST.width && sprite.height == ARROW_FIRST.height)
        {
          arrows.push_back({sprite.x + sprite.width / 2, sprite.y + sprite.height / 2});
        }
      }
      Assert::AreEqual(std::size_t{3}, arrows.size());
      for (std::size_t i = 0; i < arrows.size(); ++i)
      {
        for (std::size_t j = 0; j < i; ++j)
        {
          Assert::IsTrue(std::abs(arrows[i].y - arrows[j].y) >= ARROW_FIRST.height);
        }
        const XMFLOAT2 clicked = view.PlaceClicked(arrows[i]);
        Assert::AreEqual(state.contacts[i].position.x, clicked.x);
        Assert::AreEqual(state.contacts[i].position.y, clicked.y);
        Selection selection;
        selection.Step(state, {.clickPlace = clicked});
        Assert::AreEqual(static_cast<std::uint8_t>(i), selection.ContactIndex());
        const XMFLOAT2 name = view.PlaceClicked({arrows[i].x - 24, arrows[i].y});
        Assert::AreEqual(clicked.x, name.x); // The name moves with its arrow and points to the same contact.
        Assert::AreEqual(clicked.y, name.y);
      }

      Selection selected;
      selected.Step(state, {.clickPlace = state.contacts[2].position, .wantsCloserLook = true});
      view.SetHelm(false, false, selected);
      Assert::IsTrue(HasSmallText(textures, view.Build(state, {}), "about 1130 u", QUIET_TEXT_COLOR));
      state.contacts[1].state = ContactState::Unknown;
      Assert::IsFalse(HasSmallText(textures, view.Build(state, {}), "Heat about 1270 u", WARM_COLOR));
    }

    TEST_METHOD(VeryDistantNavigationOnlyShowsDirection)
    {
      const GameTextures textures = LoadTextures();
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.region = {10000, 0}; // Too far for PlaceSeenFrom to carry its precise range.
      BattleView view(textures);
      view.Follow(state, {320, 180}, 0.0F);
      const auto frame = view.Build(state, {});
      Assert::IsTrue(HasSmallText(textures, frame, "Outpost far", QUEST_COLOR));
    }

    TEST_METHOD(EveryMaterialOfASurfaceTextureIsInThePalette)
    {
      const GameTextures textures = LoadTextures();
      for (std::size_t i = 0; i < TEXTURE_COUNT; ++i)
      {
        if (!DescribeTexture(static_cast<TextureId>(i)).isSurface)
        {
          continue;
        }
        const std::vector<std::byte>& bytes = textures.images[i].bytes;
        std::uint32_t highest = 0;
        for (std::size_t texel = 0; texel < bytes.size(); texel += 4)
        {
          highest = std::max(highest, std::to_integer<std::uint32_t>(bytes[texel]));
        }
        Assert::IsTrue(highest > 0);
        Assert::IsTrue(highest < textures.palette.heightPixels);
      }
    }

    TEST_METHOD(EveryLookHasItsOwnColorsAndLeavesWhatGlowsAlone)
    {
      const Image palette = LoadTextures().palette;
      Assert::AreEqual(LOOK_COUNT, std::size_t{palette.sliceCount});
      const auto normal = PictureBytes(palette, static_cast<std::uint32_t>(Look::Normal));
      for (std::uint32_t look = 1; look < palette.sliceCount; ++look)
      {
        const auto changed = PictureBytes(palette, look);
        Assert::IsFalse(std::ranges::equal(normal, changed));
        for (std::size_t i = 0; i < normal.size(); i += 4)
        {
          Assert::IsTrue(normal[i + 3] == changed[i + 3]); // Empty stays empty.
          Assert::IsTrue(normal[i + 3] == std::byte{255} || std::ranges::equal(normal.subspan(i, 4), changed.subspan(i, 4)));
        }
      }
    }

    TEST_METHOD(AnObjectShowsWhatItIsWithAPaletteAndNeverWithATint)
    {
      BattleSnapshot state;
      state.scenario = Scenario::Salvage;
      state.outcome = Outcome::Fighting;
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {40.0F, 0.0F}, .sinceHitSeconds = 0.0F};
      state.contacts[1] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {90.0F, 0.0F}, .sinceHitSeconds = 1.0F};
      state.story.power = Power::Emergency;
      state.story.caller = CallerState::Floating;
      state.callerPlace = {0.0F, 60.0F};
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const auto frame = view.Build(state, {});
      Assert::IsTrue(std::ranges::all_of(frame, [](const Sprite& _sprite) { return _sprite.palette == 0 || SameTint(_sprite.tint, {}); }));
      const auto raiders = SpritesOf(frame, TextureId::Ram);
      Assert::AreEqual(std::size_t{2}, raiders.size());
      Assert::IsTrue(HasLook(raiders[0], Look::Hit) && HasLook(raiders[1], Look::Normal));
      const auto countAt = [&](const XMFLOAT2& _place, TextureId _texture, Look _look)
      {
        state.ship.flight.position = _place;
        view.Follow(state, {320, 180}, 0.0F);
        const auto sprites = SpritesOf(view.Build(state, {}), _texture);
        return std::ranges::count_if(sprites, [_look](const Sprite& _sprite) { return HasLook(_sprite, _look); });
      };
      Assert::IsTrue(countAt(BREAKER_PLACE, TextureId::CargoCrate, Look::Wanted) > 0);
      state.callerPlace = BREAKER_PLACE;
      Assert::IsTrue(countAt(BREAKER_PLACE, TextureId::CargoCrate, Look::Theirs) > 0);
      // The rocks of the Warren are colder than all others.
      Assert::IsTrue(countAt(WARREN_PLACE, TextureId::Rock, Look::Warren) > 3);
      Assert::IsTrue(countAt(WARREN_PLACE, TextureId::Rock, Look::Normal) == 0);
      Assert::IsTrue(countAt(DOCK_PLACE, TextureId::Rock, Look::Warren) == 0);
      // Nothing that looks like loot floats around the key, unless a Raider left it there.
      Assert::IsTrue(countAt(KEY_PLACE, TextureId::CargoCrate, Look::Warren) == 0);
      Assert::IsTrue(countAt(KEY_PLACE, TextureId::CargoCrate, Look::Normal) == 0);
      state.piles.push_back({.position = KEY_PLACE, .parts = PartsCarriedBy(RaiderKind::Ram, true)});
      Assert::IsTrue(countAt(KEY_PLACE, TextureId::CargoCrate, Look::Normal) == 1);
    }

    TEST_METHOD(TheArtPreviewUsesTheRightTypeAndSliceOfEveryTexture)
    {
      const GameTextures textures = LoadTextures();
      Assert::AreEqual(TEXTURE_COUNT, textures.images.size());
      Assert::AreEqual(5U, textures.palette.widthPixels);
      BattleView view(textures);
      for (std::size_t i = 0; i < TEXTURE_COUNT; ++i)
      {
        const auto texture = static_cast<TextureId>(i);
        const TextureDescription& description = DescribeTexture(texture);
        Assert::AreEqual(description.sliceCount, textures.images[i].sliceCount);
        for (const std::uint32_t slice : {0U, description.sliceCount - 1})
        {
          const auto frame = view.BuildArtPreview(texture, slice, true);
          // The planet and interface also appear in the background or text, so check the full asset rectangle.
          const auto width = static_cast<std::int32_t>(textures.images[i].widthPixels);
          const auto height = static_cast<std::int32_t>(textures.images[i].heightPixels);
          const auto expectedX = static_cast<std::int32_t>(SCENE_WIDTH_PIXELS) / 2 - width / 2;
          const auto expectedY = static_cast<std::int32_t>(SCENE_HEIGHT_PIXELS) / 2 - height / 2;
          const auto found = std::ranges::find_if(frame,
                                                  [&](const Sprite& _sprite)
                                                  {
                                                    return _sprite.textureIndex == i && _sprite.slice == slice && _sprite.x == expectedX &&
                                                           _sprite.y == expectedY && _sprite.source.width == width &&
                                                           _sprite.source.height == height;
                                                  });
          Assert::IsTrue(found != frame.end());
          Assert::AreEqual(description.isSurface ? 1U : 0U, found->palette);
          Assert::AreEqual(description.isSurface, !view.Lights().empty());
        }
      }
    }

    TEST_METHOD(TheMvpArtLineupAndAllNewTexturesRender)
    {
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      const GameTextures textures = LoadTextures();
      SpriteRenderer sprites(graphics, textures.images, textures.palette);
      BattleView view(textures);
      const auto lineup = view.BuildArtLineup(true);
      const auto pixels = RenderFrame(graphics, scene, sprites, lineup, view.Lights());
      const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
      Assert::IsTrue(colors.size() > 60);
      const auto unlitLineup = view.BuildArtLineup(false);
      const auto unlitPixels = RenderFrame(graphics, scene, sprites, unlitLineup, view.Lights());
      Assert::IsTrue(pixels != unlitPixels);

      // The preview has stars, a planet and text. Remove its asset to prove that the loaded texture itself is drawn.
      for (std::size_t i = static_cast<std::size_t>(TextureId::Freighter); i < TEXTURE_COUNT; ++i)
      {
        const auto texture = static_cast<TextureId>(i);
        const auto preview = view.BuildArtPreview(texture, 0, true);
        const auto assetPixels = RenderFrame(graphics, scene, sprites, preview, view.Lights());
        std::vector<Sprite> background(preview.begin(), preview.end());
        std::erase_if(background, [i](const Sprite& _sprite) { return _sprite.textureIndex == i; });
        const auto backgroundPixels = RenderFrame(graphics, scene, sprites, background, view.Lights());
        Assert::IsTrue(assetPixels != backgroundPixels);
      }
    }

    TEST_METHOD(TheAnimatedSurfaceSlicesHoldRotatingRocksAndChangingLights)
    {
      const GameTextures textures = LoadTextures();
      const Image& rocks = textures.images[static_cast<std::size_t>(TextureId::Rock)];
      Assert::AreEqual(ROCK_SHAPE_COUNT * ROCK_ROTATION_FRAME_COUNT, rocks.sliceCount);
      for (std::uint32_t shape = 0; shape < ROCK_SHAPE_COUNT; ++shape)
      {
        const std::uint32_t first = shape * ROCK_ROTATION_FRAME_COUNT;
        for (std::uint32_t i = 1; i < ROCK_ROTATION_FRAME_COUNT; ++i)
        {
          Assert::IsFalse(std::ranges::equal(PictureBytes(rocks, first), PictureBytes(rocks, first + i)));
        }
      }

      const Image& station = textures.images[static_cast<std::size_t>(TextureId::Outpost)];
      Assert::AreEqual(OUTPOST_FRAME_COUNT, station.sliceCount);
      const auto changingLights = [&](OutpostFrame _before, OutpostFrame _after)
      {
        const auto before = PictureBytes(station, static_cast<std::uint32_t>(_before));
        const auto after = PictureBytes(station, static_cast<std::uint32_t>(_after));
        const auto glows = [&](std::byte _material) {
          return textures.palette.bytes.at(std::to_integer<std::size_t>(_material) * textures.palette.widthPixels * 4 + 3) ==
                 std::byte{128};
        };
        bool sameSilhouette = true;
        bool changed = false;
        std::ptrdiff_t addedGlowingPixels = 0;
        for (std::size_t i = 0; i < before.size(); i += 4)
        {
          sameSilhouette = sameSilhouette && ((before[i] == std::byte{0}) == (after[i] == std::byte{0}));
          changed = changed || before[i] != after[i] || before[i + 1] != after[i + 1];
          addedGlowingPixels += static_cast<std::ptrdiff_t>(glows(after[i])) - static_cast<std::ptrdiff_t>(glows(before[i]));
        }
        Assert::IsTrue(sameSilhouette && changed);
        return addedGlowingPixels;
      };
      static_cast<void>(changingLights(OutpostFrame::Restored, OutpostFrame::RestoredBeaconDark));
      static_cast<void>(changingLights(OutpostFrame::Supplied, OutpostFrame::SuppliedBeaconDark));
      // The emergency lamps use red material and take light; the yellow lamps of full power glow by themselves.
      Assert::AreEqual(std::ptrdiff_t{0}, changingLights(OutpostFrame::Abandoned, OutpostFrame::EmergencyFirstLamp));
      Assert::AreEqual(std::ptrdiff_t{0}, changingLights(OutpostFrame::EmergencyFirstLamp, OutpostFrame::EmergencyHangar));
      Assert::IsTrue(changingLights(OutpostFrame::EmergencyHangar, OutpostFrame::FullPowerFirstLamp) > 0);
      Assert::IsTrue(changingLights(OutpostFrame::FullPowerFirstLamp, OutpostFrame::FullPowerHangar) > 0);
      Assert::IsTrue(changingLights(OutpostFrame::FullPowerHangar, OutpostFrame::FullPowerWindow) > 0);
    }

    TEST_METHOD(TheShipsHaveNavigationAndDistinctEnginePicturesAtTheirOwnFacings)
    {
      const GameTextures textures = LoadTextures();
      constexpr auto FACINGS = static_cast<std::uint32_t>(FACING_COUNT);
      constexpr auto FLAMES = static_cast<std::uint32_t>(FLAME_COUNT);
      constexpr std::byte GREEN_LAMP{13};
      constexpr std::byte RED_LAMP{14};
      Assert::IsTrue(textures.palette.heightPixels >= 15U);
      Assert::IsTrue(textures.palette.bytes[13U * 5U * 4U + 3U] == std::byte{128});
      Assert::IsTrue(textures.palette.bytes[14U * 5U * 4U + 3U] == std::byte{128});
      const auto flamePixels = [](std::span<const std::byte> _picture)
      { return MaterialPixels(_picture, std::byte{11}) + MaterialPixels(_picture, std::byte{12}); };

      for (const TextureId texture :
           {TextureId::Wren, TextureId::Ram, TextureId::Lurker, TextureId::Freighter, TextureId::Scout, TextureId::EscapePod})
      {
        const Image& image = textures.images[static_cast<std::size_t>(texture)];
        Assert::AreEqual(SHIP_SLICE_COUNT, image.sliceCount);
        const bool isFriendly = texture == TextureId::Wren || texture == TextureId::Freighter || texture == TextureId::EscapePod;
        const std::byte identity = isFriendly ? GREEN_LAMP : RED_LAMP;
        std::uint32_t visibleSmall = 0;
        std::uint32_t largerFull = 0;
        for (std::uint32_t facing = 0; facing < FACINGS; ++facing)
        {
          for (std::uint32_t row = 0; row < FLAMES; ++row)
          {
            const auto dark = PictureBytes(image, row * FACINGS + facing);
            const auto lit = PictureBytes(image, (row + FLAMES) * FACINGS + facing);
            Assert::IsTrue(MaterialPixels(dark, identity) > 0);
            Assert::AreEqual(MaterialPixels(dark, identity), MaterialPixels(lit, identity));
            Assert::IsFalse(std::ranges::equal(dark, lit));
            for (std::size_t i = 0; i < dark.size(); i += 4)
            {
              Assert::IsTrue((dark[i] == std::byte{0}) == (lit[i] == std::byte{0}));
            }
          }
          const auto idle = PictureBytes(image, facing);
          const auto smallFlame = PictureBytes(image, FACINGS + facing);
          const auto fullFlame = PictureBytes(image, 2U * FACINGS + facing);
          Assert::AreEqual(std::size_t{0}, flamePixels(idle));
          Assert::IsTrue(flamePixels(fullFlame) >= flamePixels(smallFlame));
          visibleSmall += flamePixels(smallFlame) > 0 ? 1U : 0U;
          largerFull += flamePixels(fullFlame) > flamePixels(smallFlame) ? 1U : 0U;
        }
        // The rear exhaust of some of the unused craft can be hidden behind its hull in a nose-on view.
        if (texture == TextureId::Wren || texture == TextureId::Ram || texture == TextureId::Lurker)
        {
          Assert::AreEqual(FACINGS, visibleSmall);
          Assert::AreEqual(FACINGS, largerFull);
        }
        else
        {
          Assert::IsTrue(visibleSmall >= 12U && largerFull >= 15U);
        }
      }

      const Image& wren = textures.images[static_cast<std::size_t>(TextureId::Wren)];
      const Image& fits = textures.images[static_cast<std::size_t>(TextureId::WrenFits)];
      for (std::uint32_t facing = 0; facing < FACINGS; ++facing)
      {
        const auto dark = PictureBytes(wren, facing);
        const auto lit = PictureBytes(wren, FLAMES * FACINGS + facing);
        for (std::size_t kind = 0; kind < FIND_COUNT; ++kind)
        {
          const auto part = PictureBytes(fits, FitSlice(static_cast<FindKind>(kind), facing));
          bool seesIdentity = false;
          bool seesFlash = false;
          for (std::size_t i = 0; i < part.size(); i += 4)
          {
            seesIdentity = seesIdentity || (part[i] == std::byte{0} && dark[i] == GREEN_LAMP);
            seesFlash = seesFlash || (part[i] == std::byte{0} && dark[i] != lit[i]);
          }
          Assert::IsTrue(seesIdentity && seesFlash);
        }
      }
    }

    TEST_METHOD(TheFlightSpritesReflectThrustAndKeepTheirFittingsAndVisibility)
    {
      constexpr auto FACINGS = static_cast<std::uint32_t>(FACING_COUNT);
      constexpr auto FLAMES = static_cast<std::uint32_t>(FLAME_COUNT);
      BattleSnapshot state;
      state.scenario = Scenario::FightOnly;
      state.outcome = Outcome::Fighting;
      state.ship.fitted.Add(FindKind::Scanner);
      state.ship.flight.headingRadians = 0.0F;
      state.friends.push_back({.position = {-30.0F, 30.0F}, .headingRadians = XM_PIDIV2, .fitted = {}});
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {60.0F, -60.0F}, .isThrusting = true};
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const auto ownSlice = [&]()
      {
        const auto frame = view.Build(state, {});
        const auto ships = SpritesOf(frame, TextureId::Wren);
        const auto own = std::ranges::find_if(ships, [](const Sprite& _sprite) { return !HasLook(_sprite, Look::Friend); });
        Assert::IsTrue(own != ships.end());
        Assert::AreEqual(0U, own->slice % FACINGS);
        const auto fits = SpritesOf(frame, TextureId::WrenFits);
        Assert::AreEqual(std::size_t{1}, fits.size());
        Assert::AreEqual(FitSlice(FindKind::Scanner, 0), fits.front().slice);
        return own->slice;
      };
      state.elapsedSeconds = 0.1F;
      Assert::AreEqual(FLAMES * FACINGS, ownSlice());
      state.elapsedSeconds = 0.9F;
      Assert::AreEqual(0U, ownSlice());
      state.ship.flight.isThrusting = true;
      state.elapsedSeconds = 0.06F;
      Assert::AreEqual(1U, ownSlice() / FACINGS % FLAMES);
      state.ship.burstSeconds = 0.1F;
      Assert::AreEqual(2U, ownSlice() / FACINGS % FLAMES);

      auto frame = view.Build(state, {});
      const auto raiders = SpritesOf(frame, TextureId::Ram);
      Assert::AreEqual(std::size_t{1}, raiders.size());
      Assert::IsTrue(raiders.front().slice / FACINGS % FLAMES > 0);
      auto ships = SpritesOf(frame, TextureId::Wren);
      auto other = std::ranges::find_if(ships, [](const Sprite& _sprite) { return HasLook(_sprite, Look::Friend); });
      Assert::IsTrue(other != ships.end());
      Assert::AreEqual(0U, other->slice / FACINGS % FLAMES);
      state.friends[0].isThrusting = true;
      state.contacts[0].state = ContactState::Trace;
      frame = view.Build(state, {});
      Assert::IsTrue(SpritesOf(frame, TextureId::Ram).empty());
      ships = SpritesOf(frame, TextureId::Wren);
      other = std::ranges::find_if(ships, [](const Sprite& _sprite) { return HasLook(_sprite, Look::Friend); });
      Assert::IsTrue(other != ships.end());
      Assert::IsTrue(other->slice / FACINGS % FLAMES > 0);
    }

    TEST_METHOD(TheDishTurnsOnlyOnFullPowerAndStaysOnTheRoof)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = DOCK_PLACE;
      BattleView view(LoadTextures());
      state.elapsedSeconds = 2.0F;
      view.Follow(state, {320, 180}, 0.0F);
      for (const Power power : {Power::Dark, Power::Emergency, Power::BreakerAboard, Power::Full})
      {
        state.story.power = power;
        view.Follow(state, {320, 180}, 0.0F);
        const auto frame = view.Build(state, {});
        const auto outpost = SpritesOf(frame, TextureId::Outpost);
        const auto radar = SpritesOf(frame, TextureId::RadarDish);
        Assert::AreEqual(std::size_t{1}, outpost.size());
        Assert::AreEqual(std::size_t{1}, radar.size());
        Assert::AreEqual(23, radar[0].x + radar[0].width / 2 - (outpost[0].x + outpost[0].width / 2));
        Assert::AreEqual(-35, radar[0].y + radar[0].height / 2 - (outpost[0].y + outpost[0].height / 2));
        Assert::AreEqual(RadarDishSlice(state.elapsedSeconds, power == Power::Full), radar[0].slice);
      }
      const auto first = SpritesOf(view.Build(state, {}), TextureId::RadarDish);
      state.elapsedSeconds += 1.0F;
      const auto next = SpritesOf(view.Build(state, {}), TextureId::RadarDish);
      Assert::AreNotEqual(first[0].slice, next[0].slice);
      Assert::AreEqual(first[0].x, next[0].x);
      Assert::AreEqual(first[0].y, next[0].y);
      state.ship.sector = {1, 0};
      Assert::IsTrue(SpritesOf(view.Build(state, {}), TextureId::RadarDish).empty());
    }

    TEST_METHOD(TheFarshieldSignalAndWreckEffectsAnimateAtTheirFixedPlaces)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = WRECK_PLACE;
      const GameTextures textures = LoadTextures();
      BattleView view(textures);
      view.Follow(state, {320, 180}, 0.0F);
      const auto initial = view.Build(state, {});
      const auto wreck = SpritesOf(initial, TextureId::Wreck);
      const auto beacon = SpritesOf(initial, TextureId::Beacon);
      Assert::AreEqual(std::size_t{1}, wreck.size());
      Assert::AreEqual(std::size_t{1}, beacon.size());
      Assert::AreEqual(2, beacon[0].x + beacon[0].width / 2 - (wreck[0].x + wreck[0].width / 2));
      Assert::AreEqual(26, beacon[0].y + beacon[0].height / 2 - (wreck[0].y + wreck[0].height / 2));
      Assert::AreEqual(static_cast<std::uint32_t>(BeaconFrame::ActivePulse), beacon[0].slice);
      Assert::AreEqual(0U, wreck[0].slice);

      state.elapsedSeconds = 0.35F;
      const auto dark = SpritesOf(view.Build(state, {}), TextureId::Beacon);
      Assert::AreEqual(static_cast<std::uint32_t>(BeaconFrame::ActiveDark), dark[0].slice);
      state.elapsedSeconds = 0.5F;
      Assert::AreEqual(static_cast<std::uint32_t>(BeaconFrame::ActivePulse), SpritesOf(view.Build(state, {}), TextureId::Beacon)[0].slice);
      state.elapsedSeconds = 1.4F;
      const auto rotated = SpritesOf(view.Build(state, {}), TextureId::Wreck);
      Assert::IsTrue(rotated[0].slice > 0 && rotated[0].slice < WRECK_DEBRIS_FRAME_COUNT);
      state.elapsedSeconds = 5.5F;
      const auto frame = view.Build(state, {});
      const auto spark = SpritesOf(frame, TextureId::Wreck);
      const auto buoy = SpritesOf(frame, TextureId::Beacon);
      Assert::IsTrue(spark[0].slice >= WRECK_DEBRIS_FRAME_COUNT);
      Assert::AreEqual(wreck[0].x, spark[0].x);
      Assert::AreEqual(wreck[0].y, spark[0].y);
      Assert::AreEqual(beacon[0].x, buoy[0].x);
      Assert::AreEqual(beacon[0].y, buoy[0].y);
      state.ship.sector = {1, 0};
      const auto outside = view.Build(state, {});
      Assert::IsTrue(SpritesOf(outside, TextureId::Wreck).empty() && SpritesOf(outside, TextureId::Beacon).empty());
    }

    TEST_METHOD(TheWreckBeaconAndRadarArtHasItsAnimatedPictures)
    {
      const GameTextures textures = LoadTextures();
      const auto& radar = textures.images[static_cast<std::size_t>(TextureId::RadarDish)];
      Assert::AreEqual(RADAR_DISH_FRAME_COUNT, radar.sliceCount);
      for (std::uint32_t i = 1; i < RADAR_DISH_FRAME_COUNT; ++i)
      {
        Assert::IsFalse(std::ranges::equal(PictureBytes(radar, 0), PictureBytes(radar, i)));
      }
      const auto& beacon = textures.images[static_cast<std::size_t>(TextureId::Beacon)];
      const auto active = PictureBytes(beacon, static_cast<std::uint32_t>(BeaconFrame::Active));
      for (const BeaconFrame phase : {BeaconFrame::ActiveDark, BeaconFrame::ActivePulse})
      {
        const auto picture = PictureBytes(beacon, static_cast<std::uint32_t>(phase));
        Assert::IsFalse(std::ranges::equal(active, picture));
        for (std::size_t i = 0; i < active.size(); i += 4)
        {
          Assert::IsTrue((active[i] == std::byte{0}) == (picture[i] == std::byte{0}));
        }
      }
      for (const TextureId texture :
           {TextureId::Wreck, TextureId::WrenWreck, TextureId::RamWreck, TextureId::LurkerWreck, TextureId::ScoutWreck})
      {
        const Image& image = textures.images[static_cast<std::size_t>(texture)];
        const bool isFarshield = texture == TextureId::Wreck;
        const std::uint32_t faces = isFarshield ? 1U : static_cast<std::uint32_t>(FACING_COUNT);
        const std::uint32_t poses = isFarshield ? WRECK_DEBRIS_FRAME_COUNT : SHIP_WRECK_DEBRIS_FRAME_COUNT;
        Assert::AreEqual(poses * WRECK_SPARK_COUNT * faces, image.sliceCount);
        for (std::uint32_t facing = 0; facing < faces; ++facing)
        {
          for (std::uint32_t pose = 0; pose < poses; ++pose)
          {
            const auto off = PictureBytes(image, pose * faces + facing);
            const auto on = PictureBytes(image, (pose + poses) * faces + facing);
            Assert::IsFalse(std::ranges::equal(off, on));
            if (pose > 0)
            {
              Assert::IsFalse(std::ranges::equal(PictureBytes(image, facing), off));
            }
          }
        }
      }
    }

    TEST_METHOD(TheArtInspectorKeepsTheChosenShipFacingAndBeaconState)
    {
      constexpr auto FACINGS = static_cast<std::uint32_t>(FACING_COUNT);
      constexpr auto FLAMES = static_cast<std::uint32_t>(FLAME_COUNT);
      for (const TextureId texture :
           {TextureId::Wren, TextureId::Ram, TextureId::Lurker, TextureId::Freighter, TextureId::Scout, TextureId::EscapePod})
      {
        for (const float seconds : {0.0F, 0.06F, 1.4F, 2.9F})
        {
          const auto idle = PreviewAnimationSlice(texture, 5U, seconds);
          const auto moving = PreviewAnimationSlice(texture, 2U * FACINGS + 5U, seconds);
          Assert::AreEqual(5U, idle % FACINGS);
          Assert::AreEqual(5U, moving % FACINGS);
          Assert::AreEqual(0U, idle / FACINGS % FLAMES);
          Assert::IsTrue(moving / FACINGS % FLAMES > 0);
        }
      }
      for (const BeaconFrame frame : {BeaconFrame::Offline, BeaconFrame::Damaged})
      {
        const auto slice = static_cast<std::uint32_t>(frame);
        Assert::AreEqual(slice, PreviewAnimationSlice(TextureId::Beacon, slice, 0.1F));
        Assert::AreEqual(slice, PreviewAnimationSlice(TextureId::Beacon, slice, 0.5F));
      }
      Assert::AreEqual(static_cast<std::uint32_t>(BeaconFrame::ActiveDark),
                       PreviewAnimationSlice(TextureId::Beacon, static_cast<std::uint32_t>(BeaconFrame::Active), 1.2F));
      Assert::AreEqual(7U, PreviewAnimationSlice(TextureId::WrenWreck, 7U, 5.5F) % FACINGS);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::EmergencyHangar),
                       PreviewAnimationSlice(TextureId::Outpost, static_cast<std::uint32_t>(OutpostFrame::EmergencyHangar), 2.0F));
    }

    TEST_METHOD(RocksTurnIndependentlyAroundTheirFixedPlaces)
    {
      BattleSnapshot state;
      state.ship.flight.position = WRECK_PLACE;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const auto first = SpritesOf(view.Build(state, {}), TextureId::Rock);
      Assert::IsTrue(first.size() > 2);
      const std::vector<Rock> rocks = BuildRockField();
      const std::uint32_t pictureCount = DescribeTexture(TextureId::Rock).sliceCount;
      std::set<std::uint32_t> phases;
      for (const Sprite& sprite : first)
      {
        const XMFLOAT2 place = view.WorldBelow({sprite.x + sprite.width / 2, sprite.y + sprite.height / 2});
        const auto rock =
          std::ranges::find_if(rocks, [&](const Rock& _rock)
                               { return std::abs(_rock.position.x - place.x) < 1.0F && std::abs(_rock.position.y - place.y) < 1.0F; });
        Assert::IsTrue(rock != rocks.end());
        Assert::IsTrue(sprite.slice < pictureCount);
        Assert::AreEqual(rock->shapeIndex, sprite.slice / ROCK_ROTATION_FRAME_COUNT);
        phases.insert(sprite.slice % ROCK_ROTATION_FRAME_COUNT);
      }
      Assert::IsTrue(phases.size() > 1);

      state.elapsedSeconds = 7.0F;
      const auto later = SpritesOf(view.Build(state, {}), TextureId::Rock);
      Assert::AreEqual(first.size(), later.size());
      std::set<std::uint32_t> turns;
      for (std::size_t i = 0; i < first.size(); ++i)
      {
        Assert::AreEqual(first[i].x, later[i].x);
        Assert::AreEqual(first[i].y, later[i].y);
        Assert::AreEqual(first[i].width, later[i].width);
        Assert::AreEqual(first[i].height, later[i].height);
        Assert::IsTrue(later[i].slice < pictureCount);
        Assert::AreEqual(first[i].slice / ROCK_ROTATION_FRAME_COUNT, later[i].slice / ROCK_ROTATION_FRAME_COUNT);
        Assert::AreNotEqual(first[i].slice, later[i].slice);
        turns.insert((later[i].slice + ROCK_ROTATION_FRAME_COUNT - first[i].slice) % ROCK_ROTATION_FRAME_COUNT);
      }
      Assert::IsTrue(turns.size() > 1); // Not every rock turns by the same amount in seven seconds.

      state.elapsedSeconds = 0.0F;
      const auto again = SpritesOf(view.Build(state, {}), TextureId::Rock);
      Assert::AreEqual(first.size(), again.size());
      for (std::size_t i = 0; i < first.size(); ++i)
      {
        Assert::AreEqual(first[i].slice, again[i].slice);
      }

      state.ship.sector = {1, 0}; // The same local coordinates in a different sector have no rocks of this region.
      view.Follow(state, {320, 180}, 0.0F);
      Assert::IsTrue(SpritesOf(view.Build(state, {}), TextureId::Rock).empty());
    }

    TEST_METHOD(AMarkStandsAboveWhatTheFirstEveningNeeds)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story.power = Power::Emergency;
      BattleView view(LoadTextures());
      const auto marks = [&](const XMFLOAT2& _place)
      {
        state.ship.flight.position = _place;
        view.Follow(state, {320, 180}, 0.0F);
        return SpritesOf(view.Build(state, {}), TextureId::MvpUi);
      };
      Assert::IsTrue(marks(DOCK_PLACE).empty()); // Far away there is only the arrow.
      for (const float away : {0.0F, 45.0F, 90.0F})
      {
        const std::vector<Sprite> there = marks({BREAKER_PLACE.x + away, BREAKER_PLACE.y + away}); // The breaker goes up, to the edge.
        Assert::AreEqual(std::size_t{1}, there.size());
        Assert::IsTrue(there.front().source.x == QUEST_ICON.x && there.front().source.y == QUEST_ICON.y);
        Assert::IsTrue(there.front().y >= 0 && there.front().y < EVENING_BOX.topLeft.y);
      }
      state.story.power = Power::BreakerAboard;
      Assert::IsTrue(marks(DOCK_PLACE).empty()); // Home needs no mark.
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::WarrenSeen;
      Assert::AreEqual(std::size_t{2}, marks(WarrenPlace(0.0F, -360.0F)).size()); // Left or right.
    }

    TEST_METHOD(TheThreeWrecksAndTheCourierAreDrawnWhereTheStoryNeedsThem)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      BattleView view(LoadTextures());
      const auto count = [&](Trail _trail, const XMFLOAT2& _place, TextureId _texture)
      {
        state.story.trail = _trail;
        state.ship.flight.position = _place;
        view.Follow(state, {320, 180}, 0.0F);
        return SpritesOf(view.Build(state, {}), _texture).size();
      };
      const XMFLOAT2 before{WRECKS_PLACE.x, WRECKS_PLACE.y + 165.0F};
      Assert::AreEqual(std::size_t{1}, count(Trail::ListRead, before, TextureId::CourierWreck));
      Assert::AreEqual(std::size_t{1}, count(Trail::CourierTowed, before, TextureId::CourierWreck));
      state.courier.state = CourierState::Leaving;
      state.courier.position = DOCK_PLACE;
      Assert::AreEqual(std::size_t{1}, count(Trail::CourierSent, DOCK_PLACE, TextureId::Courier)); // It flies again.
      state.courier.state = CourierState::Nowhere;
      Assert::AreEqual(std::size_t{0}, count(Trail::CourierSent, DOCK_PLACE, TextureId::Courier));
      Assert::AreEqual(std::size_t{0}, count(Trail::CourierSent, before, TextureId::CourierWreck));
    }

    TEST_METHOD(ARingShowsFromHowFarATowingShipIsSeen)
    {
      BattleView view(LoadTextures());
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::CourierTowed;
      state.ship.flight.position = {200.0F, -700.0F};
      // How wide the ring of this color is on the screen. Zero is none.
      const auto widthOf = [&](const Tint& _tint)
      {
        view.Follow(state, {320, 180}, 0.0F);
        const auto isDot = [&](const Sprite& _sprite)
        {
          return _sprite.width == 2 && _sprite.height == 1 && _sprite.tint.red == _tint.red && _sprite.tint.green == _tint.green &&
                 _sprite.tint.blue == _tint.blue;
        };
        auto dots = view.Build(state, {}) | std::views::filter(isDot);
        const auto [least, most] = std::ranges::minmax_element(dots, {}, &Sprite::x);
        return least == dots.end() ? 0 : static_cast<std::int32_t>(most->x - least->x);
      };
      Assert::IsTrue(widthOf(SHIELD_COLOR) == 0 && widthOf(HOT_COLOR) == 0);
      state.ship.isTowing = true;
      const std::int32_t cold = widthOf(SHIELD_COLOR);
      Assert::IsTrue(cold > 200 && widthOf(HOT_COLOR) == 0);
      state.ship.heat = 50.0F;
      Assert::IsTrue(widthOf(HOT_COLOR) > 2 * cold && widthOf(SHIELD_COLOR) == 0);
      state.ship.fitted.Add(FindKind::HeatStore);
      Assert::AreEqual(cold, widthOf(SHIELD_COLOR));
    }

    TEST_METHOD(InesSendsYouHomeForTheHeatStoreOnce)
    {
      BattleView view(LoadTextures());
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::LetterFound;
      state.courier = {.state = CourierState::Adrift, .position = DRIFTING_WRECK_PLACES[0]};
      state.ship.flight.position = DRIFTING_WRECK_PLACES[0];
      state.finds[static_cast<std::size_t>(FindKind::HeatStore)].state = FindState::Stored;
      const auto hasHome = [&]
      {
        view.Follow(state, {320, 180}, 0.0F);
        // The yellow arrow to the outpost stands at the left edge, above the box of Ines.
        return std::ranges::any_of(view.Build(state, {}),
                                   [](const Sprite& _sprite)
                                   {
                                     return _sprite.x < 60 && _sprite.y > 60 && _sprite.y < 290 && _sprite.tint.red == QUEST_COLOR.red &&
                                            _sprite.tint.green == QUEST_COLOR.green && _sprite.tint.blue == QUEST_COLOR.blue;
                                   });
      };
      const bool withLetter = hasHome();
      view.NoteLetter(true);
      Assert::IsTrue(!withLetter && hasHome());
      state.hangarVisits = 1; // They were there, and left without it.
      Assert::IsFalse(hasHome());
    }

    TEST_METHOD(TheOutpostBeaconPulsesOnlyOnFullPower)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      const GameTextures textures = LoadTextures();
      BattleView view(textures);
      for (const Power power : {Power::Dark, Power::Emergency, Power::BreakerAboard})
      {
        state.story.power = power;
        const OutpostFrame expected = power == Power::Dark ? OutpostFrame::Abandoned : OutpostFrame::EmergencyHangar;
        for (const float seconds : {0.1F, 1.5F, 3.1F})
        {
          state.elapsedSeconds = seconds;
          view.Follow(state, {320, 180}, 0.0F);
          Assert::AreEqual(static_cast<std::uint32_t>(expected), OutpostSlice(view, state));
        }
      }

      // A commander whose story was already fully powered when the game opened has the ordinary pulse immediately.
      BattleView savedView(textures);
      state.story.power = Power::Full;
      state.elapsedSeconds = 0.1F;
      savedView.Follow(state, {320, 180}, 0.0F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Restored), OutpostSlice(savedView, state));
      state.elapsedSeconds = 1.5F;
      savedView.Follow(state, {320, 180}, 0.0F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::RestoredBeaconDark), OutpostSlice(savedView, state));
      state.elapsedSeconds = 3.1F;
      savedView.Follow(state, {320, 180}, 0.0F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Restored), OutpostSlice(savedView, state));
    }

    TEST_METHOD(TheStationLooksSuppliedWhenTheWorkshopRuns)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story.power = Power::Full;
      const GameTextures textures = LoadTextures();
      const Image& station = textures.images[static_cast<std::size_t>(TextureId::Outpost)];
      const auto glowingPixels = [&](OutpostFrame _frame)
      {
        const auto picture = PictureBytes(station, static_cast<std::uint32_t>(_frame));
        std::size_t count = 0;
        for (std::size_t i = 0; i < picture.size(); i += 4)
        {
          count += picture[i] == std::byte{16} ? 1U : 0U; // Amber: a lit room.
        }
        return count;
      };
      Assert::AreEqual(std::size_t{0}, glowingPixels(OutpostFrame::Abandoned));
      Assert::IsTrue(glowingPixels(OutpostFrame::Supplied) * 4 >= glowingPixels(OutpostFrame::Restored) * 5); // A quarter more, at least.

      BattleView view(textures);
      state.elapsedSeconds = 0.1F;
      view.Follow(state, {320, 180}, 0.0F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Restored), OutpostSlice(view, state));
      state.story.secondShip.isDone[static_cast<std::size_t>(RamSection::Fuel)] = true;
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Supplied), OutpostSlice(view, state));
      state.elapsedSeconds = 1.5F;
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::SuppliedBeaconDark), OutpostSlice(view, state));
    }

    TEST_METHOD(TheGeneratorLightsFollowDockWorkAndGoDarkIfItStops)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = DOCK_PLACE;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Abandoned), OutpostSlice(view, state));
      Assert::IsTrue(view.Lights().empty());
      state.workFraction = 0.40F;
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::EmergencyFirstLamp), OutpostSlice(view, state));
      Assert::AreEqual(std::size_t{1}, view.Lights().size());
      const float firstLampStrength = view.Lights().front().strength;
      state.workFraction = 0.85F;
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::EmergencyHangar), OutpostSlice(view, state));
      Assert::AreEqual(std::size_t{1}, view.Lights().size());
      Assert::IsTrue(view.Lights().front().strength > firstLampStrength);
      state.workFraction = 0.0F;
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Abandoned), OutpostSlice(view, state));
      Assert::IsTrue(view.Lights().empty());

      state.workFraction = 0.85F;
      state.story.caller = CallerState::Floating;
      state.callerPlace = DOCK_PLACE;
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Abandoned), OutpostSlice(view, state));
      state.story.caller = CallerState::Nowhere;
      state.piles.push_back({.position = DOCK_PLACE, .parts = {.counts = {1, 0, 0}}});
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Abandoned), OutpostSlice(view, state));
      state.piles.clear();
      state.ship.flight.position = FIND_PLACES[0];
      state.finds[0] = {.state = FindState::Floating, .position = FIND_PLACES[0]};
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Abandoned), OutpostSlice(view, state));

      state.ship.flight.position = DOCK_PLACE;
      state.ship.sector = {1, 0};
      Assert::IsTrue(SpritesOf(view.Build(state, {}), TextureId::Outpost).empty());
    }

    TEST_METHOD(TheBreakerRepairLightsTheOutpostWhenTheCommanderNextFliesOutside)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story.power = Power::BreakerAboard;
      state.ship.flight.position = DOCK_PLACE;
      state.isDocked = true;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);

      state.story.power = Power::Full;
      state.elapsedSeconds = 10.0F;
      view.Follow(state, {320, 180}, 0.1F);
      state.elapsedSeconds = 15.0F;
      view.Follow(state, {320, 180}, 5.0F); // The scene is still inside the station, even after the time of the animation.

      state.isDocked = false;
      view.Follow(state, {320, 180}, 0.0F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::FullPowerFirstLamp), OutpostSlice(view, state));
      Assert::AreEqual(std::size_t{1}, view.Lights().size()); // The other hangar lamp is still red.
      state.elapsedSeconds += 0.85F;
      view.Follow(state, {320, 180}, 0.85F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::FullPowerHangar), OutpostSlice(view, state));
      Assert::IsTrue(view.Lights().empty());
      state.elapsedSeconds += 0.85F;
      view.Follow(state, {320, 180}, 0.85F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::FullPowerWindow), OutpostSlice(view, state));
      state.elapsedSeconds += 0.55F;
      view.Follow(state, {320, 180}, 0.55F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Unfolding), OutpostSlice(view, state));
      state.elapsedSeconds += 0.30F;
      view.Follow(state, {320, 180}, 0.30F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::RestoredBeaconDark), OutpostSlice(view, state));

      // Another visit leaves the fully powered station on its regular beacon pulse.
      state.isDocked = true;
      view.Follow(state, {320, 180}, 0.1F);
      state.isDocked = false;
      state.elapsedSeconds = 18.1F;
      view.Follow(state, {320, 180}, 0.1F);
      Assert::AreEqual(static_cast<std::uint32_t>(OutpostFrame::Restored), OutpostSlice(view, state));
    }

    TEST_METHOD(DockGuidanceMovesAroundThePoweredRingAndCargoKeepsItsOwnSignal)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const auto brightPositions = [](const std::vector<Sprite>& _lamps)
      {
        std::set<std::pair<std::int32_t, std::int32_t>> positions;
        for (const Sprite& lamp : _lamps)
        {
          if (!SameTint(lamp.tint, DOCK_UNLIT_COLOR))
          {
            positions.emplace(lamp.x, lamp.y);
          }
        }
        return positions;
      };
      const auto isQuestColor = [](const Sprite& _lamp) { return SameTint(_lamp.tint, QUEST_COLOR); };
      const auto litCount = [&](Power _power, float _workFraction)
      {
        state.story.power = _power;
        state.workFraction = _workFraction;
        const auto lamps = DockLamps(view.Build(state, {}));
        constexpr Tint RED_LAMP{206, 62, 58, 210};
        return static_cast<std::size_t>(std::ranges::count_if(lamps, [&](const Sprite& _lamp) { return SameTint(_lamp.tint, RED_LAMP); }));
      };
      Assert::AreEqual(std::size_t{0}, litCount(Power::Dark, 0.0F));
      Assert::AreEqual(std::size_t{8}, litCount(Power::Dark, 0.5F)); // One after the other, as long as somebody works on the generator.
      Assert::AreEqual(std::size_t{16}, litCount(Power::Emergency, 0.0F));
      Assert::AreEqual(std::size_t{16}, litCount(Power::BreakerAboard, 0.0F));
      state.story.power = Power::Full;
      state.elapsedSeconds = 0.1F;
      const auto first = DockLamps(view.Build(state, {}));
      state.elapsedSeconds = 0.7F;
      const auto later = DockLamps(view.Build(state, {}));
      Assert::AreEqual(std::size_t{16}, first.size());
      Assert::AreEqual(first.size(), later.size());
      Assert::IsTrue(!brightPositions(first).empty() && brightPositions(first) != brightPositions(later));
      Assert::IsTrue(std::ranges::none_of(first, isQuestColor) && std::ranges::none_of(later, isQuestColor));
      for (std::size_t i = 0; i < first.size(); ++i)
      {
        Assert::AreEqual(first[i].x, later[i].x);
        Assert::AreEqual(first[i].y, later[i].y);
      }

      state.ship.flight.position = WRECK_PLACE;
      Assert::IsTrue(DockLamps(view.Build(state, {})).empty()); // From afar there are only the lamps on the arms of the hangar.
      state.ship.flight.position = DOCK_PLACE;
      state.ship.sector = {1, 0};
      Assert::IsTrue(DockLamps(view.Build(state, {})).empty());
      state.ship.sector = state.region;
      state.ship.holdCount = 1;
      state.finds[0] = {.state = FindState::Carried, .holdOrder = 0};
      state.elapsedSeconds = 0.0F;
      const auto cargoFirst = DockLamps(view.Build(state, {}));
      state.elapsedSeconds = 0.25F;
      const auto cargoLater = DockLamps(view.Build(state, {}));
      Assert::AreEqual(std::size_t{16}, cargoFirst.size());
      Assert::AreEqual(cargoFirst.size(), cargoLater.size());
      Assert::AreEqual(std::ptrdiff_t{8}, std::ranges::count_if(cargoFirst, isQuestColor));
      Assert::AreEqual(std::ptrdiff_t{8}, std::ranges::count_if(cargoLater, isQuestColor));
      Assert::AreEqual(std::size_t{8}, brightPositions(cargoFirst).size());
      Assert::AreEqual(std::size_t{8}, brightPositions(cargoLater).size());
      Assert::IsTrue(brightPositions(cargoFirst) != brightPositions(cargoLater));
    }

    TEST_METHOD(ADestroyedOrUnknownRaiderIsNotDrawn)
    {
      BattleSnapshot state;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const std::size_t emptyCount = view.Build(state, {}).size();
      state.contacts[1] = {.kind = RaiderKind::Lurker,
                           .state = ContactState::Seen,
                           .position = {40.0F, 40.0F},
                           .headingRadians = 0.0F,
                           .hullFraction = 1.0F,
                           .isThrusting = false,
                           .isOpen = false,
                           .sinceHitSeconds = 1.0F};
      Assert::IsTrue(view.Build(state, {}).size() > emptyCount);
      state.contacts[1].state = ContactState::Unknown;
      Assert::AreEqual(emptyCount, view.Build(state, {}).size());
    }

    TEST_METHOD(TheActionBarIsThereAndThePictureMovesTowardsTheTarget)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.contacts[1].kind = RaiderKind::Lurker;
      state.contacts[1].state = ContactState::Seen;
      state.contacts[1].position = {60.0F, 0.0F};
      BattleView view(LoadTextures());
      const auto isIcon = [](const Sprite& _sprite)
      { return _sprite.textureIndex == 0 && _sprite.source.y == ABILITY_FIRST.y && _sprite.source.x >= ABILITY_FIRST.x; };
      view.Follow(state, {320, 180}, 0.0F);
      Assert::IsTrue(std::ranges::count_if(view.Build(state, {}), isIcon) == 2); // In the first fight there are two keys.
      EndTheLeading(state);
      state.story.raiderCount = 1;
      Assert::IsTrue(std::ranges::count_if(view.Build(state, {}), isIcon) == 3); // One more for each Raider that was destroyed.
      state.story.raiderCount = 2;
      Assert::IsTrue(std::ranges::count_if(view.Build(state, {}), isIcon) == 4);
      EndTheLeading(state);
      const std::span<const Sprite> idle = view.Build(state, {});
      const std::size_t idleCount = idle.size();
      Assert::IsTrue(std::ranges::count_if(idle, isIcon) == static_cast<std::ptrdiff_t>(ABILITY_COUNT));

      // The mouse is in the corner of the screen, and the picture still moves towards the target and shows what it prepares.
      Selection selection;
      selection.Step(state, {.wantsNearest = true});
      view.SetHelm(true, false, selection);
      state.contacts[1].castFraction = 0.5F;
      view.Follow(state, {0, 0}, 10.0F);
      Assert::IsTrue(view.WorldBelow({320, 180}).x > 20.0F);
      Assert::IsTrue(view.Build(state, {}).size() > idleCount);
    }

    TEST_METHOD(TheCannonButtonDistinguishesAReadyGunFromABlockedOrCoolingOne)
    {
      BattleSnapshot state;
      state.scenario = Scenario::FightOnly;
      state.outcome = Outcome::Fighting;
      state.contacts[0] = {.kind = RaiderKind::Ram, .state = ContactState::Seen, .position = {100.0F, 0.0F}};
      BattleView view(LoadTextures());
      const auto cannonIcon = [](std::span<const Sprite> _frame)
      {
        const auto icon = std::ranges::find_if(_frame,
                                               [](const Sprite& _sprite)
                                               {
                                                 return _sprite.textureIndex == 0 && _sprite.source.x == ABILITY_FIRST.x &&
                                                        _sprite.source.y == ABILITY_FIRST.y &&
                                                        _sprite.source.width == ABILITY_FIRST.width &&
                                                        _sprite.source.height == ABILITY_FIRST.height;
                                               });
        Assert::IsTrue(icon != _frame.end());
        return *icon;
      };
      view.Follow(state, {320, 180}, 0.0F);
      Assert::IsTrue(SameTint(cannonIcon(view.Build(state, {})).tint, QUIET_TEXT_COLOR));

      Selection selection;
      selection.Step(state, {.wantsNearest = true});
      view.SetHelm(true, false, selection);
      const Sprite ready = cannonIcon(view.Build(state, {}));
      Assert::IsTrue(SameTint(ready.tint, TEXT_COLOR));

      state.ship.cannonSeconds = CannonSeconds(state.ship) / 2.0F;
      const std::span<const Sprite> waiting = view.Build(state, {});
      constexpr Tint SHADE{6, 6, 16, 190};
      constexpr std::int32_t SLOT = 22;
      const XMINT2 topLeft{ready.x - (SLOT - ready.width) / 2, ready.y - (SLOT - ready.height) / 2};
      Assert::IsTrue(std::ranges::any_of(waiting,
                                         [&](const Sprite& _sprite)
                                         {
                                           return _sprite.x == topLeft.x && _sprite.y == topLeft.y + SLOT / 2 && _sprite.width == SLOT &&
                                                  _sprite.height == SLOT / 2 && SameTint(_sprite.tint, SHADE);
                                         }));
    }

    TEST_METHOD(TheScreenOfTheCrewCoversThePictureAndEveryTextFits)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.progress.level = 4;
      state.ship.progress.skills.fill({.points = 25});
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const std::size_t usualCount = view.Build(state, {320, 180}).size(); // In the corner a part of the pointer is outside.
      view.ShowSkills(true);
      const std::span<const Sprite> frame = view.Build(state, {320, 180});
      Assert::IsTrue(frame.size() > usualCount);
      for (const Sprite& sprite : frame.subspan(usualCount))
      {
        Assert::IsTrue(sprite.x >= 0 && sprite.x + sprite.width <= static_cast<std::int32_t>(SCENE_WIDTH_PIXELS));
      }
    }

    TEST_METHOD(OnTheFirstEveningTheKeysAppearWhenTheyAreOfUse)
    {
      BattleView view(LoadTextures());
      BattleSnapshot state;
      const auto count = [&]
      {
        view.Follow(state, {320, 180}, 0.0F);
        return view.Build(state, {320, 180}).size();
      };
      state.outcome = Outcome::Fighting;
      state.story.power = Power::Full;
      state.story.Learn(Word::MadeBeds);
      const std::size_t quiet = count();
      const auto showsAction = [&]
      {
        return std::ranges::any_of(
          view.Build(state, {320, 180}), [](const Sprite& _sprite)
          { return _sprite.textureIndex == 0 && _sprite.source.y == ABILITY_FIRST.y && _sprite.source.x >= ABILITY_FIRST.x; });
      };
      Assert::IsFalse(showsAction());
      state.contacts[0] = {.state = ContactState::Seen};
      static_cast<void>(count());
      Assert::IsTrue(showsAction());
      state.contacts[0] = {};
      view.ShowKeys(true);
      Assert::IsTrue(count() > quiet + 300);
      view.ShowKeys(false);
      Assert::AreEqual(quiet, count());
    }

    TEST_METHOD(TheFirstVictoryHasAMomentOfItsOwn)
    {
      BattleView view(LoadTextures());
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story.power = Power::Full;
      state.story.Learn(Word::MadeBeds);
      state.contacts[0] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .position = {200.0F, 0.0F}, .hullFraction = 0.1F};
      const auto hasFace = [&](float _seconds)
      {
        view.Follow(state, {320, 180}, _seconds);
        return !SpritesOf(view.Build(state, {320, 180}), TextureId::CrewPortraits).empty();
      };
      Assert::IsTrue(hasFace(0.0F));
      state.contacts[0].state = ContactState::Destroyed;
      state.story.raiderCount = 1;
      Assert::IsFalse(hasFace(0.1F)); // Nobody speaks, and the picture goes to where it happened.
      Assert::IsFalse(hasFace(1.5F));
      Assert::IsTrue(view.WorldBelow({320, 180}).x > 60.0F);
      Assert::IsTrue(hasFace(1.5F));
      state.isDocked = true;
      Assert::IsTrue(hasFace(0.1F)); // Whoever goes in does not have to wait.
    }

    TEST_METHOD(EveryTextOfTheSalvageFitsOnTheScreen)
    {
      const GameTextures textures = LoadTextures();
      const Image& image = textures.images[static_cast<std::size_t>(TextureId::Interface)];
      const Alphabet alphabet = MeasureAlphabet(image, SMALL_GLYPHS, 2);
      constexpr std::int32_t WIDTH_PIXELS = 420; // Leaves the corners of the screen free.
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        const FindText& text = TextOf(static_cast<FindKind>(i));
        Assert::IsTrue(!text.name.empty() && TextWidth(alphabet, text.gain) <= WIDTH_PIXELS &&
                       TextWidth(alphabet, text.cost) <= WIDTH_PIXELS);
      }
    }

    TEST_METHOD(TheLockerShowsItselfForAMomentAndStaysWithTheKey)
    {
      const GameTextures textures = LoadTextures();
      BattleView view(textures);
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      const auto countAfter = [&](float _seconds)
      {
        view.Follow(state, {320, 180}, _seconds);
        return view.Build(state, {320, 180}).size();
      };
      static_cast<void>(countAfter(0.1F));
      const std::size_t without = countAfter(0.1F);
      state.locker = {{2, 0, 0}};
      Assert::IsTrue(countAfter(0.1F) > without);
      Assert::AreEqual(without, countAfter(5.0F));
      view.ShowLocker(true);
      Assert::IsTrue(countAfter(0.1F) > without);

      // Everything that it can say fits into it.
      const Alphabet alphabet = MeasureAlphabet(textures.images[0], SMALL_GLYPHS, 2);
      constexpr std::int32_t INNER_WIDTH = 130;
      Assert::AreEqual(std::string("255 coils, 1 servo, 255 lenses"), TextOf(Parts{{255, 1, 255}}));
      Assert::IsTrue(TextWidth(alphabet, TextOf(Parts{{99, 99, 99}})) <= INNER_WIDTH);
      Assert::IsTrue(TextOf(Parts{}).empty());

      state.piles.push_back({.position = {800.0F, 0.0F}, .parts = {{0, 1, 0}}});
      Assert::IsTrue(PartsPrompt(state).empty());
      state.ship.flight.position = {780.0F, 0.0F};
      Assert::IsTrue(PartsPrompt(state) == "Hold F: take it");
    }

    TEST_METHOD(BothAlphabetsHaveEveryLetterAndDigit)
    {
      const GameTextures textures = LoadTextures();
      const Image& image = textures.images[static_cast<std::size_t>(TextureId::Interface)];
      for (const GlyphRows& rows : {LARGE_GLYPHS, SMALL_GLYPHS})
      {
        const Alphabet alphabet = MeasureAlphabet(image, rows, 2);
        for (const char character : std::string_view("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:?!/-+()'%"))
        {
          const std::int32_t width = alphabet.widthPixels[static_cast<std::size_t>(character - ' ')];
          Assert::IsTrue(width > 0 && width < rows.ascii.width); // The last column of a cell stays empty.
        }
        Assert::IsTrue(TextWidth(alphabet, "i") < TextWidth(alphabet, "m"));
        Assert::AreEqual(2 * TextWidth(alphabet, "m") + 1, TextWidth(alphabet, "mm"));
        Assert::AreEqual(0, TextWidth(alphabet, ""));
      }
    }

    TEST_METHOD(AtTheDockTheShipSaysWhyItIsNotRepairedYet)
    {
      BattleSnapshot state;
      state.story = StoryAfterTheEvening();
      state.outcome = Outcome::Fighting;
      Assert::IsTrue(RepairText(state).empty()); // It is whole.
      state.ship.hull = 40.0F;
      Assert::IsTrue(RepairText(state) == TextOf(TextId::PromptRepairing));
      state.ship.sinceHurtSeconds = 100.0F;
      state.ship.sinceShotSeconds = REPAIR_QUIET_SECONDS - 3.5F;
      Assert::IsTrue(RepairText(state) == "Still in a fight: repairs in 4 s");
      state.ship.flight.position = {DOCK_RADIUS_UNITS + 1.0F, 0.0F};
      Assert::IsTrue(RepairText(state).empty());
    }

    TEST_METHOD(ThePromptFollowsWhatTheKeyWouldDo)
    {
      BattleSnapshot state;
      state.story = StoryAfterTheEvening();
      state.outcome = Outcome::Fighting;
      Assert::IsTrue(WorkPrompt(state).empty());
      state.ship.flight.position = FIND_PLACES[0];
      Assert::IsTrue(WorkPrompt(state).empty()); // Nobody has seen it yet.
      state.finds[0] = {.state = FindState::Floating, .position = FIND_PLACES[0]};
      Assert::IsTrue(WorkPrompt(state) == "Hold F: take it");
      Assert::IsTrue(FindToExplain(state) == std::optional{FindKind::Scanner});

      state.ship.flight.velocity.x = WORK_SPEED_UNITS_PER_SECOND;
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptStop));
      state.ship.flight.velocity = {};
      state.ship.sinceHurtSeconds = 0.1F;
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptRecover));
      state.ship.sinceHurtSeconds = 1.0F;
      state.workFraction = 0.5F;
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptWorking));
      state.workFraction = 0.0F;
      state.ship.flight.position.x += WORK_REACH_UNITS + 10.0F;
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptApproachFind));
      state.ship.flight.position = FIND_PLACES[0];

      state.ship.holdCount = HOLD_SIZE;
      Assert::IsTrue(WorkPrompt(state) == "The hold is full. G drops the last one");
      Assert::IsTrue(InteractionPrompt(state) == WorkPrompt(state));
      state.piles.push_back({.position = state.ship.flight.position, .parts = {{1, 0, 0}}});
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptTake)); // Parts use the locker, not the four spaces.
      state.piles.clear();
      Assert::IsTrue(QuestText(state) == "Bring them home");
      state.ship.holdCount = 1;
      Assert::IsTrue(QuestText(state) == "Take another, or bring them home");
      state.ship.flight.position = DOCK_PLACE;
      Assert::IsTrue(WorkPrompt(state) == "Hold F: unload");
      state.ship.flight.velocity.x = WORK_SPEED_UNITS_PER_SECOND;
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptStop));
      state.ship.flight.velocity = {};
      state.ship.holdCount = 0;
      Assert::IsTrue(WorkPrompt(state).empty());
      state.finds[0].state = FindState::Stored;
      Assert::IsTrue(WorkPrompt(state).empty() && InteractionPrompt(state) == "Hold F: go inside");
      Assert::IsTrue(QuestText(state) == "Search the wreck  5 left");
      state.finds[1] = {.state = FindState::Floating, .position = {300.0F, 300.0F}};
      Assert::IsTrue(QuestText(state) == "Fetch what you left behind  1");
      for (std::size_t i = 0; i < WRECK_FIND_COUNT; ++i)
      {
        state.finds[i].state = FindState::Stored;
      }
      state.finds[static_cast<std::size_t>(FindKind::HeatStore)] = {.state = FindState::Floating, .position = {300.0F, 300.0F}};
      Assert::IsTrue(QuestText(state) == "Fetch what you left behind  1"); // It can be lost, but was never in the wreck.
      state.outcome = Outcome::Lost;
      Assert::IsTrue(WorkPrompt(state).empty() && InteractionPrompt(state).empty());
    }

    TEST_METHOD(TheLaterStoryWorkExplainsWhyItCannotStart)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.story.trail = Trail::WarrenSeen;
      state.ship.flight.position = KEY_PLACE;
      state.ship.flight.velocity.x = WORK_SPEED_UNITS_PER_SECOND;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::PromptStop));
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptStop));
      state.ship.flight.velocity = {};
      state.workFraction = 0.5F;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::PromptWorking));
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptWorking));
      state.workFraction = 0.0F;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::TrailTakeKey));

      state.story.trail = Trail::ListRead;
      state.ship.flight.position = state.courier.position;
      state.ship.sinceHurtSeconds = 0.1F;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::PromptRecover));
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptRecover));
      state.ship.sinceHurtSeconds = 1.0F;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::CourierLookInside));
      state.story.trail = Trail::LetterFound;
      state.workFraction = 0.5F;
      Assert::IsTrue(EveningOutside(state, {.advice = {}, .hasReadLetter = true}).action == TextOf(TextId::PromptWorking));
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptWorking));

      state.story.trail = Trail::CourierSent;
      state.story.secondShip.isLookedAt = true;
      state.courier.state = CourierState::Nowhere;
      state.ship.flight.position = {ICE_PLACE.x - ICE_REACH_UNITS + 5.0F, ICE_PLACE.y};
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::PromptWorking));
      Assert::IsTrue(InteractionPrompt(state) == TextOf(TextId::PromptWorking));
      state.workFraction = 0.0F;
      Assert::IsTrue(EveningOutside(state, {}).action == TextOf(TextId::RepairCutIce));
    }

    TEST_METHOD(TheFindPanelUsesTheReachableFindAndTheShipsActualShieldCapacity)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      state.ship.flight.position = FIND_PLACES[0];
      state.finds[0] = {.state = FindState::Floating, .position = FIND_PLACES[0]};
      state.finds[1] = {.state = FindState::Floating, .position = {FIND_PLACES[0].x + 25.0F, FIND_PLACES[0].y}};
      Assert::IsTrue(FindToExplain(state) == std::optional{FindKind::Scanner});
      state.story = {}; // The nearest find is still in the closed wreck.
      Assert::IsTrue(FindToExplain(state) == std::optional<FindKind>{});
      state.story = StoryAfterTheEvening();
      state.ship.sector.x = 1;
      Assert::IsTrue(FindToExplain(state) == std::optional<FindKind>{});
      state.ship.sector = state.region;
      state.ship.flight.position = DOCK_PLACE;
      state.finds[1].position = DOCK_PLACE;
      Assert::IsTrue(FindToExplain(state) == std::optional<FindKind>{}); // F goes inside first.

      Assert::AreEqual(std::string("Focused scanner (Nose)"), FindPanelTitle(FindKind::Scanner));
      Assert::AreEqual(std::string("Max shield: 40 to 30 (75%)"), PickupShieldPrice(state.ship));
      state.ship.fitted.Add(FindKind::DeepShield);
      state.ship.holdCount = 1;
      state.ship.shield = 7.0F; // Damage makes no difference to the capacity preview.
      Assert::AreEqual(std::string("Max shield: 60 to 40 (50%)"), PickupShieldPrice(state.ship));
      state.ship.holdCount = HOLD_SIZE - 1;
      Assert::AreEqual(std::string("Max shield: 20 to 0 (0%)"), PickupShieldPrice(state.ship));
      state.ship.holdCount = HOLD_SIZE;
      Assert::IsTrue(PickupShieldPrice(state.ship) == TextOf(TextId::PromptHoldFull));
      state.ship = {};
      state.ship.kind = OwnShip::RamWithCallSign;
      Assert::IsTrue(PickupShieldPrice(state.ship) == TextOf(TextId::HoldCostNoShield));
    }

    TEST_METHOD(AWarningLeavesTheCurrentActionAndThePriceReadable)
    {
      const GameTextures textures = LoadTextures();
      BattleView view(textures);
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = FIND_PLACES[0];
      state.finds[0] = {.state = FindState::Floating, .position = FIND_PLACES[0]};
      state.contacts[0] = {.kind = RaiderKind::Lurker,
                           .state = ContactState::Seen,
                           .position = {state.ship.flight.position.x + 60.0F, state.ship.flight.position.y},
                           .castFraction = 0.5F,
                           .noticeFraction = 1.0F};
      state.workFraction = 0.5F;
      const auto hasLarge = [&](std::span<const Sprite> _frame, std::string_view _text, Tint _tint)
      { return HasText(textures, _frame, _text, _tint, true); };
      view.Follow(state, {320, 180}, 0.0F);
      const auto working = view.Build(state, {});
      Assert::IsTrue(hasLarge(working, TextOf(TextId::PromptWorking), TEXT_COLOR));
      Assert::IsTrue(hasLarge(working, PickupShieldPrice(state.ship), SHIELD_COLOR));
      Assert::IsTrue(hasLarge(working, "Suri: The other one", WARM_COLOR));
      Assert::IsFalse(hasLarge(working, TextOf(TextId::AdviceSelect), TEXT_COLOR));
      Assert::IsFalse(HasSmallText(textures, working, TextOf(FindKind::Scanner).gain, HULL_COLOR));

      state.workFraction = 0.0F;
      view.Follow(state, {320, 180}, 0.1F);
      const auto fighting = view.Build(state, {});
      Assert::IsTrue(hasLarge(fighting, PickupShieldPrice(state.ship), SHIELD_COLOR));
      Assert::IsTrue(hasLarge(fighting, TextOf(TextId::AdviceSelect), TEXT_COLOR));
      Assert::IsFalse(hasLarge(fighting, TextOf(TextId::PromptTake), TEXT_COLOR));

      const auto hovering = view.Build(state, {260, 334});
      Assert::IsTrue(hasLarge(hovering, PickupShieldPrice(state.ship), SHIELD_COLOR));
      Assert::IsTrue(hasLarge(hovering, "Attack off - Select a Raider", WARM_COLOR));
      Assert::IsTrue(hasLarge(hovering, "Suri: The other one", WARM_COLOR));

      state.contacts[0] = {};
      view.Follow(state, {320, 180}, 2.0F);
      const auto quiet = view.Build(state, {});
      Assert::IsTrue(hasLarge(quiet, TextOf(TextId::PromptTake), TEXT_COLOR));
      Assert::IsTrue(HasSmallText(textures, quiet, TextOf(FindKind::Scanner).gain, HULL_COLOR));
    }

    TEST_METHOD(TheFirstTripExplainsOnlyTheVisibleAbilities)
    {
      const GameTextures textures = LoadTextures();
      BattleView view(textures);
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.story = StoryAfterTheEvening();
      const XMINT2 cannon{260, 270};
      view.Follow(state, cannon, 0.0F);
      Assert::IsFalse(HasText(textures, view.Build(state, cannon), "Attack off - Select a Raider", WARM_COLOR, true));

      state.contacts[0] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .position = {50.0F, 0.0F}};
      view.Follow(state, cannon, 0.0F);
      Assert::IsTrue(HasText(textures, view.Build(state, cannon), "Attack off - Select a Raider", WARM_COLOR, true));
    }

    TEST_METHOD(TheHoldShowsFourSlotsAndTheLastFindToDrop)
    {
      BattleView view(LoadTextures());
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {250.0F, 0.0F};
      state.ship.holdCount = 2;
      state.finds[0] = {.state = FindState::Carried, .holdOrder = 2};
      state.finds[1] = {.state = FindState::Carried, .holdOrder = 1};
      view.Follow(state, {320, 180}, 0.0F);
      const std::span<const Sprite> frame = view.Build(state, {});
      const auto icons = SpritesOf(frame, TextureId::MvpUi);
      const auto iconFor = [&](FindKind _kind)
      {
        const SpriteRect& icon = FIND_ICONS[static_cast<std::size_t>(_kind)];
        return std::ranges::find_if(icons, [&](const Sprite& _sprite) { return _sprite.source.x == icon.x && _sprite.source.y == icon.y; });
      };
      const auto first = iconFor(FindKind::Plate);
      const auto last = iconFor(FindKind::Scanner);
      Assert::IsTrue(first != icons.end() && last != icons.end());
      Assert::IsTrue(first->x < last->x); // The last one is on the right, with a different frame.
      Assert::AreEqual(std::ptrdiff_t{4},
                       std::ranges::count_if(frame, [&](const Sprite& _sprite)
                                             { return _sprite.width == 18 && _sprite.height == 18 && _sprite.y == first->y - 1; }));
      Assert::IsTrue(std::ranges::any_of(frame,
                                         [&](const Sprite& _sprite)
                                         {
                                           return _sprite.x == last->x - 1 && _sprite.y == last->y - 1 && _sprite.width == 18 &&
                                                  _sprite.height == 18 && SameTint(_sprite.tint, QUEST_COLOR);
                                         }));
    }

    TEST_METHOD(ThePodIsDrawnInsteadOfTheShipAndFlashesWhenItJumps)
    {
      BattleView view(LoadTextures());
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      const auto countWhole = [&]
      {
        view.Follow(state, {320, 180}, 0.1F);
        return std::ranges::count_if(view.Build(state, {}), [](const Sprite& _sprite) { return _sprite.width == SCREEN_WIDTH; });
      };
      const auto before = countWhole();
      Assert::IsTrue(!IsLedByTheHand(state) && SpritesOf(view.Build(state, {}), TextureId::EscapePod).empty());

      state.ship.isPod = true;
      state.ship.jumpSeconds = 2.0F;
      Assert::AreEqual(before, countWhole());
      const std::span<const Sprite> frame = view.Build(state, {});
      Assert::AreEqual(std::size_t{1}, SpritesOf(frame, TextureId::EscapePod).size());
      Assert::IsTrue(SpritesOf(frame, TextureId::Wren).empty());
      Assert::IsTrue(IsLedByTheHand(state) && !EveningGoalOf(state).has_value());
      Assert::IsTrue(EveningOutside(state, {}).line == TextOf(TextId::EveningPod));
      state.finds[0] = {.state = FindState::Floating, .position = {710.0F, -700.0F}};
      Assert::IsTrue(EveningOutside(state, {}).line == TextOf(TextId::EveningPodLeftThings));

      state.ship = {};
      Assert::AreEqual(before + 1, countWhole());
      for (int i = 0; i < 6; ++i)
      {
        static_cast<void>(countWhole());
      }
      Assert::AreEqual(before, countWhole());
    }

    TEST_METHOD(TheTargetKeepsItsDetailsForWhoLooksCloser)
    {
      const GameTextures textures = LoadTextures();
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      state.contacts[0] = {
        .kind = RaiderKind::Ram, .state = ContactState::Seen, .level = 3, .position = {800.0F, -700.0F}, .hullFraction = 0.5F};
      state.contacts[0].isUnderstood = true;
      state.contacts[0].odds = Odds::Good;
      BattleView view(textures);
      Selection selection;
      selection.Step(state, {.wantsNext = true});
      const auto build = [&]
      {
        view.SetHelm(false, false, selection);
        view.Follow(state, {320, 180}, 0.0F);
        return view.Build(state, {});
      };
      const auto blocks = [&]
      {
        // The odds: five places, and four of them are lit.
        return std::ranges::count_if(build(), [](const Sprite& _sprite)
                                     { return _sprite.width == 5 && _sprite.height == 5 && SameTint(_sprite.tint, HULL_COLOR); });
      };
      Assert::IsTrue(blocks() == 4);
      Assert::IsTrue(HasSmallText(textures, build(), TextOf(TextId::TargetLook), TEXT_COLOR));
      Assert::IsFalse(HasSmallText(textures, build(), TextOf(RaiderKind::Ram).weakness, TEXT_COLOR));
      selection.Step(state, {.wantsCloserLook = true});
      Assert::IsTrue(blocks() == 4);
      Assert::IsTrue(HasSmallText(textures, build(), TextOf(RaiderKind::Ram).weakness, TEXT_COLOR));
      Assert::IsTrue(HasSmallText(textures, build(), TextOf(TextId::OddsGood), HULL_COLOR)); // The word as well, not the color alone.
    }

    TEST_METHOD(TheBarsComeToTheShipInDangerAndGoBackToTheCorner)
    {
      const GameTextures textures = LoadTextures();
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      state.ship.sinceHurtSeconds = 100.0F;
      BattleView view(textures);
      const auto isInCorner = [&](float _seconds)
      {
        view.Follow(state, {320, 180}, _seconds);
        const auto frame = view.Build(state, {});
        const auto hull = std::ranges::find_if(frame, [](const Sprite& _sprite)
                                               { return _sprite.height == 3 && _sprite.width > 20 && SameTint(_sprite.tint, HULL_COLOR); });
        Assert::IsTrue(hull != frame.end());
        const bool hasWord = HasSmallText(textures, frame, TextOf(TextId::VitalsHullName), TEXT_COLOR);
        Assert::AreEqual(hull->x < 100, hasWord); // Words where there is room for them, and never the bars twice.
        return hasWord;
      };
      Assert::IsTrue(isInCorner(0.1F));
      state.ship.sinceHurtSeconds = 0.0F;
      Assert::IsFalse(isInCorner(0.1F)); // At once.
      state.ship.sinceHurtSeconds = 100.0F;
      Assert::IsFalse(isInCorner(1.0F)); // Not to and fro.
      Assert::IsTrue(isInCorner(3.0F));
    }

    TEST_METHOD(TheCameraGetsUnderWayAndStopsSoftly)
    {
      // The commander turns round on the spot, so the camera has to look the other way.
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      BattleView view(LoadTextures());
      const auto shipX = [&]
      {
        view.Follow(state, {320, 180}, 1.0F / 60.0F);
        return SpritesOf(view.Build(state, {}), TextureId::Wren).front().x;
      };
      for (int i = 0; i < 180; ++i)
      {
        static_cast<void>(shipX());
      }
      const std::int32_t start = shipX();
      Assert::AreEqual(start, shipX()); // It is at rest.
      state.ship.flight.headingRadians = XM_PI;
      std::int32_t place = start;
      std::int32_t step = 0;
      for (int i = 0; i < 180; ++i)
      {
        const std::int32_t next = shipX();
        Assert::IsTrue(next >= place && std::abs(next - place - step) <= 2); // Never back, and no jerk.
        step = next - place;
        place = next;
      }
      Assert::IsTrue(place > start + 50 && step == 0);
    }

    TEST_METHOD(AHitShakesThePictureALittleAndNotWithLessMotion)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      for (const bool isLess : {false, true})
      {
        BattleView view(LoadTextures());
        view.SetLessMotion(isLess);
        state.ship.sinceHurtSeconds = 10.0F;
        view.Follow(state, {320, 180}, 0.0F);
        const Sprite still = SpritesOf(view.Build(state, {}), TextureId::Wren).front();
        std::int32_t furthest = 0;
        for (int i = 0; i < 20; ++i)
        {
          state.ship.sinceHurtSeconds = static_cast<float>(i) / 60.0F;
          view.Follow(state, {320, 180}, 0.0F);
          const Sprite ship = SpritesOf(view.Build(state, {}), TextureId::Wren).front();
          furthest = std::max({furthest, std::abs(ship.x - still.x), std::abs(ship.y - still.y)});
        }
        Assert::AreEqual(isLess ? 0 : 2, furthest);
      }
    }

    TEST_METHOD(LessMotionLeavesEveryWarningOnTheScreen)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      state.ship.sinceHurtSeconds = 0.05F;
      state.contacts[0] = {.kind = RaiderKind::Ram,
                           .state = ContactState::Seen,
                           .level = 3,
                           .position = {790.0F, -700.0F},
                           .hullFraction = 0.5F,
                           .castFraction = 0.5F,
                           .isSeeingYou = true,
                           .noticeFraction = 0.5F};
      // Glyphs are the only sprites of the interface that are taken from its picture, apart from arrows and icons, which count as well.
      const auto said = [&](bool _isLess)
      {
        BattleView view(LoadTextures());
        view.SetLessMotion(_isLess);
        view.Follow(state, {320, 180}, 0.0F);
        auto signs = SpritesOf(view.Build(state, {}), TextureId::Interface);
        std::erase_if(signs, [](const Sprite& _sprite) { return _sprite.source.x == WHITE.x && _sprite.source.y == WHITE.y; });
        return signs.size();
      };
      Assert::IsTrue(said(false) > 20);
      Assert::AreEqual(said(false), said(true));
    }

    TEST_METHOD(ARaiderShowsOnItsHullHowFarItsAttackIs)
    {
      const GameTextures textures = LoadTextures();
      for (const RaiderKind kind : {RaiderKind::Ram, RaiderKind::Lurker})
      {
        BattleSnapshot state;
        state.outcome = Outcome::Fighting;
        state.ship.flight.position = {600.0F, 0.0F};
        state.contacts[0] = {.kind = kind, .state = ContactState::Seen, .position = {690.0F, 0.0F}, .hullFraction = 1.0F};
        BattleView view(textures);
        const auto litCount = [&](float _fraction)
        {
          state.contacts[0].castFraction = _fraction;
          view.Follow(state, {320, 180}, 0.0F);
          return std::ranges::count_if(
            view.Build(state, {}), [](const Sprite& _sprite)
            { return _sprite.width == 2 && _sprite.height == 1 && _sprite.source.width == 1 && SameTint(_sprite.tint, HOT_COLOR); });
        };
        const auto none = litCount(0.0F);
        const auto early = litCount(0.2F);
        const auto late = litCount(0.9F);
        Assert::IsTrue(none < early && early < late);
      }
    }

    TEST_METHOD(AFindFliesFromTheShipIntoTheHold)
    {
      const GameTextures textures = LoadTextures();
      for (const bool hasLessMotion : {false, true})
      {
        BattleSnapshot state;
        state.outcome = Outcome::Fighting;
        EndTheLeading(state);
        state.ship.flight.position = {700.0F, -700.0F};
        BattleView view(textures);
        view.SetLessMotion(hasLessMotion);
        view.Follow(state, {320, 180}, 0.1F);
        state.finds[0] = {.state = FindState::Carried, .holdOrder = 1};
        state.ship.holdCount = 1;
        const auto leftOfIcon = [&](float _seconds)
        {
          view.Follow(state, {320, 180}, _seconds);
          const auto frame = view.Build(state, {});
          const auto icon = std::ranges::find_if(frame,
                                                 [](const Sprite& _sprite)
                                                 {
                                                   return _sprite.textureIndex == static_cast<std::uint32_t>(TextureId::MvpUi) &&
                                                          _sprite.source.x == FIND_ICONS[0].x && _sprite.source.y == FIND_ICONS[0].y;
                                                 });
          Assert::IsTrue(icon != frame.end());
          return icon->x;
        };
        const std::int32_t first = leftOfIcon(0.0F);
        const std::int32_t later = leftOfIcon(0.2F);
        const std::int32_t last = leftOfIcon(0.4F);
        Assert::IsTrue(hasLessMotion ? first == last : first > later && later > last);
        Assert::IsTrue(last < 40);
      }
    }

    TEST_METHOD(TheWarrenHidesMostOfTheStars)
    {
      const GameTextures textures = LoadTextures();
      const auto starCount = [&](const DirectX::XMFLOAT2& _place)
      {
        BattleSnapshot state;
        state.outcome = Outcome::Fighting;
        state.ship.flight.position = _place;
        BattleView view(textures);
        view.Follow(state, {320, 180}, 0.0F);
        constexpr Tint FAR_STAR{48, 54, 78, 255};
        return std::ranges::count_if(view.Build(state, {}), [&](const Sprite& _sprite) { return SameTint(_sprite.tint, FAR_STAR); });
      };
      const auto outside = starCount({1500.0F, 1500.0F});
      const auto inside = starCount(WARREN_PLACE);
      Assert::IsTrue(inside > 0 && inside * 4 < outside);
    }

    TEST_METHOD(TheSkillThatGrewLastIsMarked)
    {
      const GameTextures textures = LoadTextures();
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      BattleView view(textures);
      view.ShowSkills(true);
      const auto markCount = [&]
      {
        view.Follow(state, {320, 180}, 0.1F);
        return std::ranges::count_if(view.Build(state, {}), [](const Sprite& _sprite)
                                     { return _sprite.x == 8 && _sprite.width == 2 && SameTint(_sprite.tint, QUEST_COLOR); });
      };
      Assert::AreEqual(std::ptrdiff_t{0}, markCount());
      ++state.ship.progress.skills[2].points;
      Assert::AreEqual(std::ptrdiff_t{1}, markCount());
    }

    TEST_METHOD(TheOwnShipFliesApartWhenItIsLost)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.scenario = Scenario::FightOnly;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      state.outcome = Outcome::Lost;
      view.Follow(state, {320, 180}, 0.1F);
      const std::size_t atFirst = view.Build(state, {}).size();
      for (int i = 0; i < 40; ++i)
      {
        view.Follow(state, {320, 180}, 0.1F);
      }
      Assert::IsTrue(atFirst > view.Build(state, {}).size() + 20); // Once, and then it is over.
    }

    TEST_METHOD(TheShieldLightsUpOnTheSideOfTheHit)
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      EndTheLeading(state);
      state.ship.flight.position = {700.0F, -700.0F};
      state.ship.shield = 20.0F;
      state.ship.sinceHurtSeconds = 0.05F;
      BattleView view(LoadTextures());
      for (const float side : {-1.0F, 1.0F})
      {
        // On the screen this is straight to the left and straight to the right.
        state.bursts.assign(1, {.position = {700.0F + side * 10.0F, -700.0F - side * 10.0F}, .radiusUnits = 9.0F, .ageSeconds = 0.05F});
        view.Follow(state, {320, 180}, 0.0F);
        const Sprite ship = SpritesOf(view.Build(state, {}), TextureId::Wren).front();
        const std::int32_t middle = ship.x + ship.width / 2;
        const std::int32_t signsBelow = ship.y + ship.height / 2 + 28; // There are the bars of the ship, in the same color.
        std::size_t count = 0;
        for (const Sprite& sprite : SpritesOf(view.Build(state, {}), TextureId::Interface))
        {
          if (SameTint(sprite.tint, SHIELD_COLOR) && sprite.width == 1 && sprite.height == 1 && sprite.y < signsBelow &&
              std::abs(sprite.x - middle) < 60)
          {
            Assert::IsTrue(static_cast<float>(sprite.x - middle) * side > 0.0F);
            ++count;
          }
        }
        Assert::IsTrue(count > 8);
      }
    }

    TEST_METHOD(AnExplosionGivesLightUntilItIsOver)
    {
      BattleSnapshot state;
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      static_cast<void>(view.Build(state, {}));
      Assert::AreEqual(std::size_t{0}, view.Lights().size());

      state.bursts.push_back({.position = {}, .radiusUnits = 20.0F, .ageSeconds = 0.0F});
      static_cast<void>(view.Build(state, {}));
      Assert::AreEqual(std::size_t{1}, view.Lights().size());
      const float atFirst = view.Lights()[0].strength;
      Assert::AreEqual(320.0F, view.Lights()[0].position.x, 1.0F);

      state.bursts[0].ageSeconds = 0.4F;
      static_cast<void>(view.Build(state, {}));
      Assert::IsTrue(view.Lights()[0].strength < atFirst);

      state.bursts[0] = {.position = {5000.0F, 0.0F}, .radiusUnits = 20.0F, .ageSeconds = 0.0F};
      static_cast<void>(view.Build(state, {}));
      Assert::AreEqual(std::size_t{0}, view.Lights().size()); // Too far away to matter.
    }

    TEST_METHOD(TheMousePointsAtTheWorldBelowIt)
    {
      // The camera stands on the ship, so the middle of the screen is where the ship is.
      BattleSnapshot state;
      state.ship.flight.position = {120.0F, -40.0F};
      BattleView view(LoadTextures());
      view.Follow(state, {320, 180}, 0.0F);
      const XMFLOAT2 middle = view.WorldBelow({320, 180});
      Assert::AreEqual(120.0F, middle.x, 1.0F);
      Assert::AreEqual(-40.0F, middle.y, 1.0F);
      // Straight to the right on the screen is +X and -Y in the world.
      const XMFLOAT2 right = view.WorldBelow({420, 180});
      Assert::AreEqual(50.0F, right.x - middle.x, 0.01F);
      Assert::AreEqual(-50.0F, right.y - middle.y, 0.01F);
    }
  };

} // namespace GameAppTests
