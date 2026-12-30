#include "framework.h"

#include <objbase.h>

#include "FlightCourse.h"
#include "FlightView.h"
#include "GraphicsDevice.h"
#include "Image.h"
#include "Presenter.h"
#include "Resource.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"
#include "Window.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <exception>
#include <span>
#include <stdexcept>

namespace
{

constexpr float STEP_SECONDS = 1.0F / 120.0F;
/// After a hitch the game slows down instead of leaping ahead.
constexpr float LONGEST_FRAME_SECONDS = 0.1F;

/// The bytes of a file inside the executable. They stay valid as long as the program runs.
std::span<const std::byte> LoadEmbeddedFile(HINSTANCE _instance, int _id)
{
  HRSRC found = FindResourceW(_instance, MAKEINTRESOURCEW(_id), RT_RCDATA);
  HGLOBAL loaded = found != nullptr ? LoadResource(_instance, found) : nullptr;
  const void* bytes = loaded != nullptr ? LockResource(loaded) : nullptr;
  if (bytes == nullptr)
  {
    throw std::runtime_error("The sprite sheet is missing from the executable.");
  }
  return {static_cast<const std::byte*>(bytes), SizeofResource(_instance, found)};
}

Game::FlightInput ReadInput(const Engine::Window& _window) noexcept
{
  Game::FlightInput input;
  input.up = _window.IsKeyDown('W') || _window.IsKeyDown(VK_UP);
  input.down = _window.IsKeyDown('S') || _window.IsKeyDown(VK_DOWN);
  input.left = _window.IsKeyDown('A') || _window.IsKeyDown(VK_LEFT);
  input.right = _window.IsKeyDown('D') || _window.IsKeyDown(VK_RIGHT);
  input.coast = _window.IsKeyDown(VK_SHIFT);
  return input;
}

void Play(HINSTANCE _instance)
{
  Engine::Window window(_instance, L"Outpost:Commander - flying test");
  Engine::GraphicsDevice graphics(Engine::AdapterKind::Hardware);
  Engine::SceneTarget scene(graphics.Device());
  Engine::Presenter presenter(graphics, window.Handle(), scene);
  Engine::SpriteRenderer sprites(graphics, Engine::DecodePng(LoadEmbeddedFile(_instance, IDR_SPRITES)));

  Game::FlightCourse course;
  Game::FlightView view;
  auto previous = std::chrono::steady_clock::now();
  float unplayedSeconds = 0.0F;
  while (window.ProcessMessages())
  {
    const auto now = std::chrono::steady_clock::now();
    const float frameSeconds = std::min(std::chrono::duration<float>(now - previous).count(), LONGEST_FRAME_SECONDS);
    previous = now;
    if (window.IsMinimized())
    {
      Sleep(20);
      continue;
    }

    if (window.WasKeyPressed(VK_ESCAPE))
    {
      window.Close();
    }
    if (window.WasKeyPressed(VK_TAB))
    {
      course.SwitchSteering();
    }
    if (window.WasKeyPressed('R'))
    {
      course.Restart();
    }

    unplayedSeconds += frameSeconds;
    const Game::FlightInput input = ReadInput(window);
    while (unplayedSeconds >= STEP_SECONDS)
    {
      course.Step(input, STEP_SECONDS);
      unplayedSeconds -= STEP_SECONDS;
    }

    presenter.Resize(window.WidthPixels(), window.HeightPixels());
    view.Follow(course.Ship(), frameSeconds);
    const std::uint32_t slot = graphics.FrameSlot();
    ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
    scene.Begin(commands);
    sprites.Draw(commands, slot, view.Build(course));
    scene.End(commands);
    presenter.Draw(commands);
    graphics.EndFrame();
    presenter.Present();
  }
  graphics.WaitUntilIdle(); // Everything above dies here, and the GPU may still be reading it.
}

} // namespace

int WINAPI wWinMain(_In_ HINSTANCE _instance, _In_opt_ HINSTANCE /*_previous*/, _In_ PWSTR /*_commandLine*/, _In_ int /*_showCommand*/)
{
  try
  {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
    {
      throw std::runtime_error("Initializing COM failed.");
    }
    Play(_instance);
    CoUninitialize();
    return 0;
  }
  catch (const std::exception& error)
  {
    MessageBoxA(nullptr, error.what(), "Outpost:Commander", MB_OK | MB_ICONERROR);
    return 1;
  }
}
