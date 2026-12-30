#include "pch.h"

#include "FrameCapture.h"
#include "GraphicsDevice.h"
#include "Image.h"
#include "Presenter.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"
#include "Window.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

TEST_CLASS(SceneRenderTests)
{
public:
  TEST_METHOD(ASpriteLandsOnExactlyItsOwnPixels)
  {
    Neuron::Image sheet{2, 1, std::vector<std::byte>(8, std::byte{255})};
    sheet.bytes[4] = std::byte{0}; // The right pixel has no red.
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    Neuron::SpriteRenderer sprites(graphics, sheet);
    const std::array<Neuron::Sprite, 1> frame{{{10, 20, 2, 1, {0, 0, 2, 1}, {}}}};
    const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, frame);

    const auto at = [&](std::size_t _x, std::size_t _y) { return pixels[_y * Neuron::SCENE_WIDTH_PIXELS + _x]; };
    const std::uint32_t background = at(0, 0);
    Assert::AreEqual(0xFFFFFFFFU, at(10, 20));
    Assert::AreEqual(0xFFFFFF00U, at(11, 20));
    Assert::AreEqual(background, at(9, 20));
    Assert::AreEqual(background, at(12, 20));
    Assert::AreEqual(background, at(10, 19));
    Assert::AreEqual(background, at(10, 21));
  }

  TEST_METHOD(AWindowShowsFramesAndSurvivesAResize)
  {
    Neuron::Window window(ThisLibrary(), L"Test");
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    Neuron::Presenter presenter(graphics, window.Handle(), scene);
    for (const std::uint32_t width : {1280U, 1280U, 900U, 640U})
    {
      Assert::IsTrue(window.ProcessMessages());
      presenter.Resize(width, 720);
      ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
      scene.Begin(commands);
      scene.End(commands);
      presenter.Draw(commands);
      graphics.EndFrame();
      presenter.Present();
    }
    graphics.WaitUntilIdle();
  }

  TEST_METHOD(TheSceneScalesByWholeNumbersOnly)
  {
    const Neuron::ScenePlacement fullHd = Neuron::PlaceScene(1920, 1080);
    Assert::AreEqual(3, fullHd.scale);
    Assert::AreEqual(0, fullHd.x);
    Assert::AreEqual(0, fullHd.y);
    const Neuron::ScenePlacement uneven = Neuron::PlaceScene(1500, 1000);
    Assert::AreEqual(2, uneven.scale);
    Assert::AreEqual(110, uneven.x);
    Assert::AreEqual(140, uneven.y);
    Assert::AreEqual(1, Neuron::PlaceScene(300, 200).scale);
  }
};

} // namespace NeuronClientTests
