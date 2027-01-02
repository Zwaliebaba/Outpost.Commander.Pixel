#pragma once

#include "BattleServer.h"
#include "Link.h"
#include "Salvage.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace Game
{

  /// All regions that one server plays. Each of them is whole, and knows nothing about the others.
  ///
  /// The game has one region, and everybody meets there. More of them are only for measuring what a server can carry.
  class RegionHost
  {
  public:
    /// A server that remembers has one region: nobody looks for a commander in the others. The mark is the one that the clients
    /// know it by.
    explicit RegionHost(std::size_t _regionCount = 1, Scenario _scenario = Scenario::Salvage, CommanderArchive* _archive = nullptr,
                        const Neuron::Digest& _mark = {});

    /// Sends somebody to the first region with a free place. When there is none, the last region tells them.
    void Add(std::unique_ptr<Neuron::Link> _link);
    /// Plays one tick everywhere.
    void Step();
    /// Hands everybody who is here to the archive, because the server stops.
    void KeepAll();

    [[nodiscard]] std::size_t CommanderCount() const noexcept;
    /// How many have heard that there is no place for them.
    [[nodiscard]] std::size_t RefusedCount() const noexcept;

  private:
    std::vector<std::unique_ptr<BattleServer>> m_regions;
  };

} // namespace Game
