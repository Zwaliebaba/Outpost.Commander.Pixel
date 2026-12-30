#include "pch.h"

#include "FlightView.h"
#include "FrameCapture.h"
#include "Image.h"
#include "Resource.h"
#include "RockField.h"

#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

Neuron::Image LoadSheet()
{
  // The test host may have done this already, in either mode; both are fine for decoding an image.
  const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  Assert::IsTrue(SUCCEEDED(result) || result == RPC_E_CHANGED_MODE);

  HINSTANCE module = NeuronClientTests::ThisLibrary();
  HRSRC found = FindResourceW(module, MAKEINTRESOURCEW(IDR_SPRITES), RT_RCDATA);
  Assert::IsNotNull(found);
  const void* bytes = LockResource(LoadResource(module, found));
  return Neuron::DecodePng({static_cast<const std::byte*>(bytes), SizeofResource(module, found)});
}

} // namespace

TEST_CLASS(FlightViewTests)
{
public:
  TEST_METHOD(TheViewDrawsAFullPicture)
  {
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    Neuron::SpriteRenderer sprites(graphics, LoadSheet());
    Game::FlightSnapshot state;
    for (std::size_t i = 0; i < Game::BEACON_COUNT; ++i)
    {
      state.beaconPositions[i] = Game::BeaconOrbits()[i].center;
    }
    Game::FlightView view;
    view.Follow(state.ship, 0.0F);
    const std::vector<std::uint32_t> pixels = NeuronClientTests::RenderFrame(graphics, scene, sprites, view.Build(state));

    // Planet, rocks, ship and text together use far more colors than a frame in which one of them is missing its texture.
    const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
    Assert::IsTrue(colors.size() > 60);
    // The Wren sits in the middle of the screen, so that is not empty space.
    Assert::AreNotEqual(pixels[2 * Neuron::SCENE_WIDTH_PIXELS + 400],
                        pixels[Neuron::SCENE_HEIGHT_PIXELS / 2 * Neuron::SCENE_WIDTH_PIXELS + Neuron::SCENE_WIDTH_PIXELS / 2]);
  }
};

} // namespace GameAppTests
