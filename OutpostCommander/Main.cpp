#include "framework.h"

#include "Battle.h"
#include "BattleMessages.h"
#include "BattleView.h"
#include "GraphicsDevice.h"
#include "Image.h"
#include "Presenter.h"
#include "Resource.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"
#include "TickClock.h"
#include "Window.h"

#include <DirectXMath.h>

#include <algorithm>
#include <array>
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

/// The pixel of the scene below the mouse.
DirectX::XMINT2 ScenePixelBelowMouse(const Neuron::Window& _window) noexcept
{
  const Neuron::ScenePlacement placement = Neuron::PlaceScene(_window.WidthPixels(), _window.HeightPixels());
  const DirectX::XMINT2& mouse = _window.MousePosition();
  const auto width = static_cast<std::int32_t>(Neuron::SCENE_WIDTH_PIXELS);
  const auto height = static_cast<std::int32_t>(Neuron::SCENE_HEIGHT_PIXELS);
  return {std::clamp((mouse.x - placement.x) / placement.scale, 0, width - 1),
          std::clamp((mouse.y - placement.y) / placement.scale, 0, height - 1)};
}

std::array<bool, Game::WEAPON_COUNT> HeldGuns(const Neuron::Window& _window) noexcept
{
  std::array<bool, Game::WEAPON_COUNT> held{};
  for (std::size_t i = 0; i < held.size(); ++i)
  {
    held[i] = _window.IsKeyDown(static_cast<std::uint8_t>('1' + i));
  }
  return held;
}

void Play(HINSTANCE _instance)
{
  Neuron::Window window(_instance, L"Outpost:Commander - fighting test");
  Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Hardware);
  Neuron::SceneTarget scene(graphics.Device());
  Neuron::Presenter presenter(graphics, window.Handle(), scene);
  Neuron::SpriteRenderer sprites(graphics, Neuron::ReadDds(LoadEmbeddedFile(_instance, IDR_SPRITES)));

  // Client and server still share this executable. All that passes between them is a command one way and a snapshot the other.
  Neuron::TickClock serverClock(Game::TICKS_PER_SECOND);
  Game::Battle server;
  Game::BattleView view;
  Game::BattleCommand command;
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
    const DirectX::XMINT2 mousePixel = ScenePixelBelowMouse(window);
    command.input = ReadInput(window);
    for (std::size_t i = 0; i < Game::WEAPON_COUNT; ++i)
    {
      const auto key = static_cast<std::uint8_t>('1' + i);
      command.fire[i] = command.fire[i] || window.IsKeyDown(key) || window.WasKeyPressed(key);
    }
    if (window.WasMousePressed())
    {
      command.lockNearest = true;
      command.lockPosition = view.WorldBelow(mousePixel);
    }
    command.lockNext = command.lockNext || window.WasKeyPressed(VK_TAB);
    command.restart = command.restart || window.WasKeyPressed('R');
    for (std::uint32_t ticks = serverClock.Advance(frameSeconds); ticks > 0; --ticks)
    {
      server.Step(command);
      // What was pressed is forgotten only now, because a short frame may have no tick to hear it. What is held stays.
      command = {};
      command.input = ReadInput(window);
      command.fire = HeldGuns(window);
    }
    const Game::BattleSnapshot snapshot = server.Snapshot();

    presenter.Resize(window.WidthPixels(), window.HeightPixels());
    view.Follow(snapshot.ship, frameSeconds);
    const std::uint32_t slot = graphics.FrameSlot();
    ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
    scene.Begin(commands);
    sprites.Draw(commands, slot, view.Build(snapshot, mousePixel));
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
    Play(_instance);
    return 0;
  }
  catch (const std::exception& error)
  {
    MessageBoxA(nullptr, error.what(), "Outpost:Commander", MB_OK | MB_ICONERROR);
    return 1;
  }
}
