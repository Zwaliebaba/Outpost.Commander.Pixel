#pragma once

#include "AccountMessages.h"
#include "BattleWire.h"
#include "Link.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <array>
#include <utility>
#include <vector>

namespace Game
{

  /// The side of one player: sends what they do, and makes a picture of now out of what the server said a moment ago.
  class BattleClient
  {
  public:
    /// For a commander who has come this far, owns this and knows this. The server hears that before anything else.
    explicit BattleClient(const Progress& _progress = {}, const Belongings& _belongings = {}, const Story& _story = {});
    /// Who it is for the server, before the first step. Starting over makes them a new commander there as well.
    void Introduce(const Neuron::Digest& _key, bool _startsOver) noexcept
    {
      m_key = _key;
      m_startsOver = _startsOver;
    }

    /// Notes what the commander does in this tick and sends it. Before the first snapshot arrived it only says hello.
    void Step(const BattleCommand& _command, Neuron::Link& _link);
    /// Takes in what arrived.
    void Listen(Neuron::Link& _link);
    /// The fight as it is now, as far as anybody can tell from here. Call once per frame.
    [[nodiscard]] BattleSnapshot Picture(float _frameSeconds);

    [[nodiscard]] bool HasPicture() const noexcept
    {
      return m_tick > 0;
    }
    /// What the server said to the hello.
    [[nodiscard]] Answer ServerAnswer() const noexcept
    {
      return m_answer;
    }
    /// How far the commander has come by now. Until the server has told, as they came.
    [[nodiscard]] const Progress& Learned() const noexcept
    {
      return HasPicture() ? m_latest.ship.progress : m_progress;
    }
    /// What the commander has at home and on the ship. What floats or is in the hold is not theirs yet.
    [[nodiscard]] Belongings Owned() const noexcept
    {
      if (!HasPicture())
      {
        return m_belongings;
      }
      return OwnedIn(m_latest);
    }
    /// What the commander knows by now. The same holds here.
    [[nodiscard]] const Story& Known() const noexcept
    {
      return HasPicture() ? m_latest.story : m_story;
    }
    /// What the server said about the account since the last call.
    [[nodiscard]] std::vector<AccountReply> TakeAccountReplies()
    {
      return std::exchange(m_accountReplies, {});
    }
    /// How long ago the latest picture came. 0 before the first one.
    [[nodiscard]] float SilentSeconds() const noexcept
    {
      return static_cast<float>(m_silentTicks) * TICK_SECONDS;
    }
    /// How long the server takes to answer to a key.
    [[nodiscard]] float AnswerSeconds() const noexcept;
    /// Without prediction the ship does what the server says, when it says so. Only there to feel the difference.
    void SetPrediction(bool _isOn) noexcept;

  private:
    static constexpr std::size_t MOVER_COUNT = 1 + RAIDER_COUNT;

    /// The places that must not jump when the server corrects them: the own ship and the Raiders.
    /// As seen from a sector, because the server can correct in which one the ship is.
    [[nodiscard]] static std::array<DirectX::XMFLOAT2, MOVER_COUNT> PlacesOf(const BattleSnapshot& _state, const Sector& _viewer) noexcept;
    [[nodiscard]] BattleSnapshot Predict() const;
    void ListenSurely(Neuron::Link& _link);
    /// The record that belongs to a picture, or null when it has not arrived.
    [[nodiscard]] const RecordPacket* RecordFor(const SnapshotPacket& _packet) const noexcept;
    void Show(SnapshotPacket& _packet, const RecordPacket& _record);

    std::vector<Rock> m_rocks;
    std::vector<Rock> m_solids; // The same rocks, the station and the wrecks.
    std::vector<Rock> m_solidsWithWall;
    Progress m_progress; // As the commander came.
    Belongings m_belongings;
    Story m_story;
    Neuron::Digest m_key{};
    bool m_startsOver = false;
    bool m_hasSaidHello = false;
    Answer m_answer = Answer::None;
    std::vector<AccountReply> m_accountReplies;
    std::vector<RecordPacket> m_records;     // From the one of the latest picture on, in order.
    std::vector<SnapshotPacket> m_unmatched; // Pictures that came before their record.
    BattleSnapshot m_latest;
    std::uint32_t m_tick = 0;        // Of the latest snapshot.
    std::uint32_t m_silentTicks = 0; // Since then.
    std::uint32_t m_lastNumber = 0;
    std::vector<BattleCommand> m_unheard;                   // Commands that are not in the latest snapshot.
    std::array<DirectX::XMFLOAT2, MOVER_COUNT> m_offsets{}; // From where something is to where it is drawn. They fade.
    bool m_isPredicting = true;
  };

} // namespace Game
