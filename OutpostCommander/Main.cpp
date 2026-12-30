#include "framework.h"

#include <objbase.h>

#include "FlightCourse.h"
#include "FlightMessages.h"
#include "FlightView.h"
#include "GraphicsDevice.h"
#include "Image.h"
#include "Presenter.h"
#include "Resource.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"
#include "TickClock.h"
#include "Window.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>
#include <stdexcept>

namespace
{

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

Game::FlightInput ReadInput(const Neuron::Window& _window) noexcept
{
  Game::FlightInput input;
  input.thrust = _window.IsKeyDown('W') || _window.IsKeyDown(VK_UP);
  input.brake = _window.IsKeyDown('S') || _window.IsKeyDown(VK_DOWN);
  input.turnLeft = _window.IsKeyDown('A') || _window.IsKeyDown(VK_LEFT);
  input.turnRight = _window.IsKeyDown('D') || _window.IsKeyDown(VK_RIGHT);
  return input;
}

void Play(HINSTANCE _instance)
{
  Neuron::Window window(_instance, L"Outpost:Commander - flying test");
  Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Hardware);
  Neuron::SceneTarget scene(graphics.Device());
  Neuron::Presenter presenter(graphics, window.Handle(), scene);
  Neuron::SpriteRenderer sprites(graphics, Neuron::DecodePng(LoadEmbeddedFile(_instance, IDR_SPRITES)));

  // Client and server still share this executable. All that passes between them is a command one way and a snapshot the other.
  Neuron::TickClock serverClock(Game::TICKS_PER_SECOND);
  Game::FlightCourse server;
  Game::FlightView view;
  Game::FlightCommand command;
  auto previous = std::chrono::steady_clock::now();
  while (window.ProcessMessages())
  {
    const auto now = std::chrono::steady_clock::now();
    const float frameSeconds = std::chrono::duration<float>(now - previous).count();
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
    command.input = ReadInput(window);
    command.restart = command.restart || window.WasKeyPressed('R');
    for (std::uint32_t ticks = serverClock.Advance(frameSeconds); ticks > 0; --ticks)
    {
      server.Step(command);
      command.restart = false; // Only now, because a short frame may have no tick to hear it.
    }
    const Game::FlightSnapshot snapshot = server.Snapshot();

    presenter.Resize(window.WidthPixels(), window.HeightPixels());
    view.Follow(snapshot.ship, frameSeconds);
    const std::uint32_t slot = graphics.FrameSlot();
    ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
    scene.Begin(commands);
    sprites.Draw(commands, slot, view.Build(snapshot));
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
