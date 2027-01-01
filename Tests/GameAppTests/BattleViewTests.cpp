#include "pch.h"

#include "BattleView.h"
#include "FrameCapture.h"
#include "GameTextures.h"
#include "PartsTexts.h"
#include "SalvageTexts.h"
#include "StoryTexts.h"
#include "TestTextures.h"

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

TEST_CLASS(BattleViewTests)
{
public:
  TEST_METHOD(TheViewDrawsAFullPicture)
  {
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    const Game::GameTextures textures = LoadTextures();
    Neuron::SpriteRenderer sprites(graphics, textures.images, textures.palette);
    Game::BattleSnapshot state;
    state.contacts[0] = {.kind = Game::RaiderKind::Ram,
                         .state = Game::ContactState::Seen,
                         .position = {80.0F, -60.0F},
                         .headingRadians = 2.0F,
                         .hullFraction = 0.5F,
                         .isThrusting = true,
                         .isOpen = true,
                         .sinceHitSeconds = 1.0F};
    state.marks.push_back(
      {.from = {80.0F, -60.0F}, .headingRadians = 2.0F, .lengthUnits = 200.0F, .halfWidthUnits = 14.0F, .progress = 0.5F});
    Game::BattleView view(textures);
    view.Follow(state, {320, 180}, 0.0F);
    const std::vector<std::uint32_t> pixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, view.Build(state, {}));

    // Planet, rocks, ship and text together use far more colors than a frame in which one of them is missing its texture.
    const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
    Assert::IsTrue(colors.size() > 60);
    // The Wren sits in the middle of the screen, so that is not empty space.
    Assert::AreNotEqual(pixels[2 * Neuron::SCENE_WIDTH_PIXELS + 400],
                        pixels[Neuron::SCENE_HEIGHT_PIXELS / 2 * Neuron::SCENE_WIDTH_PIXELS + Neuron::SCENE_WIDTH_PIXELS / 2]);
  }

  TEST_METHOD(ThePictureIsTheSameOnBothSidesOfTheEdgeOfASector)
  {
    // One place has two names, one in each sector. The ship, the stars and the grid must not jump when the other name begins.
    const Game::GameTextures textures = LoadTextures();
    const auto draw = [&](const Game::Sector& _sector, const DirectX::XMFLOAT2& _place)
    {
      Game::BattleSnapshot state;
      state.outcome = Game::Outcome::Fighting;
      state.region = {3, 40};
      state.ship.sector = _sector;
      state.ship.flight.position = _place;
      Game::BattleView view(textures);
      view.Follow(state, {320, 180}, 0.0F);
      const std::span<const Neuron::Sprite> sprites = view.Build(state, {});
      return std::vector<Neuron::Sprite>(sprites.begin(), sprites.end());
    };
    const auto compare =
      [&](const Game::Sector& _a, const DirectX::XMFLOAT2& _placeA, const Game::Sector& _b, const DirectX::XMFLOAT2& _placeB)
    {
      const std::vector<Neuron::Sprite> a = draw(_a, _placeA);
      const std::vector<Neuron::Sprite> b = draw(_b, _placeB);
      Assert::AreEqual(a.size(), b.size());
      for (std::size_t i = 0; i < a.size(); ++i)
      {
        Assert::IsTrue(a[i].x == b[i].x && a[i].y == b[i].y);
      }
    };
    constexpr float EDGE_UNITS = Game::SECTOR_UNITS / 2.0F;
    compare({-5, 2}, {EDGE_UNITS, 100.0F}, {-4, 2}, {-EDGE_UNITS, 100.0F});
    compare({9, -1}, {70.0F, EDGE_UNITS}, {9, 0}, {70.0F, -EDGE_UNITS});
  }

  TEST_METHOD(EveryMaterialOfASurfaceTextureIsInThePalette)
  {
    const Game::GameTextures textures = LoadTextures();
    for (std::size_t i = 0; i < Game::TEXTURE_COUNT; ++i)
    {
      if (!Game::DescribeTexture(static_cast<Game::TextureId>(i)).isSurface)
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

  TEST_METHOD(TheArtPreviewUsesTheRightTypeAndSliceOfEveryTexture)
  {
    const Game::GameTextures textures = LoadTextures();
    Assert::AreEqual(Game::TEXTURE_COUNT, textures.images.size());
    Assert::AreEqual(5U, textures.palette.widthPixels);
    Game::BattleView view(textures);
    for (std::size_t i = 0; i < Game::TEXTURE_COUNT; ++i)
    {
      const auto texture = static_cast<Game::TextureId>(i);
      const Game::TextureDescription& description = Game::DescribeTexture(texture);
      Assert::AreEqual(description.sliceCount, textures.images[i].sliceCount);
      for (const std::uint32_t slice : {0U, description.sliceCount - 1})
      {
        const auto frame = view.BuildArtPreview(texture, slice, true);
        // The planet and interface also appear in the background or text, so check the full asset rectangle.
        const auto width = static_cast<std::int32_t>(textures.images[i].widthPixels);
        const auto height = static_cast<std::int32_t>(textures.images[i].heightPixels);
        const auto expectedX = static_cast<std::int32_t>(Neuron::SCENE_WIDTH_PIXELS) / 2 - width / 2;
        const auto expectedY = static_cast<std::int32_t>(Neuron::SCENE_HEIGHT_PIXELS) / 2 - height / 2;
        const auto found = std::ranges::find_if(frame,
                                                [&](const Neuron::Sprite& _sprite)
                                                {
                                                  return _sprite.textureIndex == i && _sprite.slice == slice && _sprite.x == expectedX &&
                                                         _sprite.y == expectedY && _sprite.source.width == width &&
                                                         _sprite.source.height == height;
                                                });
        Assert::IsTrue(found != frame.end());
        Assert::AreEqual(description.isSurface ? 1U : 0U, found->isSurface);
        Assert::AreEqual(description.isSurface, !view.Lights().empty());
      }
    }
  }

  TEST_METHOD(TheMvpArtLineupAndAllNewTexturesRender)
  {
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    const Game::GameTextures textures = LoadTextures();
    Neuron::SpriteRenderer sprites(graphics, textures.images, textures.palette);
    Game::BattleView view(textures);
    const auto lineup = view.BuildArtLineup(true);
    const auto pixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, lineup, view.Lights());
    const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
    Assert::IsTrue(colors.size() > 60);
    const auto unlitLineup = view.BuildArtLineup(false);
    const auto unlitPixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, unlitLineup, view.Lights());
    Assert::IsTrue(pixels != unlitPixels);

    // The preview has stars, a planet and text. Remove its asset to prove that the loaded texture itself is drawn.
    for (std::size_t i = static_cast<std::size_t>(Game::TextureId::Freighter); i < Game::TEXTURE_COUNT; ++i)
    {
      const auto texture = static_cast<Game::TextureId>(i);
      const auto preview = view.BuildArtPreview(texture, 0, true);
      const auto assetPixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, preview, view.Lights());
      std::vector<Neuron::Sprite> background(preview.begin(), preview.end());
      std::erase_if(background, [i](const Neuron::Sprite& _sprite) { return _sprite.textureIndex == i; });
      const auto backgroundPixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, background, view.Lights());
      Assert::IsTrue(assetPixels != backgroundPixels);
    }
  }

  TEST_METHOD(ADestroyedOrUnknownRaiderIsNotDrawn)
  {
    Game::BattleSnapshot state;
    Game::BattleView view(LoadTextures());
    view.Follow(state, {320, 180}, 0.0F);
    const std::size_t emptyCount = view.Build(state, {}).size();
    state.contacts[1] = {.kind = Game::RaiderKind::Lurker,
                         .state = Game::ContactState::Seen,
                         .position = {40.0F, 40.0F},
                         .headingRadians = 0.0F,
                         .hullFraction = 1.0F,
                         .isThrusting = false,
                         .isOpen = false,
                         .sinceHitSeconds = 1.0F};
    Assert::IsTrue(view.Build(state, {}).size() > emptyCount);
    state.contacts[1].state = Game::ContactState::Unknown;
    Assert::AreEqual(emptyCount, view.Build(state, {}).size());
  }

  TEST_METHOD(TheActionBarIsThereAndThePictureMovesTowardsTheTarget)
  {
    Game::BattleSnapshot state;
    state.outcome = Game::Outcome::Fighting;
    state.contacts[1].kind = Game::RaiderKind::Lurker;
    state.contacts[1].state = Game::ContactState::Seen;
    state.contacts[1].position = {60.0F, 0.0F};
    Game::BattleView view(LoadTextures());
    const auto isIcon = [](const Neuron::Sprite& _sprite)
    { return _sprite.textureIndex == 0 && _sprite.source.y == Game::ABILITY_FIRST.y && _sprite.source.x >= Game::ABILITY_FIRST.x; };
    view.Follow(state, {320, 180}, 0.0F);
    const std::span<const Neuron::Sprite> idle = view.Build(state, {});
    const std::size_t idleCount = idle.size();
    Assert::IsTrue(std::ranges::count_if(idle, isIcon) == static_cast<std::ptrdiff_t>(Game::ABILITY_COUNT));

    // The mouse is in the corner of the screen, and the picture still moves towards the target and shows what it prepares.
    Game::Selection selection;
    selection.Step(state, {.wantsNearest = true});
    view.SetHelm(true, false, selection);
    state.contacts[1].castFraction = 0.5F;
    view.Follow(state, {0, 0}, 10.0F);
    Assert::IsTrue(view.WorldBelow({320, 180}).x > 20.0F);
    Assert::IsTrue(view.Build(state, {}).size() > idleCount);
  }

  TEST_METHOD(TheScreenOfTheCrewCoversThePictureAndEveryTextFits)
  {
    Game::BattleSnapshot state;
    state.outcome = Game::Outcome::Fighting;
    state.ship.progress.level = 4;
    state.ship.progress.skills.fill({.points = 25});
    Game::BattleView view(LoadTextures());
    view.Follow(state, {320, 180}, 0.0F);
    const std::size_t usualCount = view.Build(state, {320, 180}).size(); // In the corner a part of the pointer is outside.
    view.ShowSkills(true);
    const std::span<const Neuron::Sprite> frame = view.Build(state, {320, 180});
    Assert::IsTrue(frame.size() > usualCount);
    for (const Neuron::Sprite& sprite : frame.subspan(usualCount))
    {
      Assert::IsTrue(sprite.x >= 0 && sprite.x + sprite.width <= static_cast<std::int32_t>(Neuron::SCENE_WIDTH_PIXELS));
    }
  }

  TEST_METHOD(EveryTextOfTheSalvageFitsOnTheScreen)
  {
    const Game::GameTextures textures = LoadTextures();
    const Neuron::Image& image = textures.images[static_cast<std::size_t>(Game::TextureId::Interface)];
    const Game::Alphabet alphabet = Game::MeasureAlphabet(image, Game::SMALL_GLYPH_FIRST, 2);
    constexpr std::int32_t WIDTH_PIXELS = 420; // Leaves the corners of the screen free.
    for (std::size_t i = 0; i < Game::FIND_COUNT; ++i)
    {
      const Game::FindText& text = Game::TextOf(static_cast<Game::FindKind>(i));
      Assert::IsTrue(!text.name.empty() && Game::TextWidth(alphabet, text.gain) <= WIDTH_PIXELS &&
                     Game::TextWidth(alphabet, text.cost) <= WIDTH_PIXELS);
    }
  }

  TEST_METHOD(TheLockerShowsItselfForAMomentAndStaysWithTheKey)
  {
    const Game::GameTextures textures = LoadTextures();
    Game::BattleView view(textures);
    Game::BattleSnapshot state;
    state.outcome = Game::Outcome::Fighting;
    state.story.power = Game::Power::Full;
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
    const Game::Alphabet alphabet = Game::MeasureAlphabet(textures.images[0], Game::SMALL_GLYPH_FIRST, 2);
    constexpr std::int32_t INNER_WIDTH = 130;
    Assert::AreEqual(std::string("255 coils, 1 servo, 255 lenses"), Game::TextOf(Game::Parts{{255, 1, 255}}));
    Assert::IsTrue(Game::TextWidth(alphabet, Game::TextOf(Game::Parts{{99, 99, 99}})) <= INNER_WIDTH);
    Assert::IsTrue(Game::TextOf(Game::Parts{}).empty());

    state.piles.push_back({.position = {800.0F, 0.0F}, .parts = {{0, 1, 0}}});
    Assert::IsTrue(Game::PartsPrompt(state).empty());
    state.ship.flight.position = {780.0F, 0.0F};
    Assert::IsTrue(Game::PartsPrompt(state) == "Hold F: take it");
  }

  TEST_METHOD(BothAlphabetsHaveEveryLetterAndDigit)
  {
    const Game::GameTextures textures = LoadTextures();
    const Neuron::Image& image = textures.images[static_cast<std::size_t>(Game::TextureId::Interface)];
    for (const Neuron::SpriteRect& first : {Game::LARGE_GLYPH_FIRST, Game::SMALL_GLYPH_FIRST})
    {
      const Game::Alphabet alphabet = Game::MeasureAlphabet(image, first, 2);
      for (const char character : std::string_view("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:?!/-+()'%"))
      {
        const std::int32_t width = alphabet.widthPixels[static_cast<std::size_t>(character - ' ')];
        Assert::IsTrue(width > 0 && width < first.width); // The last column of a cell stays empty.
      }
      Assert::IsTrue(Game::TextWidth(alphabet, "i") < Game::TextWidth(alphabet, "m"));
      Assert::AreEqual(2 * Game::TextWidth(alphabet, "m") + 1, Game::TextWidth(alphabet, "mm"));
      Assert::AreEqual(0, Game::TextWidth(alphabet, ""));
    }
  }

  TEST_METHOD(ThePromptFollowsWhatTheKeyWouldDo)
  {
    Game::BattleSnapshot state;
    state.outcome = Game::Outcome::Fighting;
    Assert::IsTrue(Game::WorkPrompt(state).empty());
    state.ship.flight.position = Game::FIND_PLACES[0];
    Assert::IsTrue(Game::WorkPrompt(state).empty()); // Nobody has seen it yet.
    state.finds[0] = {.state = Game::FindState::Floating, .position = Game::FIND_PLACES[0]};
    Assert::IsTrue(Game::WorkPrompt(state) == "Hold F: take it");
    Assert::IsTrue(Game::FindToExplain(state) == std::optional{Game::FindKind::Scanner});
    state.ship.holdCount = Game::HOLD_SIZE;
    Assert::IsTrue(Game::WorkPrompt(state) == "The hold is full. G drops the last one");
    Assert::IsTrue(Game::QuestText(state) == "Bring them home");
    state.ship.holdCount = 1;
    Assert::IsTrue(Game::QuestText(state) == "Take another, or bring them home");
    state.ship.flight.position = Game::DOCK_PLACE;
    Assert::IsTrue(Game::WorkPrompt(state).empty()); // The generator comes first.
    state.story.power = Game::Power::Full;
    Assert::IsTrue(Game::WorkPrompt(state) == "Hold F: unload");
    state.ship.holdCount = 0;
    Assert::IsTrue(Game::WorkPrompt(state).empty());
    state.finds[0].state = Game::FindState::Stored;
    Assert::IsTrue(Game::WorkPrompt(state).empty() && Game::StoryPrompt(state) == "Hold F: go inside");
    Assert::IsTrue(Game::QuestText(state) == "Search the wreck  5 left");
    state.finds[1] = {.state = Game::FindState::Floating, .position = {300.0F, 300.0F}};
    Assert::IsTrue(Game::QuestText(state) == "Fetch what you left behind  1");
    state.outcome = Game::Outcome::Lost;
    Assert::IsTrue(Game::WorkPrompt(state).empty());
  }

  TEST_METHOD(AnExplosionGivesLightUntilItIsOver)
  {
    Game::BattleSnapshot state;
    Game::BattleView view(LoadTextures());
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
    Game::BattleSnapshot state;
    state.ship.flight.position = {120.0F, -40.0F};
    Game::BattleView view(LoadTextures());
    view.Follow(state, {320, 180}, 0.0F);
    const DirectX::XMFLOAT2 middle = view.WorldBelow({320, 180});
    Assert::AreEqual(120.0F, middle.x, 1.0F);
    Assert::AreEqual(-40.0F, middle.y, 1.0F);
    // Straight to the right on the screen is +X and -Y in the world.
    const DirectX::XMFLOAT2 right = view.WorldBelow({420, 180});
    Assert::AreEqual(50.0F, right.x - middle.x, 0.01F);
    Assert::AreEqual(-50.0F, right.y - middle.y, 0.01F);
  }
};

} // namespace GameAppTests
