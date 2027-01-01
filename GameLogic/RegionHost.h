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
    explicit RegionHost(std::size_t _regionCount = 1, Scenario _scenario = Scenario::Salvage);

    /// Sends somebody to the first region with a free place. Returns false when there is none, and then the last region tells them.
    bool Add(std::unique_ptr<Neuron::Link> _link);
    /// Plays one tick everywhere.
    void Step();

    [[nodiscard]] std::size_t CommanderCount() const noexcept;

  private:
    std::vector<std::unique_ptr<BattleServer>> m_regions;
  };

} // namespace Game
