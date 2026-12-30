#include "pch.h"

#include "DdsFile.h"

#include <filesystem>
#include <string>
#include <vector>

namespace
{

std::filesystem::path ModuleDirectory(HMODULE _module)
{
  std::vector<wchar_t> modulePath(MAX_PATH);
  while (true)
  {
    const DWORD length = GetModuleFileNameW(_module, modulePath.data(), static_cast<DWORD>(modulePath.size()));
    if (length == 0)
    {
      throw std::runtime_error("Unable to locate the game executable.");
    }
    if (length < static_cast<DWORD>(modulePath.size()))
    {
      return std::filesystem::path(std::wstring(modulePath.data(), length)).parent_path();
    }
    modulePath.resize(modulePath.size() * 2);
  }
}

Game::FlightInput ReadInput(const Neuron::Window& _window) noexcept
{
  Game::FlightInput input;
  input.thrust = _window.IsKeyDown('W') || _window.IsKeyDown(VK_UP);
  input.brake = _window.IsKeyDown('S') || _window.IsKeyDown(VK_DOWN);
  input.slideLeft = _window.IsKeyDown('A') || _window.IsKeyDown(VK_LEFT);
  input.slideRight = _window.IsKeyDown('D') || _window.IsKeyDown(VK_RIGHT);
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

/// What is held now, on top of what was pressed since the server last listened.
void ReadCommand(const Neuron::Window& _window, const DirectX::XMFLOAT2& _aimPosition, Game::BattleCommand& _command) noexcept
{
  const auto isUsed = [&](std::uint8_t _key) { return _window.IsKeyDown(_key) || _window.WasKeyPressed(_key); };
  _command.input = ReadInput(_window);
  _command.aimPosition = _aimPosition;
  _command.fire = _command.fire || isUsed(VK_LBUTTON);
  _command.chargeLance = _command.chargeLance || isUsed(VK_RBUTTON);
  _command.useSlot = _command.useSlot || isUsed('E');
  _command.burst = _command.burst || _window.WasKeyPressed(VK_SPACE);
  _command.restart = _command.restart || _window.WasKeyPressed('R');
}

void Play(HINSTANCE _instance)
{
  Neuron::Window window(_instance, L"Outpost:Commander - fighting test");
  Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Hardware);
  Neuron::SceneTarget scene(graphics.Device());
  Neuron::Presenter presenter(graphics, window.Handle(), scene);
  const std::filesystem::path spriteSheetPath = ModuleDirectory(_instance) / L"Assets" / L"Textures" / L"Sprites.dds";
  Neuron::SpriteRenderer sprites(graphics, Neuron::ReadDdsFile(spriteSheetPath));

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
    ReadCommand(window, view.WorldBelow(mousePixel), command);
    for (std::uint32_t ticks = serverClock.Advance(frameSeconds); ticks > 0; --ticks)
    {
      server.Step(command);
      // What was pressed is forgotten only now, because a short frame may have no tick to hear it. What is held stays.
      command.fire = window.IsKeyDown(VK_LBUTTON);
      command.chargeLance = window.IsKeyDown(VK_RBUTTON);
      command.useSlot = window.IsKeyDown('E');
      command.burst = false;
      command.restart = false;
    }
    const Game::BattleSnapshot snapshot = server.Snapshot();

    presenter.Resize(window.WidthPixels(), window.HeightPixels());
    view.Follow(snapshot, mousePixel, frameSeconds);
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
