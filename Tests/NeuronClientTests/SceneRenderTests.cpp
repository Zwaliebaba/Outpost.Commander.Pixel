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
    Neuron::Image texture{2, 1, 1, std::vector<std::byte>(8, std::byte{255})};
    texture.bytes[4] = std::byte{0}; // The right pixel has no red.
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    Neuron::SpriteRenderer sprites(graphics, {&texture, 1}, texture);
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

  TEST_METHOD(ASurfaceGetsItsColorFromThePalette)
  {
    // Two textures. The second has two pictures of 2 by 1 pixels: empty and empty, then material 1 in the dark and in full light.
    const Neuron::Image white{1, 1, 1, std::vector<std::byte>(4, std::byte{255})};
    Neuron::Image surface{2, 1, 2, std::vector<std::byte>(16)};
    surface.bytes[8] = std::byte{1};
    surface.bytes[12] = std::byte{1};
    surface.bytes[13] = std::byte{255};
    // Five steps of light for "empty" and for material 1. Only the first and the last step of material 1 have a color.
    Neuron::Image palette{5, 2, 1, std::vector<std::byte>(40)};
    palette.bytes[20] = std::byte{255}; // Red.
    palette.bytes[23] = std::byte{255};
    palette.bytes[37] = std::byte{255}; // Green.
    palette.bytes[39] = std::byte{255};

    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    const std::array<Neuron::Image, 2> textures{white, surface};
    Neuron::SpriteRenderer sprites(graphics, textures, palette);
    const std::array<Neuron::Sprite, 3> frame{{
      {10, 20, 2, 1, {0, 0, 2, 1}, {}, 1, 1, 1},
      {10, 30, 2, 1, {0, 0, 2, 1}, {}, 1, 0, 1},
      {10, 40, 1, 1, {0, 0, 1, 1}, {}, 0, 0, 0},
    }};
    const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, frame);

    const auto at = [&](std::size_t _x, std::size_t _y) { return pixels[_y * Neuron::SCENE_WIDTH_PIXELS + _x]; };
    Assert::AreEqual(0xFF0000FFU, at(10, 20));
    Assert::AreEqual(0xFF00FF00U, at(11, 20));
    Assert::AreEqual(at(0, 0), at(10, 30));
    Assert::AreEqual(0xFFFFFFFFU, at(10, 40));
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
