#include "pch.h"

#include "BattleSounds.h"
#include "GameSounds.h"
#include "GameTextures.h"
#include "GraphicsHelpers.h"
#include "Helm.h"
#include "Selection.h"
#include "Session.h"
#include "SoundEngine.h"
#include "TargetLock.h"

#include <filesystem>
#include <format>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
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

/// What is held down, without what was pressed only once.
Game::BattleCommand ReadHeld(const Neuron::Window& _window, const Game::Helm& _helm, const Game::Selection& _selection) noexcept
{
  Game::BattleCommand command;
  command.input = _helm.InputFrom(ReadInput(_window), false);
  command.aimPosition = _helm.AimPosition();
  const bool isAimedByHand = _helm.AreGunsLive() && !_helm.IsMouseFree();
  command.fire = isAimedByHand ? _window.IsKeyDown(VK_LBUTTON) : _helm.AreGunsLive();
  command.chargeLance = isAimedByHand ? _window.IsKeyDown(VK_RBUTTON) : _helm.IsCharging();
  command.targetIndex = _selection.ContactIndex();
  command.isConsidering = _selection.IsConsidering();
  command.useSlot = _helm.AreGunsLive() && _window.IsKeyDown('E');
  command.work = _window.IsKeyDown('F');
  return command;
}

/// What is held now, on top of what was pressed since the last tick.
void AddPresses(const Neuron::Window& _window, const Game::Helm& _helm, const Game::BattleCommand& _held,
                Game::BattleCommand& _command) noexcept
{
  const bool isAimedByHand = _helm.AreGunsLive() && !_helm.IsMouseFree();
  _command.aimPosition = _held.aimPosition;
  _command.targetIndex = _held.targetIndex;
  _command.isConsidering = _held.isConsidering;
  _command.fire = _command.fire || _held.fire || (isAimedByHand && _window.WasKeyPressed(VK_LBUTTON));
  _command.chargeLance = _command.chargeLance || _held.chargeLance || (isAimedByHand && _window.WasKeyPressed(VK_RBUTTON));
  _command.useSlot = _command.useSlot || _held.useSlot || (_helm.AreGunsLive() && _window.WasKeyPressed('E'));
  _command.burst = _command.burst || _window.WasKeyPressed(VK_SPACE);
  _command.input = _command.burst ? _helm.InputFrom(ReadInput(_window), true) : _held.input;
  _command.work = _held.work;
  _command.drop = _command.drop || _window.WasKeyPressed('G');
  _command.restart = _command.restart || _window.WasKeyPressed('R');
}

/// The keys of the action bar.
constexpr std::array<std::pair<std::uint8_t, Game::Ability>, Game::ABILITY_COUNT> ABILITY_KEYS{{
  {'1', Game::Ability::Cannon},
  {'2', Game::Ability::Lance},
  {'3', Game::Ability::Burner},
  {'4', Game::Ability::Vent},
  {'E', Game::Ability::Jam},
}};

/// The same for a locked fight: the nose follows the target, unless the right button is held.
Game::BattleCommand ReadHeldLocked(const Neuron::Window& _window, const DirectX::XMFLOAT2& _mousePlace, const Game::BattleSnapshot& _state,
                                   Game::TargetLock& _lock) noexcept
{
  Game::BattleCommand command;
  command.input = ReadInput(_window);
  Game::LockInput wish{.wantsNext = _window.WasKeyPressed(VK_TAB)};
  if (_window.WasKeyPressed(VK_LBUTTON))
  {
    wish.clickPlace = _mousePlace;
  }
  for (const auto& [key, ability] : ABILITY_KEYS)
  {
    command.heldAbilities |= _window.IsKeyDown(key) ? Game::BitOf(ability) : 0U;
    wish.wantsAny = wish.wantsAny || _window.IsKeyDown(key);
  }
  _lock.Step(_state, wish);
  command.targetIndex = _lock.Index();
  command.aimPosition = _window.IsKeyDown(VK_RBUTTON) ? _mousePlace : _lock.Place(_state).value_or(_mousePlace);
  return command;
}

