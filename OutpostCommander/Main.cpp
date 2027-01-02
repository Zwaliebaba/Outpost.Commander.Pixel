#include "pch.h"

#include "AccountFlow.h"
#include "AccountView.h"
#include "BattleSounds.h"
#include "CommanderFile.h"
#include "ConnectionView.h"
#include "FightLog.h"
#include "GameSounds.h"
#include "GameTexts.h"
#include "GameTextures.h"
#include "HangarView.h"
#include "Helm.h"
#include "LogFile.h"
#include "MapFile.h"
#include "MapView.h"
#include "Selection.h"
#include "ServerProgram.h"
#include "Session.h"
#include "SoundEngine.h"
#include "StationView.h"
#include "StoryFile.h"

#include <filesystem>
#include <format>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace Neuron;
using namespace Game;
using namespace DirectX;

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

  FlightInput ReadInput(const Window& _window) noexcept
  {
    FlightInput input;
    input.thrust = _window.IsKeyDown('W') || _window.IsKeyDown(VK_UP);
    input.brake = _window.IsKeyDown('S') || _window.IsKeyDown(VK_DOWN);
    input.slideLeft = _window.IsKeyDown('A') || _window.IsKeyDown(VK_LEFT);
    input.slideRight = _window.IsKeyDown('D') || _window.IsKeyDown(VK_RIGHT);
    return input;
  }

  /// The pixel of the scene below the mouse.
  XMINT2 ScenePixelBelowMouse(const Window& _window) noexcept
  {
    const ScenePlacement placement = PlaceScene(_window.WidthPixels(), _window.HeightPixels());
    const XMINT2& mouse = _window.MousePosition();
    const auto width = static_cast<std::int32_t>(SCENE_WIDTH_PIXELS);
    const auto height = static_cast<std::int32_t>(SCENE_HEIGHT_PIXELS);
    return {std::clamp((mouse.x - placement.x) / placement.scale, 0, width - 1),
            std::clamp((mouse.y - placement.y) / placement.scale, 0, height - 1)};
  }

  /// The keys of the action bar. 1 is not among them: it switches the attack on and off, and the cannon does the rest.
  constexpr std::array<std::pair<std::uint8_t, Ability>, 4> ABILITY_KEYS{{
    {'2', Ability::Lance},
    {'3', Ability::Burner},
    {'4', Ability::Vent},
    {'E', Ability::Jam},
  }};

  /// What is held down, without what was pressed only once.
  BattleCommand ReadHeld(const Window& _window, const Helm& _helm, const Selection& _selection) noexcept
  {
    BattleCommand command;
    command.input = _helm.InputFrom(ReadInput(_window), false);
    command.aimPosition = _helm.AimPosition();
    command.fire = _helm.IsAttacking();
    command.targetIndex = _selection.ContactIndex();
    command.isConsidering = _selection.IsConsidering();
    command.work = _window.IsKeyDown('F');
    return command;
  }

  /// What is held now, on top of what was pressed since the last tick.
  void AddPresses(const Window& _window, const Helm& _helm, const BattleCommand& _held, BattleCommand& _command) noexcept
  {
    _command.aimPosition = _held.aimPosition;
    _command.targetIndex = _held.targetIndex;
    _command.isConsidering = _held.isConsidering;
    _command.fire = _held.fire;
    for (const auto& [key, ability] : ABILITY_KEYS)
    {
      _command.pressedAbility = _window.WasKeyPressed(key) ? ability : _command.pressedAbility;
    }
    _command.burst = _command.burst || _window.WasKeyPressed(VK_SPACE);
    _command.input = _command.burst ? _helm.InputFrom(ReadInput(_window), true) : _held.input;
    _command.work = _command.work || _held.work || _window.WasKeyPressed('F'); // A tap shorter than a frame lets go of the cable too.
    _command.drop = _command.drop || _window.WasKeyPressed('G');
    _command.restart = _command.restart || _window.WasKeyPressed('R');
    _command.callsRaider = _command.callsRaider || _window.WasKeyPressed('T');
  }

  /// The station. In the hangar Up chooses, and Esc only goes back into the station.
  bool WantsToLeave(const Window& _window) noexcept
  {
    return _window.WasKeyPressed('W') || _window.WasKeyPressed(VK_UP) || _window.WasKeyPressed(VK_ESCAPE);
  }

  /// In the station nobody flies. What was chosen there waits until a tick has heard it.
  void AddStationWish(const StoryCommand& _wish, bool _isLeaving, BattleCommand& _command) noexcept
  {
    StoryCommand story = _wish.action != StoryAction::None ? _wish : _command.story;
    story.action = _isLeaving ? StoryAction::Leave : story.action;
    _command = {};
    _command.story = story;
  }

  HangarInput ReadHangarInput(const Window& _window, const XMINT2& _mousePixel, float _frameSeconds) noexcept
  {
    HangarInput input;
    input.goesUp = _window.WasKeyPressed(VK_UP);
    input.goesDown = _window.WasKeyPressed(VK_DOWN);
    input.confirms = _window.WasKeyPressed(VK_RETURN);
    input.leaves = _window.WasKeyPressed(VK_ESCAPE) || _window.WasKeyPressed('W');
    if (_window.WasKeyPressed(VK_LBUTTON))
    {
      input.clickPixel = _mousePixel;
    }
    input.frameSeconds = _frameSeconds;
    return input;
  }

  /// Every key that went down in this frame, for the log. Also those that do nothing, because then somebody expected something of them.
  std::string PressedKeys(const Window& _window)
  {
    constexpr std::array<std::pair<int, std::string_view>, 10> NAMES{{{VK_LBUTTON, "Click"},
                                                                      {VK_RBUTTON, "Right click"},
                                                                      {VK_TAB, "Tab"},
                                                                      {VK_SPACE, "Space"},
                                                                      {VK_ESCAPE, "Esc"},
                                                                      {VK_RETURN, "Enter"},
                                                                      {VK_UP, "Up"},
                                                                      {VK_DOWN, "Down"},
                                                                      {VK_LEFT, "Left"},
                                                                      {VK_RIGHT, "Right"}}};
    std::string text;
    for (int key = 0; key < 256; ++key)
    {
      if (!_window.WasKeyPressed(static_cast<std::uint8_t>(key)))
      {
        continue;
      }
      text += text.empty() ? "" : " ";
      const auto name = std::ranges::find(NAMES, key, &std::pair<int, std::string_view>::first);
      const bool isLetter = (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9');
      if (name != NAMES.end())
      {
        text += name->second;
      }
      else if (key >= VK_F1 && key <= VK_F24)
      {
        text += std::format("F{}", key - VK_F1 + 1);
      }
      else
      {
        text += isLetter ? std::string(1, static_cast<char>(key)) : std::format("key {}", key);
      }
    }
    return text;
  }

  std::string HeldKeys(const Window& _window)
  {
    const FlightInput input = ReadInput(_window);
    std::string text;
    text += input.thrust ? "W" : "";
    text += input.brake ? "S" : "";
    text += input.slideLeft ? "A" : "";
    text += input.slideRight ? "D" : "";
    text += _window.IsKeyDown(VK_RBUTTON) ? " mouse" : "";
    return text;
  }

  /// The keys of the account screen. Nothing of it goes into the log, because a recovery code is typed here.
  AccountInput ReadAccountInput(const Window& _window, const XMINT2& _mousePixel, bool _mayOpen)
  {
    AccountInput input{.toggles = _mayOpen && _window.WasKeyPressed(VK_RETURN),
                       .leaves = _window.WasKeyPressed(VK_ESCAPE),
                       .confirms = _window.WasKeyPressed(VK_RETURN),
                       .erases = _window.WasKeyPressed(VK_BACK)};
    for (int key = '0'; key <= 'Z'; ++key)
    {
      if ((key <= '9' || key >= 'A') && _window.WasKeyPressed(static_cast<std::uint8_t>(key)))
      {
        input.typed += static_cast<char>(key);
      }
    }
    for (int i = 0; i <= 9; ++i)
    {
      input.typed += _window.WasKeyPressed(static_cast<std::uint8_t>(VK_NUMPAD0 + i)) ? std::string(1, static_cast<char>('0' + i)) : "";
    }
    input.typed += _window.WasKeyPressed(VK_SPACE) ? " " : "";
    if (_window.WasKeyPressed(VK_LBUTTON))
    {
      input.clickPixel = _mousePixel;
    }
    return input;
  }

  /// The function keys for tests: only the fight and back, and how bad the connection is.
  void ChangeSession(const Window& _window, Session& _session)
  {
    if (_window.WasKeyPressed(VK_F10) && _session.IsOnServer())
    {
      _session.PlayFightOnly(); // To test the fight without the way to it.
    }
    else if (_window.WasKeyPressed(VK_F10))
    {
      _session.Connect();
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
    Window window(_instance, L"Outpost:Commander - MVP art preview");
    GraphicsDevice graphics(AdapterKind::Hardware);
    SceneTarget scene(graphics.Device());
    Presenter presenter(graphics, window.Handle(), scene);
    const GameTextures textures = LoadGameTextures(ModuleDirectory(_instance) / L"Assets" / L"Textures");
    SpriteRenderer sprites(graphics, textures.images, textures.palette);
    BattleView view(textures);

    std::wistringstream options{std::wstring(_arguments)};
    std::wstring requestedTexture;
    std::uint32_t slice = 0;
    std::wstring lighting;
    options >> requestedTexture >> slice >> lighting;
    bool showLineup = requestedTexture.empty();
    bool lightsOn = lighting == L"lit";
    std::size_t selected = static_cast<std::size_t>(TextureId::Wren);
    if (!showLineup)
    {
      for (std::size_t i = 0; i < TEXTURE_COUNT; ++i)
      {
        const auto texture = static_cast<TextureId>(i);
        const std::string_view name = DescribeTexture(texture).name;
        if (requestedTexture == std::wstring(name.begin(), name.end()))
        {
          selected = i;
          break;
        }
      }
    }
    bool isAnimating = false;
    float animationSeconds = 0.0F;
    auto previous = std::chrono::steady_clock::now();
    while (window.ProcessMessages())
    {
      const auto now = std::chrono::steady_clock::now();
      if (isAnimating)
      {
        animationSeconds += std::chrono::duration<float>(now - previous).count();
      }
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
        selected = (selected + (window.WasKeyPressed(VK_DOWN) ? 1 : TEXTURE_COUNT - 1)) % TEXTURE_COUNT;
        slice = 0;
        animationSeconds = 0.0F;
        showLineup = false;
      }
      const auto texture = static_cast<TextureId>(selected);
      const std::uint32_t count = DescribeTexture(texture).sliceCount;
      slice %= count;
      if (window.WasKeyPressed(VK_LEFT) || window.WasKeyPressed(VK_RIGHT))
      {
        slice = (slice + (window.WasKeyPressed(VK_RIGHT) ? 1 : count - 1)) % count;
        animationSeconds = 0.0F;
        showLineup = false;
      }
      if (window.WasKeyPressed(VK_SPACE))
      {
        if (isAnimating)
        {
          slice = PreviewAnimationSlice(texture, slice, animationSeconds);
        }
        else
        {
          animationSeconds = 0.0F;
        }
        isAnimating = !isAnimating;
      }
      if (window.WasKeyPressed('L'))
      {
        lightsOn = !lightsOn;
      }
      presenter.Resize(window.WidthPixels(), window.HeightPixels());
      const std::uint32_t slot = graphics.FrameSlot();
      ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
      scene.Begin(commands);
      const std::uint32_t picture = isAnimating ? PreviewAnimationSlice(texture, slice, animationSeconds) : slice;
      const std::span<const Sprite> frame =
        showLineup ? view.BuildArtLineup(lightsOn) : view.BuildArtPreview(texture, picture, lightsOn, animationSeconds);
      sprites.Draw(commands, slot, frame, view.Lights());
      scene.End(commands);
      presenter.Draw(commands);
      graphics.EndFrame();
      presenter.Present();
    }
    graphics.WaitUntilIdle();
  }

  /// What the command line of the game can say.
  struct Options
  {
    std::string address{SERVER_ADDRESS};
#ifdef _DEBUG
    bool hasTestKeys = true;
#else
    bool hasTestKeys = false; // F4 wipes a commander, and nobody who only plays needs the others.
#endif
  };

  Options ReadOptions(std::wstring_view _commandLine)
  {
    Options options;
    std::istringstream words(winrt::to_string(_commandLine));
    for (std::string word; words >> word;)
    {
      if (word == SERVER_OPTION)
      {
        words >> options.address;
      }
      options.hasTestKeys = options.hasTestKeys || word == "--test-keys";
    }
    return options;
  }

  void Play(HINSTANCE _instance, const Options& _options)
  {
    Window window(_instance, L"Outpost:Commander - salvage test");
    GraphicsDevice graphics(AdapterKind::Hardware);
    SceneTarget scene(graphics.Device());
    Presenter presenter(graphics, window.Handle(), scene);
    const std::filesystem::path assets = ModuleDirectory(_instance) / L"Assets";
    UseTexts(LoadGameTexts(assets / L"Texts" / L"en.json"));
    const GameTextures textures = LoadGameTextures(assets / L"Textures");
    SpriteRenderer sprites(graphics, textures.images, textures.palette);
    SoundEngine soundEngine(LoadGameSounds(assets / L"Audio.json"));

    LogFile logFile;
    FightLog log;
    CommanderFile commanderFile;
    if (commanderFile.IsStartingOver())
    {
      log.Note("NOTE     What the crew had learned could not be read. It is kept beside this file, and a new commander begins");
    }
    StoryFile storyFile;
    if (storyFile.IsStartingOver())
    {
      log.Note("NOTE     The story so far could not be read. It is kept beside this file, and the first evening begins again");
    }
    MapFile mapFile;
    ExploredRegion explored = mapFile.Loaded();
    Session session(ModuleDirectory(_instance) / L"OutpostServer.exe", _options.address, commanderFile.Loaded(), storyFile.Loaded());
    BattleView view(textures);
    StationView station(textures);
    MapView map(textures);
    BattleSounds sounds;
    Helm helm;
    Selection selection;
    HangarView hangar;
    AccountView account(textures);
    ConnectionView connection(textures);
    AccountFlow accountFlow; // After the session, which it talks to.
    station.ShowHangar(hangar);
    float logNoteSeconds = 0.0F;      // As long as this lasts, it says where the log is.
    float leavingSeconds = 0.0F;      // As long as this lasts, a second Esc closes the game.
    float startingOverSeconds = 0.0F; // As long as this lasts, a second F4 begins everything again.
    BattleSnapshot snapshot;          // As it was drawn last, because that is what the commander answers to.
    BattleCommand command;
    float waitingSeconds = 0.0F;       // For the server. A short wait is not worth a word.
    std::span<const Sprite> gameFrame; // What the player saw of the game last.
    std::vector<Sprite> lastGameFrame; // The same, kept when the server goes away.
    bool hasLostGame = false;
    bool showsSkills = false;
    bool showsLocker = false;
    bool showsKeys = false;
    bool hasSeenMap = false;
    bool hasReadLetter = false;
    bool isKeyTaken = false; // By the letter, until somebody lets go of F.
    auto previous = std::chrono::steady_clock::now();
    while (window.ProcessMessages())
    {
      const auto now = std::chrono::steady_clock::now();
      const float frameSeconds = std::chrono::duration<float>(now - previous).count();
      previous = now;
      if (window.IsMinimized())
      {
        // The others go on.
        const BattleCommand nothing;
        command = nothing;
        session.Advance(frameSeconds, command, nothing);
        soundEngine.Suspend();
        Sleep(5);
        continue;
      }

      if (_options.hasTestKeys)
      {
        ChangeSession(window, session);
      }
      startingOverSeconds = std::max(0.0F, startingOverSeconds - frameSeconds);
      if (_options.hasTestKeys && session.IsReady() && window.WasKeyPressed(VK_F4))
      {
        constexpr float DOUBT_SECONDS = 3.0F;
        if (startingOverSeconds > 0.0F)
        {
          if (session.OwnsFiles())
          {
            commanderFile.Finish(session.Record());
            commanderFile.PutAside();
            storyFile.Keep(session.Known());
            storyFile.PutAside();
            mapFile.Finish(explored);
            mapFile.PutAside();
          }
          explored = {};
          session.StartOver();
        }
        startingOverSeconds = startingOverSeconds > 0.0F ? 0.0F : DOUBT_SECONDS;
      }
      const XMINT2 mousePixel = ScenePixelBelowMouse(window);
      const bool wasInAccount = account.IsOpen();
      const bool mayOpenAccount = leavingSeconds > 0.0F && session.IsReady() && session.IsOnServer(); // Esc, and then Enter.
      const AccountWish accountWish = account.Step(ReadAccountInput(window, mousePixel, mayOpenAccount));
      accountFlow.Start(accountWish, account, session);
      if (accountWish.kind == AccountWish::Kind::Quit)
      {
        window.Close();
      }
      const bool isInAccount = wasInAccount || account.IsOpen();                         // The key that closes it does nothing else.
      MapInput mapInput{.closes = isInAccount || startingOverSeconds > 0.0F};            // What is asked then has to be seen.
      const std::string pressedKeys = isInAccount ? std::string{} : PressedKeys(window); // Never what somebody types.
      BattleCommand held;
      held.aimPosition = view.WorldBelow(mousePixel);
      std::vector<std::string> notes;
      leavingSeconds = isInAccount ? 0.0F : std::max(0.0F, leavingSeconds - frameSeconds);
      const bool wasInHangar = hangar.IsOpen();
      const bool isAway = isInAccount || snapshot.isDocked; // In the station no key flies or fights.
      const bool usesWeapon = !isAway && (window.WasKeyPressed('2') || window.WasKeyPressed('3'));
      helm.Step(snapshot, {.switchesAttack = !isAway && window.WasKeyPressed('1'),
                           .usesWeapon = usesWeapon,
                           .holdsRight = !isAway && window.IsKeyDown(VK_RBUTTON),
                           .keys = isAway ? FlightInput{} : ReadInput(window),
                           .targetIndex = selection.ContactIndex(),
                           .mousePlace = held.aimPosition});
      const bool isInScene = snapshot.isDocked && Game::StationView::IsScene(snapshot.story); // There every way out goes on.
      const bool isFree = !isInAccount && !wasInHangar;
      const StoryCommand wish =
        station.Step(snapshot, mousePixel, isFree && window.WasKeyPressed(VK_LBUTTON), isFree && isInScene && WantsToLeave(window));
      if (isInAccount)
      {
        held = {};
        const std::uint8_t waiting = command.changedFind; // No tick may have heard them yet.
        const StoryCommand story = command.story;
        command = {};
        command.changedFind = waiting;
        command.story = story;
      }
      else if (snapshot.isDocked)
      {
        held = {};
        showsSkills = false;
        showsKeys = false;
        const std::uint8_t waiting = command.changedFind; // No tick may have heard it yet.
        const std::uint8_t changed =
          hangar.Step(snapshot, hangar.IsOpen() ? ReadHangarInput(window, mousePixel, frameSeconds) : HangarInput{});
        AddStationWish(wish, !isInScene && (wasInHangar ? window.WasKeyPressed('W') : WantsToLeave(window)), command);
        command.changedFind = changed != NO_FIND ? changed : waiting;
        if (!wasInHangar && (station.WantsFitting() || (window.WasKeyPressed('H') && Game::StationView::CanFit(snapshot.story))))
        {
          hangar.Open(station.Brought());
        }
      }
      else
      {
        static_cast<void>(hangar.Step(snapshot, {})); // Nobody is in there now.
        // Whoever wants to fight and has selected nobody means the nearest one.
        SelectionInput choice{.wantsNext = window.WasKeyPressed(VK_TAB),
                              .wantsNearest =
                                usesWeapon || window.WasKeyPressed('1') || window.WasKeyPressed('E') || window.WasKeyPressed('T'),
                              .wantsCloserLook = window.WasKeyPressed('C')};
        if (window.WasKeyPressed(VK_LBUTTON) && !map.IsOpen())
        {
          choice.clickPlace = view.PlaceClicked(mousePixel);
        }
        selection.Step(snapshot, choice);
        if (choice.wantsNearest && selection.ContactIndex() == NO_TARGET)
        {
          view.SayNobodyIsThere();
        }
        held = ReadHeld(window, helm, selection);
        AddPresses(window, helm, held, command);
        const bool isLetterOpen = IsLetterShown(snapshot) && !hasReadLetter;
        isKeyTaken = (isKeyTaken && window.IsKeyDown('F')) || (isLetterOpen && window.WasKeyPressed('F'));
        hasReadLetter = StepOf(snapshot.story) == StoryStep::ReadLetter && (hasReadLetter || isKeyTaken);
        if (isLetterOpen || isKeyTaken)
        {
          held.work = false;
          command.work = false;
        }
        mapInput.toggles = window.WasKeyPressed('M');
        // Each of them is on the screen below it.
        mapInput.closes = mapInput.closes || window.WasKeyPressed('K') || window.WasKeyPressed('I') || window.WasKeyPressed('H');
        showsSkills = window.WasKeyPressed('K') ? !showsSkills : showsSkills;
        showsLocker = window.WasKeyPressed('I') ? !showsLocker && snapshot.story.IsGiven() : showsLocker; // There are no parts before.
        showsKeys = window.WasKeyPressed('H') ? !showsKeys : showsKeys;
        if (window.WasKeyPressed(VK_ESCAPE))
        {
          constexpr float DOUBT_SECONDS = 3.0F;
          if (map.IsOpen())
          {
            mapInput.closes = true;
          }
          else if (showsKeys)
          {
            showsKeys = false;
          }
          else if (showsSkills)
          {
            showsSkills = false;
          }
          else if (showsLocker)
          {
            showsLocker = false;
          }
          else if (selection.Kind() != SelectedKind::Nothing)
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
      if (startingOverSeconds > 0.0F)
      {
        notes.emplace_back(TextOf(TextId::NoteStartOver));
      }
      if (leavingSeconds > 0.0F)
      {
        notes.emplace_back(TextOf(TextId::NoteLeave));
      }
      session.Advance(frameSeconds, command, held);
      accountFlow.Step(account, session, window.Handle(), frameSeconds);
      constexpr float SHORT_WAIT_SECONDS = 1.0F;
      const std::optional<TextId> trouble = session.Trouble();
      waitingSeconds = trouble.has_value() ? waitingSeconds + frameSeconds : 0.0F;
      if (session.HasLostGame() && !std::exchange(hasLostGame, true))
      {
        lastGameFrame.assign(gameFrame.begin(), gameFrame.end());
      }
      hasLostGame = session.HasLostGame();
      const bool saysTrouble = trouble.has_value() && (hasLostGame || waitingSeconds > SHORT_WAIT_SECONDS);
      if (saysTrouble)
      {
        const std::optional<ConnectionKey> clicked =
          window.WasKeyPressed(VK_LBUTTON) ? connection.KeyAt(mousePixel) : std::optional<ConnectionKey>{};
        if (window.WasKeyPressed(VK_RETURN) || clicked == ConnectionKey::TryNow)
        {
          session.Connect();
        }
        if (window.WasKeyPressed('L') || clicked == ConnectionKey::ShowLog)
        {
          logFile.Show();
        }
        if (window.WasKeyPressed(VK_ESCAPE) || clicked == ConnectionKey::Close)
        {
          window.Close();
        }
      }
      snapshot = session.Picture(frameSeconds);
      if (session.OwnsFiles())
      {
        commanderFile.Keep(session.Record());
        storyFile.Keep(session.Known());
      }
      if (session.IsReady())
      {
        map.Step(snapshot, mapInput);
        hasSeenMap = hasSeenMap || map.IsOpen();
        explored.Step(snapshot);
      }
      if (session.OwnsFiles())
      {
        mapFile.Keep(explored, frameSeconds);
      }
      std::ranges::move(session.Notes(), std::back_inserter(notes));
      for (const std::string& news : session.TakeNews())
      {
        log.Note("SERVER   " + news);
      }
      log.Step(snapshot, {.pressed = pressedKeys,
                          .held = HeldKeys(window),
                          .targetIndex = selection.ContactIndex(),
                          .isAttacking = helm.IsAttacking(),
                          .frameSeconds = frameSeconds});
      if (window.WasKeyPressed(VK_F9))
      {
        log.Summarize();
      }
      logFile.Write(log.TakeLines());
      if (window.WasKeyPressed(VK_F9))
      {
        logFile.Show();
        constexpr float TOLD_SECONDS = 6.0F;
        logNoteSeconds = TOLD_SECONDS;
      }
      if (logNoteSeconds > 0.0F)
      {
        logNoteSeconds -= frameSeconds;
        notes.emplace_back(TextOf(logFile.IsOpen() ? TextId::NoteLog : TextId::NoteNoLog));
      }
      view.SetNotes(std::move(notes));

      soundEngine.Play(sounds.Listen(snapshot, frameSeconds), BattleSounds::ListenerOf(snapshot), frameSeconds);
      presenter.Resize(window.WidthPixels(), window.HeightPixels());
      view.SetLessMotion(!window.HasAnimations());
      connection.SetLessMotion(!window.HasAnimations());
      view.SetHelm(helm.IsAttacking(), helm.IsSteering(), selection);
      view.ShowSkills(showsSkills);
      view.ShowLocker(showsLocker);
      view.ShowKeys(showsKeys, _options.hasTestKeys);
      view.NoteMap(hasSeenMap);
      view.NoteLetter(hasReadLetter);
      view.Follow(snapshot, mousePixel, frameSeconds);
      const std::uint32_t slot = graphics.FrameSlot();
      ID3D12GraphicsCommandList* commands = graphics.BeginFrame();
      scene.Begin(commands);
      std::span<const Sprite> frame;
      if (account.IsOpen())
      {
        frame = account.Build(mousePixel);
      }
      else if (!session.IsReady())
      {
        const std::span<const Sprite> behind = hasLostGame ? std::span<const Sprite>(lastGameFrame) : std::span<const Sprite>{};
        frame = saysTrouble ? connection.Build(session.Connection(), behind, mousePixel, frameSeconds) : view.BuildBlank();
      }
      else
      {
        frame = snapshot.isDocked ? station.Build(snapshot, mousePixel) : view.Build(snapshot, mousePixel);
        frame = map.IsOpen() ? map.Build(snapshot, explored, mousePixel) : frame;
        gameFrame = frame;
        frame = session.SilentFraction() > 0.0F ? connection.BuildWarning(frame, session.SilentFraction()) : frame;
      }
      sprites.Draw(commands, slot, frame,
                   !session.IsReady() || snapshot.isDocked || map.IsOpen() || account.IsOpen() ? std::span<const Light>{} : view.Lights());
      scene.End(commands);
      presenter.Draw(commands);
      graphics.EndFrame();
      presenter.Present();
    }
    if (session.OwnsFiles())
    {
      commanderFile.Finish(session.Record());
      mapFile.Finish(explored);
    }
    log.Summarize();
    logFile.Write(log.TakeLines());
    graphics.WaitUntilIdle(); // Everything above dies here, and the GPU may still be reading it.
  }

  /// Where the last failed HRESULT was thrown. check_hresult names no step, so this goes into the message in its place.
  struct FailurePlace
  {
    const char* file = "";
    std::uint32_t line = 0;
  };
  thread_local FailurePlace g_failurePlace;

  /// C++/WinRT calls this for every winrt::hresult_error, before it is thrown.
  void __stdcall RememberFailure(std::uint32_t _line, const char* _file, const char* /*_function*/, void* /*_returnAddress*/,
                                 winrt::hresult /*_result*/) noexcept
  {
    g_failurePlace = {.file = _file != nullptr ? _file : "", .line = _line};
  }

} // namespace

int WINAPI wWinMain(_In_ HINSTANCE _instance, _In_opt_ HINSTANCE /*_previous*/, _In_ PWSTR _commandLine, _In_ int /*_showCommand*/)
{
#ifdef _DEBUG
  _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

  winrt_throw_hresult_handler = &RememberFailure;
  try
  {
    if (!XMVerifyCPUSupport())
      throw std::runtime_error("CPU does not support the right technology");

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // For XAudio2. It is never undone, because the thread ends together with the program.
    winrt::init_apartment();
    constexpr std::wstring_view ART_PREVIEW = L"--art-preview";
    const std::wstring_view command(_commandLine);
    if (command.starts_with(ART_PREVIEW))
    {
      PreviewArt(_instance, command.substr(ART_PREVIEW.size()));
    }
    else
    {
      Play(_instance, ReadOptions(command));
    }
    return 0;
  }
  catch (const winrt::hresult_error& error) // Not a std::exception.
  {
    const std::wstring text =
      std::format(L"{}\n\n0x{:08X}, {} line {}", std::wstring_view(error.message()), static_cast<std::uint32_t>(error.code().value),
                  std::filesystem::path(g_failurePlace.file).filename().wstring(), g_failurePlace.line);
    MessageBoxW(nullptr, text.c_str(), L"Outpost:Commander", MB_OK | MB_ICONERROR);
    return 1;
  }
  catch (const std::exception& error)
  {
    MessageBoxA(nullptr, error.what(), "Outpost:Commander", MB_OK | MB_ICONERROR);
    return 1;
  }
}
