#pragma once

#include "BattleMessages.h"
#include "CombatShip.h"
#include "PartsRun.h"
#include "Raider.h"
#include "RockField.h"
#include "SalvageRun.h"
#include "Solids.h"
#include "StoryRun.h"
#include "Warren.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace Game
{

  /// The first test: up to four commanders between the rocks, a wreck to empty, and three Raiders. Each find that is taken from the wreck
  /// calls one of them there, the next one always stronger. On a first evening the first one comes to the light of the outpost instead. When there is nothing left to take, those that did not come yet wait between the
  /// rocks. Without the salvage, all three are there from the start. Every round brings three new ones: one of the level of the commander and
  /// two above it, so there is always something to choose.
  ///
  /// Everything here happens in one sector, and every place in it is told from the middle of that sector. A ship that flies over the edge goes
  /// on alone through empty space, until it comes back.
  class Battle
  {
  public:
    /// How many levels each Raider of a round is above the lowest commander. Which of them is which changes from round to round.
    using LevelsAbove = std::array<int, RAIDER_COUNT>;
    static constexpr LevelsAbove ROUND_LEVELS{0, 2, 4};

    /// With only one of the Raiders, by its number, to look at how one kind fights.
    explicit Battle(Scenario _scenario = Scenario::Salvage, std::optional<std::size_t> _onlyRaider = std::nullopt,
                    const LevelsAbove& _levelsAbove = ROUND_LEVELS, const Sector& _sector = {});

    /// Gives a new commander a ship. Returns their place in the list of commands, or nothing when the fight is full.
    [[nodiscard]] std::optional<std::size_t> Join();
    void Leave(std::size_t _index) noexcept;
    /// How far a commander had come before this fight, what they own and what they know. Before the first key the Raiders of the round are
    /// chosen again to suit them.
    void Introduce(std::size_t _index, const Progress& _progress, const Belongings& _belongings = {}, const Story& _story = {});

    /// A Raider is after this commander, or looks for them. Who goes away now must not get away with it.
    [[nodiscard]] bool IsInDanger(std::size_t _index) const noexcept;

    /// Plays one tick. The command of a place where nobody sits is ignored.
    void Step(std::span<const BattleCommand, MAX_COMMANDERS> _commands);
    /// What this commander may know. A Raider that is hidden is not in it.
    [[nodiscard]] BattleSnapshot Snapshot(std::size_t _index) const;

  private:
    /// What a commander remembers of one Raider.
    struct Track
    {
      ContactState state = ContactState::Unknown;
      DirectX::XMFLOAT2 position{};
      bool isIdentified = false;
      bool hasPosition = false;
      std::uint8_t traitCount = 0;  // How many traits the commander knows.
      float considerSeconds = 0.0F; // How long the scanner has looked for the next thing to learn.
      bool isSeeingYou = false;
      bool hasHit = false;      // So its end teaches this commander something.
      bool wasBetrayed = false; // It was hit by a ship with the call sign of the Raiders.
      bool knowsShip = false;   // That one, and whoever was near enough to hear it. The call sign fools them no more.
      std::array<std::uint8_t, SKILL_COUNT> lessons{}; // How often each skill learned from it.
    };

    struct Commander
    {
      CombatShip ship;
      SalvageRun salvage;
      PartsRun parts;
      StoryRun story;
      std::array<Track, RAIDER_COUNT> tracks{};
      std::array<bool, RAIDER_KIND_COUNT> understands{}; // For each RaiderKind. A new ship or a new fight does not change it.
      bool isPresent = false;                            // Somebody sits here.
      bool isLost = false;
      bool isSeen = false;     // By a Raider.
      bool wasStopped = false; // With the courier on the cable.
    };

    /// A shot and what only the server knows about it.
    struct LiveShot
    {
      Shot shot;
      float damage = 0.0F;
      std::size_t targetIndex = RAIDER_COUNT; // The Raider that it follows, or the one that fired it.
      std::size_t commanderIndex = 0;         // Who fired it, unless a Raider did.
      std::size_t preyIndex = MAX_COMMANDERS; // The ship that a bolt of a Raider follows. MAX_COMMANDERS when it follows none.
    };

    void Restart();
    /// As if none had ever come. The next ones follow the level of whoever is here now.
    void ForgetRaiders();
    /// Somebody collects what Raiders carry. So long the region fills up again whenever that commander is at home.
    [[nodiscard]] bool IsAnybodyCollecting() const noexcept;
    /// Somebody is missing out there, or stands guard in the Warren, and nobody would see it when others take their places.
    [[nodiscard]] bool IsRoundUsed() const noexcept;
    /// The guards of the Warren have what somebody needs, and that commander comes near.
    [[nodiscard]] bool IsAnybodyAfterGuards() const noexcept;
    /// Somebody is in the station, and nobody else is near the place where Raiders wait.
    [[nodiscard]] bool IsNobodyLooking() const noexcept;
    /// In the story the region never stays empty. The commanders, and whatever floats, stay where they are.
    void SendNewRaiders();
    /// Plays one tick of flying.
    void Fly(std::size_t _index, const BattleCommand& _command);
    void AnswerRestart(std::size_t _index);
    void GiveNewShip(std::size_t _index);
    void EndIfOver();
    /// What was on board floats where the ship was, and the crew goes on in the pod. Where there is no way home, the fight is over for them.
    void LoseShip(std::size_t _index);
    /// When the pod has jumped, a new ship is ready at the station.
    void StepPod(std::size_t _index);
    /// The cable, the hangar, and which Raiders that calls.
    void StepSalvage(std::size_t _index, const BattleCommand& _command);
    /// The next Raider of a round with salvage. It comes to where somebody took something, or waits between the rocks when nobody did.
    void CallRaider(const DirectX::XMFLOAT2* _place);
    /// The nearest place to come from, on the side of home, that nobody can see.
    [[nodiscard]] DirectX::XMFLOAT2 EntranceTo(const DirectX::XMFLOAT2& _place) const noexcept;
    [[nodiscard]] bool IsFarFromAll(const DirectX::XMFLOAT2& _place) const noexcept;
    /// The next one of a round with salvage.
    void AddRaider(const DirectX::XMFLOAT2& _start);
    /// Everybody here has the first evening behind them, and brought a find home. Before that one Raider at a time is enough to learn.
    [[nodiscard]] bool IsReadyForCamp() const noexcept;
    /// This commander looks for the place where the Raiders hide, and needs one that runs there.
    [[nodiscard]] static bool IsTracking(const Commander& _commander) noexcept;
    /// Somebody looks for that place, or for what is in it. So long the Raiders keep to their part in the story.
    [[nodiscard]] bool IsAnybodyOnTrail() const noexcept;
    /// Somebody looks for the courier or brings it home. Until two of them stop it, the region is as quiet as Ines says.
    [[nodiscard]] bool IsAnybodyAfterCourier() const noexcept;
    /// For whoever is tracking there is always a patrol near home, and in the Warren somebody guards each way.
    void StepTrail();
    /// Both are gone. Others come flying from where nobody can see it.
    void SendPatrol();
    /// The same for somebody who needs what they carry.
    void StepPrey();
    void PostGuard(WarrenWay _way);
    /// In this place there is another Raider from now on, and nobody knows anything about it yet.
    void Replace(std::size_t _index, const Raider& _raider);
    /// On the way home with the courier, two of them are waiting. Once for each commander who takes it on the cable.
    void StopCourier();
    /// A Raider that nobody would miss, or the next one that did not come yet. Nothing when each of them is after somebody.
    [[nodiscard]] std::optional<std::size_t> FreeRaider() const noexcept;
    /// It was let go. Nobody has to have kept up with it.
    void ArriveInWarren(std::size_t _raiderIndex) noexcept;
    /// For this commander alone. Somebody in the Warren hears it, and comes.
    void BreakWall(std::size_t _index);
    /// What stops this commander's ship in the region.
    [[nodiscard]] const std::vector<Rock>& SolidsFor(const Commander& _commander) const noexcept
    {
      return IsStoppedByWall(_commander.story.Known(), _commander.ship) ? m_solidsWithWall : m_solids;
    }
    /// The wall stops them as long as it stands for anybody here.
    [[nodiscard]] const std::vector<Rock>& SolidsForRaiders() const noexcept;
    /// Two Raiders on the way to the wreck, who hear each other. Only what is taken calls the third.
    void PlaceCamp();
    /// Where those two wait: near home as long as somebody needs them for the story, and further away after it.
    [[nodiscard]] std::array<DirectX::XMFLOAT2, 2> CampPlaces() const noexcept;
    void PlaceFighters();
    /// What Raiders left, the locker, and whoever wants something from it.
    void StepParts(std::size_t _index, const BattleCommand& _command) noexcept;
    /// The station, the caller, and what is heard and said with it.
    void StepStory(std::size_t _index, const BattleCommand& _command);
    /// Somebody plays their first evening. The two that wait for a commander who was here before would be too strong for them, so they go as
    /// soon as they are after nobody.
    void SendCampAway();
    /// On the first evening one Raider comes to the light, and looks for the ship until it has found it.
    void BringFirstRaider(std::size_t _index);
    /// The Raider that the commander selected, when they see it.
    [[nodiscard]] std::optional<AimTarget> SelectedTarget(const Commander& _commander, const BattleCommand& _command) const noexcept;
    void StepAbilities(std::size_t _index, const BattleCommand& _command);
    void StepRaider(std::size_t _raiderIndex);
    /// A Raider that grows sure of somebody calls, and one that flees calls all the way. Whoever hears it comes to look.
    void StepCall(std::size_t _raiderIndex) noexcept;
    /// Near enough, and with no rock in between.
    [[nodiscard]] bool Hears(const Raider& _listener, const Raider& _caller) const noexcept;
    /// Somebody who is after nobody yet would come when this one calls now.
    [[nodiscard]] bool WouldBringOthers(const Raider& _raider) const noexcept;
    [[nodiscard]] std::optional<DirectX::XMFLOAT2> HelperOf(const Raider& _raider) const noexcept;
    void Collide(std::size_t _raiderIndex, std::size_t _index);
    /// Raiders in a fight push each other apart, and so do two that came to rest in one place. On its round one still passes the other: as soon
    /// as they made room there as well, more of them woke up together, and fewer fights were won.
    void KeepRaidersApart(std::size_t _raiderIndex);
    /// Every ship and wreck that this commander meets and that does not stand still.
    [[nodiscard]] std::vector<Body> BodiesFor(std::size_t _index) const;
    void UpdateTracks(Commander& _commander) const noexcept;
    /// The scanner looks closer at what the commander selected.
    void StepConsider(Commander& _commander, const BattleCommand& _command) const noexcept;
    void StepShots();
    /// Every shot goes to its target, and only a rock stops it.
    void PointAtTarget(LiveShot& _live) const noexcept;
    [[nodiscard]] bool Hit(const LiveShot& _live);
    [[nodiscard]] bool HitRaider(const LiveShot& _live, std::size_t _raiderIndex);
    /// By a Raider, from the side of a place. The damage is that of level 1.
    void HurtShip(std::size_t _index, std::size_t _raiderIndex, float _damage, const DirectX::XMFLOAT2& _from) noexcept;
    [[nodiscard]] int LevelsAboveOf(std::size_t _raiderIndex, const Commander& _commander) const noexcept;
    /// Something that counts as practice was done to a Raider, or by it.
    void Practice(Commander& _commander, std::size_t _raiderIndex, Skill _skill, float _factor = 1.0F) const noexcept;
    void PracticeAbilities(Commander& _commander, const CombatShip& _before, std::size_t _raiderIndex) const noexcept;
    /// Whoever hit a Raider that is destroyed learns from it.
    void GiveExperience();
    [[nodiscard]] std::uint8_t LevelOfRaider(std::size_t _raiderIndex) const noexcept;
    void StepBursts();
    [[nodiscard]] bool Sees(const Raider& _raider, const CombatShip& _ship) const noexcept;
    /// Whether this Raider would attack the ship when it sees it.
    [[nodiscard]] bool KnowsShip(std::size_t _raiderIndex, const Commander& _commander) const noexcept;
    /// Whoever was hit by a ship that looked like one of theirs tells everybody near. At home the ship gets another number.
    void SpreadWord(Commander& _commander) const noexcept;
    /// What a Raider notices. Whoever it sees is told so.
    [[nodiscard]] RaiderSenses LookAround(std::size_t _raiderIndex) noexcept;
    [[nodiscard]] bool XM_CALLCONV IsNearAnybody(DirectX::FXMVECTOR _place) const noexcept;
    [[nodiscard]] bool IsFlying(std::size_t _index) const noexcept
    {
      return m_commanders[_index].isPresent && !m_commanders[_index].isLost;
    }
    /// The story of this commander waits for the first Raider. Then the dock hides nobody.
    [[nodiscard]] static bool IsFirstFight(const Commander& _commander) noexcept
    {
      return StepOf(_commander.story.Known()) == StoryStep::FirstRaider;
    }
    /// Somebody sits here, and is not out in empty space.
    [[nodiscard]] bool IsHere(const Commander& _commander) const noexcept
    {
      return _commander.isPresent && _commander.ship.sector == m_sector;
    }
    /// Flying a ship in the region, and not in the station. Only such a ship has anything to do with a Raider: nobody hunts a pod.
    [[nodiscard]] bool IsOutside(std::size_t _index) const noexcept
    {
      return IsFlying(_index) && !m_commanders[_index].ship.isPod && IsHere(m_commanders[_index]) && !m_commanders[_index].story.IsDocked();
    }

    Sector m_sector;
    std::vector<Rock> m_rocks;
    std::vector<Rock> m_solids;         // What stops a ship: the rocks, and in the story the station and the wrecks.
    std::vector<Rock> m_solidsWithWall; // For whoever has not broken the wall around the key.
    Scenario m_scenario;
    std::optional<std::size_t> m_onlyRaider;
    LevelsAbove m_levelsAbove;
    bool m_hasPatrol = false; // The two near home came in this round.
    float m_withoutPatrolSeconds = 0.0F;
    std::array<std::optional<std::size_t>, WARREN_WAY_COUNT> m_guards{}; // Which Raider keeps each way. A destroyed one still does.
    bool m_isFirstEvening = false;                                       // This round began with the Raider that came to the outpost.
    std::size_t m_round = 0;
    std::uint8_t m_lowestLevel = 1;            // Of the commanders, when this round began.
    std::vector<Raider> m_raiders;             // Those that came so far, always in the same order.
    std::array<bool, RAIDER_COUNT> m_isPaid{}; // For each Raider: it is destroyed, and what it taught was given.
    std::array<Commander, MAX_COMMANDERS> m_commanders{};
    std::vector<LiveShot> m_shots;
    std::vector<Burst> m_bursts;

    Outcome m_outcome = Outcome::Waiting;
    float m_elapsedSeconds = 0.0F;
    float m_sinceAttackSeconds = 0.0F; // Since a Raider last began one.
  };

} // namespace Game
