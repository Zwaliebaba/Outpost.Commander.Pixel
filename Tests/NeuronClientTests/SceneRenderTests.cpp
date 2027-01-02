#include "pch.h"

#include "FrameCapture.h"
#include "GraphicsDevice.h"
#include "Image.h"
#include "Presenter.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"
#include "Window.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronClientTests
{

  TEST_CLASS(SceneRenderTests)
  {
  public:
    TEST_METHOD(ASpriteLandsOnExactlyItsOwnPixels)
    {
      Image texture{2, 1, 1, std::vector<std::byte>(8, std::byte{255})};
      texture.bytes[4] = std::byte{0}; // The right pixel has no red.
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      SpriteRenderer sprites(graphics, {&texture, 1}, texture);
      const std::array<Sprite, 1> frame{{{10, 20, 2, 1, {0, 0, 2, 1}, {}}}};
      const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, frame);

      const auto at = [&](std::size_t _x, std::size_t _y) { return pixels[_y * SCENE_WIDTH_PIXELS + _x]; };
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
      const Image white{1, 1, 1, std::vector<std::byte>(4, std::byte{255})};
      Image surface{2, 1, 2, std::vector<std::byte>(16)};
      surface.bytes[8] = std::byte{1};
      surface.bytes[12] = std::byte{1};
      surface.bytes[13] = std::byte{255};
      // Five steps of light for "empty" and for material 1. Only the first and the last step of material 1 have a color.
      Image palette{5, 2, 1, std::vector<std::byte>(40)};
      palette.bytes[20] = std::byte{255}; // Red.
      palette.bytes[23] = std::byte{255};
      palette.bytes[37] = std::byte{255}; // Green.
      palette.bytes[39] = std::byte{255};

      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      const std::array<Image, 2> textures{white, surface};
      SpriteRenderer sprites(graphics, textures, palette);
      const std::array<Sprite, 3> frame{{
        {10, 20, 2, 1, {0, 0, 2, 1}, {}, 1, 1, 1},
        {10, 30, 2, 1, {0, 0, 2, 1}, {}, 1, 0, 1},
        {10, 40, 1, 1, {0, 0, 1, 1}, {}, 0, 0, 0},
      }};
      const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, frame);

      const auto at = [&](std::size_t _x, std::size_t _y) { return pixels[_y * SCENE_WIDTH_PIXELS + _x]; };
      Assert::AreEqual(0xFF0000FFU, at(10, 20));
      Assert::AreEqual(0xFF00FF00U, at(11, 20));
      Assert::AreEqual(at(0, 0), at(10, 30));
      Assert::AreEqual(0xFFFFFFFFU, at(10, 40));
    }

    TEST_METHOD(ALightReachesOnlyWhatFacesItAndNeverWhatGlows)
    {
      // Three pixels in the dark: one faces right, one faces left, one glows. Alpha 128 marks what glows.
      Image surface{3, 1, 1, std::vector<std::byte>(12, std::byte{0})};
      const std::array<int, 12> texels{1, 0, 255, 128, 1, 0, 1, 128, 2, 0, 255, 128};
      std::ranges::transform(texels, surface.bytes.begin(), [](int _value) { return static_cast<std::byte>(_value); });
      Image palette{5, 3, 1, std::vector<std::byte>(60)};
      for (std::size_t step = 0; step < 5; ++step)
      {
        palette.bytes[(5 + step) * 4 + 1] = static_cast<std::byte>(40 * step); // Material 1 gets greener.
        palette.bytes[(5 + step) * 4 + 3] = std::byte{255};
        palette.bytes[(10 + step) * 4] = std::byte{200}; // Material 2 is always red.
        palette.bytes[(10 + step) * 4 + 3] = std::byte{128};
      }
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      SpriteRenderer sprites(graphics, {&surface, 1}, palette);
      const std::array<Sprite, 1> frame{{{100, 100, 3, 1, {0, 0, 3, 1}, {}, 0, 0, 1}}};
      const std::array<Light, 1> lights{
        {{.position = {140.0F, 100.5F}, .reachPixels = 200.0F, .strength = 1.0F, .color = {1.0F, 1.0F, 1.0F}}}};
      const std::vector<std::uint32_t> dark = RenderFrame(graphics, scene, sprites, frame);
      const std::vector<std::uint32_t> lit = RenderFrame(graphics, scene, sprites, frame, lights);

      constexpr std::size_t FIRST = std::size_t{100} * SCENE_WIDTH_PIXELS + 100;
      Assert::AreEqual(0xFF000000U, dark[FIRST]);
      Assert::AreNotEqual(dark[FIRST], lit[FIRST]);
      Assert::AreEqual(dark[FIRST + 1], lit[FIRST + 1]);
      Assert::AreEqual(0xFF0000C8U, dark[FIRST + 2]);
      Assert::AreEqual(dark[FIRST + 2], lit[FIRST + 2]);
    }

    TEST_METHOD(ASpriteChoosesItsSetOfColors)
    {
      Image surface{1, 1, 1, std::vector<std::byte>(4, std::byte{0})};
      surface.bytes[0] = std::byte{1};
      Image palette{5, 2, 3, std::vector<std::byte>(std::size_t{3} * 40)};
      for (std::size_t set = 0; set < 3; ++set)
      {
        palette.bytes[set * 40 + 20] = static_cast<std::byte>(60 + 60 * set);
        palette.bytes[set * 40 + 23] = std::byte{255};
      }
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      SpriteRenderer sprites(graphics, {&surface, 1}, palette);
      const std::array<Sprite, 3> frame{{
        {10, 20, 1, 1, {0, 0, 1, 1}, {}, 0, 0, 1},
        {12, 20, 1, 1, {0, 0, 1, 1}, {}, 0, 0, 2},
        {14, 20, 1, 1, {0, 0, 1, 1}, {}, 0, 0, 3},
      }};
      const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, frame);
      constexpr std::size_t ROW = std::size_t{20} * SCENE_WIDTH_PIXELS;
      Assert::AreEqual(0xFF00003CU, pixels[ROW + 10]);
      Assert::AreEqual(0xFF000078U, pixels[ROW + 12]);
      Assert::AreEqual(0xFF0000B4U, pixels[ROW + 14]);
    }

    TEST_METHOD(ARedLightLeavesAPaleHullPale)
    {
      Image surface{1, 1, 1, std::vector<std::byte>(4)};
      const std::array<int, 4> texel{1, 200, 128, 128}; // In good light, and it faces the viewer.
      std::ranges::transform(texel, surface.bytes.begin(), [](int _value) { return static_cast<std::byte>(_value); });
      Image palette{5, 2, 1, std::vector<std::byte>(40)};
      for (std::size_t step = 0; step < 5; ++step)
      {
        const auto gray = static_cast<std::byte>(40 + 45 * step);
        std::ranges::fill_n(palette.bytes.begin() + static_cast<std::ptrdiff_t>((5 + step) * 4), 3, gray);
        palette.bytes[(5 + step) * 4 + 3] = std::byte{255};
      }
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      SpriteRenderer sprites(graphics, {&surface, 1}, palette);
      const std::array<Sprite, 1> frame{{{100, 100, 1, 1, {0, 0, 1, 1}, {}, 0, 0, 1}}};
      const std::array<Light, 1> lights{
        {{.position = {100.5F, 100.5F}, .reachPixels = 200.0F, .strength = 2.0F, .color = {1.0F, 0.0F, 0.0F}}}};
      const std::uint32_t lit = RenderFrame(graphics, scene, sprites, frame, lights)[std::size_t{100} * SCENE_WIDTH_PIXELS + 100];
      const std::uint32_t red = lit & 0xFFU;
      const std::uint32_t green = (lit >> 8) & 0xFFU;
      // At three steps of light a quarter of the color comes from the light. So green keeps about seven tenths of red, and it was four.
      Assert::IsTrue(red > green);         // The light can be seen,
      Assert::IsTrue(green * 3 > red * 2); // and the hull keeps its color.
    }

    TEST_METHOD(AWindowIsBlackBeforeItsFirstFrame)
    {
      const Window window(ThisLibrary(), L"Test");
      Assert::IsTrue(IsWindowVisible(window.Handle()) != FALSE);
      Assert::IsTrue(GetUpdateRect(window.Handle(), nullptr, FALSE) == FALSE); // Nothing waits to be painted.
      // Whatever Windows paints by itself is black.
      HDC screen = GetDC(window.Handle());
      HDC memory = CreateCompatibleDC(screen);
      HBITMAP bitmap = CreateCompatibleBitmap(screen, 1, 1);
      HGDIOBJ before = SelectObject(memory, bitmap);
      SetPixel(memory, 0, 0, RGB(255, 0, 255));
      SendMessageW(window.Handle(), WM_ERASEBKGND, reinterpret_cast<WPARAM>(memory), 0);
      const COLORREF painted = GetPixel(memory, 0, 0);
      SelectObject(memory, before);
      DeleteObject(bitmap);
      DeleteDC(memory);
      ReleaseDC(window.Handle(), screen);
      Assert::AreEqual(std::uint32_t{0}, std::uint32_t{painted});
    }

    TEST_METHOD(AWindowShowsFramesAndSurvivesAResize)
    {
      Window window(ThisLibrary(), L"Test");
      GraphicsDevice graphics(AdapterKind::Software);
      SceneTarget scene(graphics.Device());
      Presenter presenter(graphics, window.Handle(), scene);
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
      const ScenePlacement fullHd = PlaceScene(1920, 1080);
      Assert::AreEqual(3, fullHd.scale);
      Assert::AreEqual(0, fullHd.x);
      Assert::AreEqual(0, fullHd.y);
      const ScenePlacement uneven = PlaceScene(1500, 1000);
      Assert::AreEqual(2, uneven.scale);
      Assert::AreEqual(110, uneven.x);
      Assert::AreEqual(140, uneven.y);
      Assert::AreEqual(1, PlaceScene(300, 200).scale);
    }
  };

} // namespace NeuronClientTests
