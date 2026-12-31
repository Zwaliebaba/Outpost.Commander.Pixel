#include "pch.h"

#include "BattleSounds.h"
#include "FrameCapture.h"
#include "GameSounds.h"
#include "SoundSpace.h"

#include <filesystem>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameAppTests
{

namespace
{

using Game::SoundId;

constexpr float FRAME_SECONDS = 1.0F / 60.0F;

std::size_t CountOf(std::span<const Neuron::SoundCue> _cues, SoundId _sound)
{
  return static_cast<std::size_t>(std::ranges::count(_cues, static_cast<std::uint32_t>(_sound), &Neuron::SoundCue::soundIndex));
}

/// A fight in which nothing happens, one frame after another.
void LetTimePass(Game::BattleSnapshot& _state)
{
  _state.ship.sinceShotSeconds += FRAME_SECONDS;
  _state.ship.sinceBurstSeconds += FRAME_SECONDS;
  _state.ship.sinceHurtSeconds += FRAME_SECONDS;
  for (Game::Shot& shot : _state.shots)
  {
    shot.ageSeconds += FRAME_SECONDS;
    shot.position.x += shot.velocity.x * FRAME_SECONDS;
    shot.position.y += shot.velocity.y * FRAME_SECONDS;
  }
  for (Game::Burst& burst : _state.bursts)
  {
    burst.ageSeconds += FRAME_SECONDS;
  }
}

Game::BattleSnapshot QuietFight()
{
  Game::BattleSnapshot state;
  state.outcome = Game::Outcome::Fighting;
  state.ship.flight.position = {200.0F, 100.0F};
  return state;
}

} // namespace

TEST_CLASS(BattleSoundsTests)
{
public:
  TEST_METHOD(AVolleyWithoutAMarkIsHeardOnce)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    state.scenario = Game::Scenario::LockedFight;
    state.contacts[1].kind = Game::RaiderKind::Lurker;
    state.contacts[1].state = Game::ContactState::Seen;
    static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    std::size_t warningCount = 0;
    for (int frame = 1; frame < 30; ++frame)
    {
      LetTimePass(state);
      state.contacts[1].castFraction = static_cast<float>(frame) / 30.0F;
      warningCount += CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::AttackWarning);
    }
    Assert::AreEqual(std::size_t{1}, warningCount);
  }

  TEST_METHOD(EveryShotOfTheActionBarHasItsOwnSound)
  {
    for (const auto& [ability, sound] :
         {std::pair{Game::Ability::Cannon, SoundId::CannonShot}, std::pair{Game::Ability::Lance, SoundId::LanceShot},
          std::pair{Game::Ability::Burner, SoundId::MissileLaunch}})
    {
      Game::BattleSounds sounds;
      Game::BattleSnapshot state = QuietFight();
      state.scenario = Game::Scenario::LockedFight;
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.ship.sinceShotSeconds = 0.0F;
      state.ship.abilities.last = ability;
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), sound));
    }
  }

  TEST_METHOD(TakingAndFittingAFindAreHeardOnce)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    state.finds[1].state = Game::FindState::Carried;
    LetTimePass(state);
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Taken));
    LetTimePass(state);
    Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Taken));
    state.finds[1].state = Game::FindState::Fitted;
    LetTimePass(state);
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Fitted));
  }

  TEST_METHOD(TheSoundsOfTheGameLoad)
  {
    std::vector<wchar_t> modulePath(32768);
    const DWORD length = GetModuleFileNameW(NeuronClientTests::ThisLibrary(), modulePath.data(), static_cast<DWORD>(modulePath.size()));
    const std::filesystem::path directory = std::filesystem::path(std::wstring(modulePath.data(), length)).parent_path();
    const Neuron::SoundBank bank = Game::LoadGameSounds(directory / L"Assets" / L"Audio.json");
    Assert::AreEqual(Game::SOUND_COUNT, bank.sounds.size());
    Assert::AreEqual(std::string("SpaceBackground"), bank.sounds.front().name);
    Assert::AreEqual(std::string("Fitted"), bank.sounds.back().name);
  }

  TEST_METHOD(TheBackgroundIsAlwaysThere)
  {
    Game::BattleSounds sounds;
    const Game::BattleSnapshot state = QuietFight();
    for (int i = 0; i < 3; ++i)
    {
      const auto cues = sounds.Listen(state, FRAME_SECONDS);
      Assert::AreEqual(std::size_t{1}, cues.size());
      Assert::AreEqual(std::size_t{1}, CountOf(cues, SoundId::SpaceBackground));
    }
  }

  TEST_METHOD(EveryShotOfTheShipIsHeardOnce)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    state.ship.sinceShotSeconds = 0.0F;
    state.shots.push_back({.kind = Game::ShotKind::Cannon, .position = state.ship.flight.position, .velocity = {470.0F, 0.0F}});
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::CannonShot));
    for (int i = 0; i < 8; ++i)
    {
      LetTimePass(state);
      state.ship.sinceShotSeconds -= i == 4 ? 0.025F : 0.0F; // The server corrects the client a little.
      Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::CannonShot));
    }
    state.ship.sinceShotSeconds = 0.0F;
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::CannonShot));
  }

  TEST_METHOD(TheLanceHumsAndThenFires)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    state.ship.lanceSeconds = 0.5F;
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::LanceCharge));
    state.ship.lanceSeconds = 0.0F;
    state.ship.sinceShotSeconds = 0.0F;
    const auto cues = sounds.Listen(state, FRAME_SECONDS);
    Assert::AreEqual(std::size_t{0}, CountOf(cues, SoundId::LanceCharge));
    Assert::AreEqual(std::size_t{1}, CountOf(cues, SoundId::LanceShot));
    Assert::AreEqual(std::size_t{0}, CountOf(cues, SoundId::CannonShot));
  }

  TEST_METHOD(AShotOfARaiderIsHeardWhereItWasFired)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    // With a slow connection it is under way already when it is first seen.
    state.shots.push_back({.kind = Game::ShotKind::Raider, .position = {360.0F, 100.0F}, .velocity = {-300.0F, 0.0F}, .ageSeconds = 0.2F});
    const auto cues = sounds.Listen(state, FRAME_SECONDS);
    Assert::AreEqual(std::size_t{1}, CountOf(cues, SoundId::RaiderShot));
    Assert::AreEqual(420.0F, cues.back().position.x, 0.1F);
    for (int i = 0; i < 20; ++i)
    {
      LetTimePass(state);
      Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::RaiderShot));
    }
  }

  TEST_METHOD(AnExplosionIsHeardOnce)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    state.bursts.push_back({.position = {300.0F, 0.0F}, .radiusUnits = 30.0F});
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Explosion));
    LetTimePass(state);
    Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Explosion));
    // Another one at the same place is another one.
    state.bursts.push_back({.position = {300.0F, 0.0F}, .radiusUnits = 9.0F, .ageSeconds = 0.0F});
    for (int i = 0; i < 9; ++i)
    {
      LetTimePass(state);
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    }
    state.bursts.push_back({.position = {300.0F, 0.0F}, .radiusUnits = 9.0F, .ageSeconds = 0.0F});
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Impact));
  }

  TEST_METHOD(ARaiderIsHeardOnlyWhileItIsSeen)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    state.contacts[1] = {.kind = Game::RaiderKind::Lurker, .state = Game::ContactState::Seen, .isThrusting = true};
    Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Engine));
    state.contacts[1].state = Game::ContactState::Trace;
    Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Engine));
  }

  TEST_METHOD(RightOnTheScreenIsRightInTheEars)
  {
    const Neuron::SoundSpace stereo(SPEAKER_STEREO);
    const auto levelsOf = [&](const DirectX::XMFLOAT2& _burst)
    {
      Game::BattleSounds sounds;
      Game::BattleSnapshot state = QuietFight();
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.bursts.push_back({.position = _burst, .radiusUnits = 30.0F});
      const auto cues = sounds.Listen(state, FRAME_SECONDS);
      std::array<float, 2> levels{};
      stereo.FindLevels(Game::BattleSounds::ListenerOf(state), cues.back().position, 60.0F, 600.0F, levels);
      return levels;
    };
    // The ship is at (200, 100). Straight to the right on the screen is +X and -Y in the world.
    const std::array<float, 2> right = levelsOf({300.0F, 0.0F});
    Assert::IsTrue(right[1] > right[0] * 2.0F);
    const std::array<float, 2> left = levelsOf({100.0F, 200.0F});
    Assert::IsTrue(left[0] > left[1] * 2.0F);
  }

  TEST_METHOD(AHitIsHeardFromItsSide)
  {
    Game::BattleSounds sounds;
    Game::BattleSnapshot state = QuietFight();
    static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
    state.ship.sinceHurtSeconds = 0.0F;
    state.bursts.push_back({.position = {210.0F, 100.0F}, .radiusUnits = 9.0F});
    const auto cues = sounds.Listen(state, FRAME_SECONDS);
    const auto hit = std::ranges::find(cues, static_cast<std::uint32_t>(SoundId::ShipHit), &Neuron::SoundCue::soundIndex);
    Assert::IsTrue(hit != cues.end());
    Assert::AreEqual(260.0F, hit->position.x, 0.1F);
    Assert::AreEqual(-100.0F, hit->position.z, 0.1F);
  }
};

} // namespace GameAppTests
