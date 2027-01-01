#include "pch.h"

#include "BattleSounds.h"
#include "FrameCapture.h"
#include "GameSounds.h"
#include "SoundSpace.h"

#include <filesystem>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    constexpr float FRAME_SECONDS = 1.0F / 60.0F;

    std::size_t CountOf(std::span<const SoundCue> _cues, SoundId _sound)
    {
      return static_cast<std::size_t>(std::ranges::count(_cues, static_cast<std::uint32_t>(_sound), &SoundCue::soundIndex));
    }

    /// A fight in which nothing happens, one frame after another.
    void LetTimePass(BattleSnapshot& _state)
    {
      _state.ship.sinceShotSeconds += FRAME_SECONDS;
      _state.ship.sinceBurstSeconds += FRAME_SECONDS;
      _state.ship.sinceHurtSeconds += FRAME_SECONDS;
      for (Shot& shot : _state.shots)
      {
        shot.ageSeconds += FRAME_SECONDS;
        shot.position.x += shot.velocity.x * FRAME_SECONDS;
        shot.position.y += shot.velocity.y * FRAME_SECONDS;
      }
      for (Burst& burst : _state.bursts)
      {
        burst.ageSeconds += FRAME_SECONDS;
      }
    }

    BattleSnapshot QuietFight()
    {
      BattleSnapshot state;
      state.outcome = Outcome::Fighting;
      state.ship.flight.position = {200.0F, 100.0F};
      return state;
    }

  } // namespace

  TEST_CLASS(BattleSoundsTests)
  {
  public:
    TEST_METHOD(AVolleyWithoutAMarkIsHeardOnce)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      state.contacts[1].kind = RaiderKind::Lurker;
      state.contacts[1].state = ContactState::Seen;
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
      for (const auto& [ability, sound] : {std::pair{Ability::Cannon, SoundId::CannonShot}, std::pair{Ability::Lance, SoundId::LanceShot},
                                           std::pair{Ability::Burner, SoundId::BurnerLaunch}})
      {
        BattleSounds sounds;
        BattleSnapshot state = QuietFight();
        static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
        state.ship.sinceShotSeconds = 0.0F;
        state.ship.abilities.last = ability;
        Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), sound));
      }
    }

    TEST_METHOD(TakingAndFittingAFindAreHeardOnce)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.finds[1].state = FindState::Carried;
      LetTimePass(state);
      const auto taken = sounds.Listen(state, FRAME_SECONDS);
      Assert::AreEqual(std::size_t{1}, CountOf(taken, SoundId::Taken));
      Assert::AreEqual(std::size_t{1}, CountOf(taken, SoundId::Recovered));
      LetTimePass(state);
      const auto after = sounds.Listen(state, FRAME_SECONDS);
      Assert::AreEqual(std::size_t{0}, CountOf(after, SoundId::Taken));
      Assert::AreEqual(std::size_t{0}, CountOf(after, SoundId::Recovered));
      state.finds[2].state = FindState::Carried;
      LetTimePass(state);
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.finds[1].state = FindState::Stored; // Coming home has its own sound.
      state.finds[2].state = FindState::Stored;
      LetTimePass(state);
      Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Fitted));
      state.finds[1].state = FindState::Fitted;
      LetTimePass(state);
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Fitted));
      state.finds[1].state = FindState::Stored; // One makes place for another: both at once, and one sound.
      state.finds[2].state = FindState::Fitted;
      LetTimePass(state);
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Fitted));
    }

    TEST_METHOD(TheStationIsHeardWhenItComesOn)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      state.workFraction = 0.9F; // Holding F.
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      const auto countAfter = [&](Power _power, SoundId _sound)
      {
        LetTimePass(state);
        state.story.power = _power;
        return CountOf(sounds.Listen(state, FRAME_SECONDS), _sound);
      };
      Assert::AreEqual(std::size_t{1}, countAfter(Power::Emergency, SoundId::Generator));
      Assert::AreEqual(std::size_t{0}, countAfter(Power::BreakerAboard, SoundId::Generator));
      state.isDocked = true;
      Assert::AreEqual(std::size_t{1}, countAfter(Power::Full, SoundId::StationLights));
      Assert::AreEqual(std::size_t{0}, countAfter(Power::Full, SoundId::StationLights));
      static_cast<void>(countAfter(Power::Dark, SoundId::Generator));
      Assert::AreEqual(std::size_t{0}, countAfter(Power::Full, SoundId::StationLights)); // A story from its file.
    }

    TEST_METHOD(TheBreakerIsHeardLikeAFind)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      state.story.power = Power::Emergency;
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.story.power = Power::BreakerAboard; // A story from its file: nobody held F.
      Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Recovered));
      state.story.power = Power::Emergency;
      state.workFraction = 0.9F;
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.story.power = Power::BreakerAboard;
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Recovered));
    }

    TEST_METHOD(ComingHomeIsHeardButNotOverTheLamps)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      state.story.power = Power::BreakerAboard;
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.story.power = Power::Full;
      state.isDocked = true;
      const auto lamps = sounds.Listen(state, FRAME_SECONDS);
      Assert::AreEqual(std::size_t{1}, CountOf(lamps, SoundId::StationWakes));
      Assert::AreEqual(std::size_t{0}, CountOf(lamps, SoundId::HomeSafe));
      Assert::AreEqual(std::size_t{1}, CountOf(lamps, SoundId::StationInside)); // Instead of the silence outside.
      Assert::AreEqual(std::size_t{0}, CountOf(lamps, SoundId::SpaceBackground));
      state.isDocked = false;
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::SpaceBackground));
      state.isDocked = true;
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::HomeSafe));
      Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::HomeSafe));
    }

    TEST_METHOD(OnlyTheFirstRaiderIsAVictory)
    {
      const auto countOfVictories = [](bool _isEveningOver)
      {
        BattleSounds sounds;
        BattleSnapshot state = QuietFight();
        state.story.power = Power::Full;
        state.story.Learn(Word::MadeBeds);
        state.story.hasReadLog = _isEveningOver;
        state.contacts[0].state = ContactState::Seen;
        static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
        state.contacts[0].state = ContactState::Destroyed;
        state.story.raiderCount = 1;
        const std::size_t count = CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Victory);
        return count + CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Victory);
      };
      Assert::AreEqual(std::size_t{1}, countOfVictories(false));
      Assert::AreEqual(std::size_t{0}, countOfVictories(true));
    }

    TEST_METHOD(TheSoundsOfTheGameLoad)
    {
      std::vector<wchar_t> modulePath(32768);
      const DWORD length = GetModuleFileNameW(NeuronClientTests::ThisLibrary(), modulePath.data(), static_cast<DWORD>(modulePath.size()));
      const std::filesystem::path directory = std::filesystem::path(std::wstring(modulePath.data(), length)).parent_path();
      const SoundBank bank = LoadGameSounds(directory / L"Assets" / L"Audio.json");
      Assert::AreEqual(SOUND_COUNT, bank.sounds.size());
      Assert::AreEqual(std::string("SpaceBackground"), bank.sounds.front().name);
      Assert::AreEqual(std::string("StationLights"), bank.sounds.back().name);
    }

    TEST_METHOD(TheBackgroundIsAlwaysThere)
    {
      BattleSounds sounds;
      const BattleSnapshot state = QuietFight();
      for (int i = 0; i < 3; ++i)
      {
        const auto cues = sounds.Listen(state, FRAME_SECONDS);
        Assert::AreEqual(std::size_t{1}, cues.size());
        Assert::AreEqual(std::size_t{1}, CountOf(cues, SoundId::SpaceBackground));
      }
    }

    TEST_METHOD(EveryShotOfTheShipIsHeardOnce)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.ship.sinceShotSeconds = 0.0F;
      state.shots.push_back({.kind = ShotKind::Cannon, .position = state.ship.flight.position, .velocity = {470.0F, 0.0F}});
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

    TEST_METHOD(AShotOfARaiderIsHeardWhereItWasFired)
    {
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      // With a slow connection it is under way already when it is first seen.
      state.shots.push_back({.kind = ShotKind::Raider, .position = {360.0F, 100.0F}, .velocity = {-300.0F, 0.0F}, .ageSeconds = 0.2F});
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
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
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
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      state.contacts[1] = {.kind = RaiderKind::Lurker, .state = ContactState::Seen, .isThrusting = true};
      Assert::AreEqual(std::size_t{1}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Engine));
      state.contacts[1].state = ContactState::Trace;
      Assert::AreEqual(std::size_t{0}, CountOf(sounds.Listen(state, FRAME_SECONDS), SoundId::Engine));
    }

    TEST_METHOD(RightOnTheScreenIsRightInTheEars)
    {
      const SoundSpace stereo(SPEAKER_STEREO);
      const auto levelsOf = [&](const DirectX::XMFLOAT2& _burst)
      {
        BattleSounds sounds;
        BattleSnapshot state = QuietFight();
        static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
        state.bursts.push_back({.position = _burst, .radiusUnits = 30.0F});
        const auto cues = sounds.Listen(state, FRAME_SECONDS);
        std::array<float, 2> levels{};
        stereo.FindLevels(BattleSounds::ListenerOf(state), cues.back().position, 60.0F, 600.0F, levels);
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
      BattleSounds sounds;
      BattleSnapshot state = QuietFight();
      static_cast<void>(sounds.Listen(state, FRAME_SECONDS));
      state.ship.sinceHurtSeconds = 0.0F;
      state.bursts.push_back({.position = {210.0F, 100.0F}, .radiusUnits = 9.0F});
      const auto cues = sounds.Listen(state, FRAME_SECONDS);
      const auto hit = std::ranges::find(cues, static_cast<std::uint32_t>(SoundId::ShipHit), &SoundCue::soundIndex);
      Assert::IsTrue(hit != cues.end());
      Assert::AreEqual(260.0F, hit->position.x, 0.1F);
      Assert::AreEqual(-100.0F, hit->position.z, 0.1F);
    }
  };

} // namespace GameAppTests