void AddPressesLocked(const Neuron::Window& _window, const Game::BattleCommand& _held, Game::BattleCommand& _command) noexcept
{
  _command.input = _held.input;
  _command.aimPosition = _held.aimPosition;
  _command.targetIndex = _held.targetIndex;
  _command.heldAbilities = _held.heldAbilities;
  for (const auto& [key, ability] : ABILITY_KEYS)
  {
    _command.pressedAbility = _window.WasKeyPressed(key) ? ability : _command.pressedAbility;
  }
  _command.burst = _command.burst || _window.WasKeyPressed(VK_SPACE);
  _command.restart = _command.restart || _window.WasKeyPressed('R');
}

/// The keys that write an address, such as 192.168.1.20.
void TypeAddress(const Neuron::Window& _window, std::string& _address)
{
  constexpr std::size_t MAX_CHARACTERS = 15;
  constexpr std::uint8_t DIGIT_COUNT = 10;
  if (_window.WasKeyPressed(VK_BACK) && !_address.empty())
  {
    _address.pop_back();
  }
  if (_address.size() >= MAX_CHARACTERS)
  {
    return;
  }
  for (std::uint8_t i = 0; i < DIGIT_COUNT; ++i)
  {
    if (_window.WasKeyPressed(static_cast<std::uint8_t>('0' + i)) || _window.WasKeyPressed(static_cast<std::uint8_t>(VK_NUMPAD0 + i)))
    {
      _address += static_cast<char>('0' + i);
    }
  }
  if (_window.WasKeyPressed(VK_OEM_PERIOD) || _window.WasKeyPressed(VK_DECIMAL))
  {
    _address += '.';
  }
}

/// The function keys: where to play, and how bad the connection is.
void ChangeSession(const Neuron::Window& _window, Session& _session)
{
  if (_window.WasKeyPressed(VK_F1))
  {
    _session.PlayAlone(Game::Scenario::Salvage);
  }
  if (_window.WasKeyPressed(VK_F4))
  {
    _session.PlayAlone(Game::Scenario::FightOnly);
  }
  if (_window.WasKeyPressed(VK_F10))
  {
    _session.PlayAlone(Game::Scenario::Hunt);
  }
  if (_window.WasKeyPressed(VK_F9))
  {
    _session.PlayAlone(Game::Scenario::LockedFight);
  }
  if (_window.WasKeyPressed(VK_F2))
  {
    _session.BeServer();
  }
  if (_window.WasKeyPressed(VK_F5))
  {
    _session.ChangeDelay(-1);
  }
  if (_window.WasKeyPressed(VK_F6))
  {
    _session.ChangeDelay(1);
  }
  if (_window.WasKeyPressed(VK_F7))
  {
    _session.ChangeLoss();
  }
  if (_window.WasKeyPressed(VK_F8))
  {
    _session.SwitchPrediction();
  }
}

