#include "pch.h"

#include "FlightCourse.h"
#include "FlightView.h"
#include "GraphicsDevice.h"
#include "GraphicsHelpers.h"
#include "Image.h"
#include "Presenter.h"
#include "Resource.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"
#include "Window.h"

#include <cstring>
#include <set>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameTests
{

namespace
{

/// The instance of this test library, where the sprite sheet is.
HINSTANCE ThisModule()
{
  HMODULE module = nullptr;
  GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                     reinterpret_cast<const wchar_t*>(&ThisModule), &module);
  return module;
}

Neuron::Image LoadSheet()
{
  // The test host may have done this already, in either mode; both are fine for decoding an image.
  const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  Assert::IsTrue(SUCCEEDED(result) || result == RPC_E_CHANGED_MODE);

  HINSTANCE module = ThisModule();
  HRSRC found = FindResourceW(module, MAKEINTRESOURCEW(IDR_SPRITES), RT_RCDATA);
  Assert::IsNotNull(found);
  const void* bytes = LockResource(LoadResource(module, found));
  return Neuron::DecodePng({static_cast<const std::byte*>(bytes), SizeofResource(module, found)});
}

/// Draws one frame on the software adapter and copies it back to memory.
std::vector<std::uint32_t> RenderFrame(Neuron::GraphicsDevice& _graphics, Neuron::SceneTarget& _scene, Neuron::SpriteRenderer& _sprites,
                                       std::span<const Neuron::Sprite> _frame)
{
  constexpr std::uint32_t ROW_BYTES = Neuron::SCENE_WIDTH_PIXELS * 4; // 2560, a multiple of the 256 the copy asks for.
  const D3D12_HEAP_PROPERTIES heap = Neuron::HeapOf(D3D12_HEAP_TYPE_READBACK);
  const D3D12_RESOURCE_DESC desc = Neuron::BufferDesc(std::uint64_t{ROW_BYTES} * Neuron::SCENE_HEIGHT_PIXELS);
  Microsoft::WRL::ComPtr<ID3D12Resource> readback;
  Neuron::ThrowIfFailed(_graphics.Device()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST,
                                                                    nullptr, IID_PPV_ARGS(&readback)),
                        "Creating the readback buffer");

  const std::uint32_t slot = _graphics.FrameSlot();
  ID3D12GraphicsCommandList* commands = _graphics.BeginFrame();
  _scene.Begin(commands);
  _sprites.Draw(commands, slot, _frame);
  _scene.End(commands);
  Neuron::Transition(commands, _scene.Texture(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
  D3D12_TEXTURE_COPY_LOCATION source{};
  source.pResource = _scene.Texture();
  source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  D3D12_TEXTURE_COPY_LOCATION target{};
  target.pResource = readback.Get();
  target.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  target.PlacedFootprint.Footprint = {DXGI_FORMAT_R8G8B8A8_UNORM, Neuron::SCENE_WIDTH_PIXELS, Neuron::SCENE_HEIGHT_PIXELS, 1, ROW_BYTES};
  commands->CopyTextureRegion(&target, 0, 0, 0, &source, nullptr);
  Neuron::Transition(commands, _scene.Texture(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  _graphics.EndFrame();
  _graphics.WaitUntilIdle();

  std::vector<std::uint32_t> pixels(std::size_t{Neuron::SCENE_WIDTH_PIXELS} * Neuron::SCENE_HEIGHT_PIXELS);
  void* mapped = nullptr;
  Neuron::ThrowIfFailed(readback->Map(0, nullptr, &mapped), "Mapping the readback buffer");
  std::memcpy(pixels.data(), mapped, pixels.size() * sizeof(std::uint32_t));
  const D3D12_RANGE nothingWritten{};
  readback->Unmap(0, &nothingWritten);
  return pixels;
}

} // namespace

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

  TEST_METHOD(TheFlyingTestDrawsAFullPicture)
  {
    Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Software);
    Neuron::SceneTarget scene(graphics.Device());
    Neuron::SpriteRenderer sprites(graphics, LoadSheet());
    const Game::FlightCourse course;
    Game::FlightView view;
    view.Follow(course.Snapshot().ship, 0.0F);
    const std::vector<std::uint32_t> pixels = RenderFrame(graphics, scene, sprites, view.Build(course.Snapshot()));

    // Planet, rocks, ship and text together use far more colors than a frame in which one of them is missing its texture.
    const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
    Assert::IsTrue(colors.size() > 60);
    // The Wren sits in the middle of the screen, so that is not empty space.
    Assert::AreNotEqual(pixels[2 * Neuron::SCENE_WIDTH_PIXELS + 400],
                        pixels[Neuron::SCENE_HEIGHT_PIXELS / 2 * Neuron::SCENE_WIDTH_PIXELS + Neuron::SCENE_WIDTH_PIXELS / 2]);
  }

  TEST_METHOD(AWindowShowsFramesAndSurvivesAResize)
  {
    Neuron::Window window(ThisModule(), L"Test");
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

} // namespace GameTests
