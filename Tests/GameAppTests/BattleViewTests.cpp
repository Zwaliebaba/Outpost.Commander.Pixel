#include "pch.h"

#include "BattleView.h"
#include "FrameCapture.h"
#include "Image.h"
#include "Resource.h"

#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

Neuron::Image LoadSheet()
{
  HINSTANCE module = NeuronClientTests::ThisLibrary();
  HRSRC found = FindResourceW(module, MAKEINTRESOURCEW(IDR_SPRITES), RT_RCDATA);
  Assert::IsNotNull(found);
  const void* bytes = LockResource(LoadResource(module, found));
  return Neuron::ReadDds({static_cast<const std::byte*>(bytes), SizeofResource(module, found)});
}

} // namespace

TEST_CLASS(BattleViewTests)
{
public:
  TEST_METHOD(TheViewDrawsAFullPicture)
  {
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    Neuron::SpriteRenderer sprites(graphics, LoadSheet());
    Game::BattleSnapshot state;
    state.contacts[0] = {.kind = Game::RaiderKind::Ram,
                         .state = Game::ContactState::Seen,
                         .position = {80.0F, -60.0F},
                         .headingRadians = 2.0F,
                         .hullFraction = 0.5F,
                         .isThrusting = true,
                         .isCharging = true};
    state.markedIndex = 0;
    Game::BattleView view;
    view.Follow(state.ship, 0.0F);
    const std::vector<std::uint32_t> pixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, view.Build(state));

    // Planet, rocks, ship and text together use far more colors than a frame in which one of them is missing its texture.
    const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
    Assert::IsTrue(colors.size() > 60);
    // The Wren sits in the middle of the screen, so that is not empty space.
    Assert::AreNotEqual(pixels[2 * Neuron::SCENE_WIDTH_PIXELS + 400],
                        pixels[Neuron::SCENE_HEIGHT_PIXELS / 2 * Neuron::SCENE_WIDTH_PIXELS + Neuron::SCENE_WIDTH_PIXELS / 2]);
  }

  TEST_METHOD(ADestroyedOrUnknownRaiderIsNotDrawn)
  {
    Game::BattleSnapshot state;
    Game::BattleView view;
    view.Follow(state.ship, 0.0F);
    const std::size_t emptyCount = view.Build(state).size();
    state.contacts[1] = {.kind = Game::RaiderKind::Lurker,
                         .state = Game::ContactState::Seen,
                         .position = {40.0F, 40.0F},
                         .headingRadians = 0.0F,
                         .hullFraction = 1.0F,
                         .isThrusting = false,
                         .isCharging = false};
    Assert::IsTrue(view.Build(state).size() > emptyCount);
    state.contacts[1].state = Game::ContactState::Unknown;
    Assert::AreEqual(emptyCount, view.Build(state).size());
  }
};

} // namespace GameAppTests