/// Read-only art validation with the same window, textures and renderer as the game.
void PreviewArt(HINSTANCE _instance, std::wstring_view _arguments)
{
  Neuron::Window window(_instance, L"Outpost:Commander - MVP art preview");
  Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Hardware);
  Neuron::SceneTarget scene(graphics.Device());
  Neuron::Presenter presenter(graphics, window.Handle(), scene);
  const Game::GameTextures textures = Game::LoadGameTextures(ModuleDirectory(_instance) / L"Assets" / L"Textures");
  Neuron::SpriteRenderer sprites(graphics, textures.images, textures.palette);
  Game::BattleView view(textures);

  std::wistringstream options{std::wstring(_arguments)};
  std::wstring requestedTexture;
  std::uint32_t slice = 0;
  std::wstring lighting;
  options >> requestedTexture >> slice >> lighting;
  bool showLineup = requestedTexture.empty();
  bool lightsOn = lighting == L"lit";
  std::size_t selected = static_cast<std::size_t>(Game::TextureId::Wren);
  if (!showLineup)
  {
    for (std::size_t i = 0; i < Game::TEXTURE_COUNT; ++i)
    {
      const auto texture = static_cast<Game::TextureId>(i);
      const std::string_view name = Game::DescribeTexture(texture).name;
      if (requestedTexture == std::wstring(name.begin(), name.end()))
      {
        selected = i;
        break;
      }
    }
  }
  bool isAnimating = false;
  float frameAge = 0.0F;
  auto previous = std::chrono::steady_clock::now();
  while (window.ProcessMessages())
  {
    const auto now = std::chrono::steady_clock::now();
    frameAge += std::chrono::duration<float>(now - previous).count();
    previous = now;
    if (window.IsMinimized())
    {
      Sleep(5);
      continue;
    }
    if (window.WasKeyPressed(VK_ESCAPE))
    {
      window.Close();
      continue;
    }
    if (window.WasKeyPressed(VK_HOME))
    {
      showLineup = true;
    }
    if (window.WasKeyPressed(VK_UP) || window.WasKeyPressed(VK_DOWN))
    {
      selected = (selected + (window.WasKeyPressed(VK_DOWN) ? 1 : Game::TEXTURE_COUNT - 1)) % Game::TEXTURE_COUNT;
      slice = 0;
      showLineup = false;
    }
    const auto texture = static_cast<Game::TextureId>(selected);
    const std::uint32_t count = Game::DescribeTexture(texture).sliceCount;
    slice %= count;
    if (window.WasKeyPressed(VK_LEFT) || window.WasKeyPressed(VK_RIGHT))
    {
      slice = (slice + (window.WasKeyPressed(VK_RIGHT) ? 1 : count - 1)) % count;
      showLineup = false;
    }
    if (window.WasKeyPressed(VK_SPACE))
    {
      isAnimating = !isAnimating;
    }
    constexpr float ANIMATION_STEP_SECONDS = 0.16F;
    if (isAnimating && !showLineup && frameAge >= ANIMATION_STEP_SECONDS)
    {
      slice = (slice + 1) % count;
      frameAge = 0.0F;
    }
    if (window.WasKeyPressed('L'))
    {
      lightsOn = !lightsOn;
    }
    presenter.Resize(window.WidthPixels(), window.HeightPixels());
    const std::uint32_t slot = graphics.FrameSlot();
    ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
    scene.Begin(commands);
    const std::span<const Neuron::Sprite> frame =
      showLineup ? view.BuildArtLineup(lightsOn) : view.BuildArtPreview(texture, slice, lightsOn);
    sprites.Draw(commands, slot, frame, view.Lights());
    scene.End(commands);
    presenter.Draw(commands);
    graphics.EndFrame();
    presenter.Present();
  }
  graphics.WaitUntilIdle();
}

