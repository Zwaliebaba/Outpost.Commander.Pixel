#pragma once

#include "BattleMessages.h"
#include "CombatShip.h"
#include "Raider.h"
#include "RockField.h"
#include "SalvageRun.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace Game
{

/// The first test: up to four commanders between the rocks, a wreck to empty, and three Raiders. One comes when the first find is taken,
/// the other two when it is fitted. Without the salvage, all three are there from the start.
class Battle
{
public:
  explicit Battle(Scenario _scenario = Scenario::Salvage);

  /// Gives a new commander a ship. Returns their place in the list of commands, or nothing when the fight is full.
  [[nodiscard]] std::optional<std::size_t> Join();
  void Leave(std::size_t _index) noexcept;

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
  };

  struct Commander
  {
    CombatShip ship;
    SalvageRun salvage;
    std::array<Track, RAIDER_COUNT> tracks{};
    std::array<bool, RAIDER_KIND_COUNT> understands{}; // For each RaiderKind. A new ship or a new fight does not change it.
    bool isPresent = false;                            // Somebody sits here.
    bool isLost = false;
    bool isSeen = false; // By a Raider.
  };

  /// A shot and what only the server knows about it.
  struct LiveShot
  {
    Shot shot;
    float damage = 0.0F;
    std::size_t targetIndex = RAIDER_COUNT; // For a missile. RAIDER_COUNT when it follows nothing.
    std::size_t commanderIndex = 0;         // Who fired it, unless a Raider did.
    std::size_t preyIndex = MAX_COMMANDERS; // The ship that a bolt of a Raider follows. MAX_COMMANDERS when it follows none.
  };

  void Restart();
  void AnswerRestart(std::size_t _index);
  void GiveNewShip(std::size_t _index);
  void EndIfOver();
  /// The cable, the bench, and which Raiders that calls.
  void StepSalvage(std::size_t _index, const BattleCommand& _command);
  void CallRam(const DirectX::XMFLOAT2& _place);
  void CallLurkers();
  void StepGuns(std::size_t _index, const BattleCommand& _command);
  /// The Raider that the commander selected, when they see it.
  [[nodiscard]] std::optional<AimTarget> SelectedTarget(const Commander& _commander, const BattleCommand& _command) const noexcept;
  /// The same for the action bar of a locked fight.
  void StepAbilities(std::size_t _index, const BattleCommand& _command);
  /// The Raider in sight that is nearest to a place, or RAIDER_COUNT.
  [[nodiscard]] std::size_t NearestSeen(const Commander& _commander, const DirectX::XMFLOAT2& _place) const noexcept;
  void StepRaider(Raider& _raider);
  void Collide(Raider& _raider, CombatShip& _ship);
  void UpdateTracks(Commander& _commander) const noexcept;
  /// The scanner looks closer at what the commander selected.
  void StepConsider(Commander& _commander, const BattleCommand& _command) const noexcept;
  void StepShots();
  void GuideMissile(LiveShot& _missile) const noexcept;
  /// In a locked fight every shot goes to its target, and only a rock stops it.
  void PointAtTarget(LiveShot& _live) const noexcept;
  [[nodiscard]] bool Hit(const LiveShot& _live);
  void HurtRaider(Raider& _raider, float _damage, const DirectX::XMFLOAT2& _shooter);
  void HurtShip(CombatShip& _ship, float _damage) const noexcept;
  void StepBursts();
  [[nodiscard]] bool Sees(const Raider& _raider, const CombatShip& _ship) const noexcept;
  /// What a Raider notices. Whoever it sees is told so.
  [[nodiscard]] RaiderSenses LookAround(const Raider& _raider) noexcept;
  [[nodiscard]] bool XM_CALLCONV IsNearAnybody(DirectX::FXMVECTOR _place) const noexcept;
  [[nodiscard]] bool IsFlying(std::size_t _index) const noexcept
  {
    return m_commanders[_index].isPresent && !m_commanders[_index].isLost;
  }

  std::vector<Rock> m_rocks;
  Scenario m_scenario;
  std::vector<Raider> m_raiders; // Those that came so far, always in the same order.
  std::array<Commander, MAX_COMMANDERS> m_commanders{};
  std::vector<LiveShot> m_shots;
  std::vector<Burst> m_bursts;

  Outcome m_outcome = Outcome::Waiting;
  float m_elapsedSeconds = 0.0F;
  float m_sinceAttackSeconds = 0.0F; // Since a Raider last began one.
};

} // namespace Game