void Play(HINSTANCE _instance)
{
  Neuron::Window window(_instance, L"Outpost:Commander - salvage test");
  Neuron::GraphicsDevice graphics(Neuron::AdapterKind::Hardware);
  Neuron::SceneTarget scene(graphics.Device());
  Neuron::Presenter presenter(graphics, window.Handle(), scene);
  const std::filesystem::path assets = ModuleDirectory(_instance) / L"Assets";
  const Game::GameTextures textures = Game::LoadGameTextures(assets / L"Textures");
  Neuron::SpriteRenderer sprites(graphics, textures.images, textures.palette);
  Neuron::SoundEngine soundEngine(Game::LoadGameSounds(assets / L"Audio.json"));

  Session session;
  Game::BattleView view(textures);
  Game::BattleSounds sounds;
  Game::TargetLock lock;
  Game::Helm helm;
  Game::Selection selection;
  float leavingSeconds = 0.0F;   // As long as this lasts, a second Esc closes the game.
  Game::BattleSnapshot snapshot; // As it was drawn last, because that is what the commander answers to.
  Game::BattleCommand command;
  std::string address = "127.0.0.1"; // This computer, for two copies on one desk.
  bool isTyping = false;
  auto previous = std::chrono::steady_clock::now();
  while (window.ProcessMessages())
  {
    const auto now = std::chrono::steady_clock::now();
    const float frameSeconds = std::chrono::duration<float>(now - previous).count();
    previous = now;
    if (window.IsMinimized())
    {
      // The others go on.
      const Game::BattleCommand nothing;
      command = nothing;
      session.Advance(frameSeconds, command, nothing);
      soundEngine.Suspend();
      Sleep(5);
      continue;
    }

    ChangeSession(window, session);
    const DirectX::XMINT2 mousePixel = ScenePixelBelowMouse(window);
    Game::BattleCommand held;
    held.aimPosition = view.WorldBelow(mousePixel);
    std::vector<std::string> notes;
    leavingSeconds = std::max(0.0F, leavingSeconds - frameSeconds);
    const bool isLocked = snapshot.scenario == Game::Scenario::LockedFight;
    helm.Step(snapshot, {.switchesGuns = !isTyping && window.WasKeyPressed('Q'),
                         .holdsRight = !isTyping && window.IsKeyDown(VK_RBUTTON),
                         .keys = isTyping ? Game::FlightInput{} : ReadInput(window),
                         .wantsHeavyShot = !isTyping && window.WasKeyPressed('1'),
                         .targetIndex = selection.ContactIndex(),
                         .mousePlace = held.aimPosition});
    if (isTyping)
    {
      held.aimPosition = helm.AimPosition();
      TypeAddress(window, address);
      command = held;
      notes.push_back(std::format("JOIN {}_   ENTER, OR ESC", address));
      if (window.WasKeyPressed(VK_RETURN))
      {
        session.Join(address);
      }
      isTyping = !window.WasKeyPressed(VK_RETURN) && !window.WasKeyPressed(VK_ESCAPE);
    }
    else
    {
      if (isLocked)
      {
        selection.Clear();
        held = ReadHeldLocked(window, held.aimPosition, snapshot, lock);
        AddPressesLocked(window, held, command);
      }
      else
      {
        lock.Release();
        Game::SelectionInput wish{.wantsNext = window.WasKeyPressed(VK_TAB), .wantsCloserLook = window.WasKeyPressed('C')};
        wish.wantsNearest = helm.IsMouseFree() && helm.AreGunsLive() && window.WasKeyPressed('Q');
        if (helm.IsMouseFree() && window.WasKeyPressed(VK_LBUTTON))
        {
          wish.clickPlace = view.PlaceClicked(mousePixel);
        }
        selection.Step(snapshot, wish);
        held = ReadHeld(window, helm, selection);
        AddPresses(window, helm, held, command);
      }
      isTyping = window.WasKeyPressed(VK_F3);
      if (window.WasKeyPressed(VK_ESCAPE))
      {
        constexpr float DOUBT_SECONDS = 3.0F;
        if (selection.Kind() != Game::SelectedKind::Nothing)
        {
          selection.Clear();
        }
        else if (leavingSeconds > 0.0F)
        {
          window.Close();
        }
        else
        {
          leavingSeconds = DOUBT_SECONDS;
        }
      }
    }
    if (leavingSeconds > 0.0F)
    {
      notes.emplace_back("Esc again leaves the game");
    }
    session.Advance(frameSeconds, command, held);
    snapshot = session.Picture(frameSeconds);
    std::ranges::move(session.Notes(), std::back_inserter(notes));
    view.SetNotes(std::move(notes));

    soundEngine.Play(sounds.Listen(snapshot, frameSeconds), Game::BattleSounds::ListenerOf(snapshot), frameSeconds);
    presenter.Resize(window.WidthPixels(), window.HeightPixels());
    view.SetLock(lock.Index());
    view.SetHelm(helm.AreGunsLive(), helm.IsSteering(), selection);
    view.Follow(snapshot, mousePixel, frameSeconds);
    const std::uint32_t slot = graphics.FrameSlot();
    ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
    scene.Begin(commands);
    const std::span<const Neuron::Sprite> frame = view.Build(snapshot, mousePixel);
    sprites.Draw(commands, slot, frame, view.Lights());
    scene.End(commands);
    presenter.Draw(commands);
    graphics.EndFrame();
    presenter.Present();
  }
  graphics.WaitUntilIdle(); // Everything above dies here, and the GPU may still be reading it.
}

} // namespace

int WINAPI wWinMain(_In_ HINSTANCE _instance, _In_opt_ HINSTANCE /*_previous*/, _In_ PWSTR _commandLine, _In_ int /*_showCommand*/)
{
  try
  {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    // For XAudio2. It is never undone, because the thread ends together with the program.
    Neuron::ThrowIfFailed(CoInitializeEx(nullptr, COINIT_MULTITHREADED), "Starting COM");
    constexpr std::wstring_view ART_PREVIEW = L"--art-preview";
    const std::wstring_view command(_commandLine);
    if (command.starts_with(ART_PREVIEW))
    {
      PreviewArt(_instance, command.substr(ART_PREVIEW.size()));
    }
    else
    {
      Play(_instance);
    }
    return 0;
  }
  catch (const std::exception& error)
  {
    MessageBoxA(nullptr, error.what(), "Outpost:Commander", MB_OK | MB_ICONERROR);
    return 1;
  }
}
