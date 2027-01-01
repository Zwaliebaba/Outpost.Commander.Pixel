#include "pch.h"

#include "RegionHost.h"

namespace Game
{

  RegionHost::RegionHost(std::size_t _regionCount, Scenario _scenario)
  {
    for (std::size_t i = 0; i < _regionCount; ++i)
    {
      m_regions.push_back(std::make_unique<BattleServer>(_scenario, Sector{.x = static_cast<std::int64_t>(i), .y = 0}));
    }
  }

  bool RegionHost::Add(std::unique_ptr<Neuron::Link> _link)
  {
    const auto region = std::ranges::find_if(m_regions, [](const auto& _region) { return _region->HasRoom(); });
    const bool hasRoom = region != m_regions.end();
    (hasRoom ? *region : m_regions.back())->Add(std::move(_link));
    return hasRoom;
  }

  void RegionHost::Step()
  {
    for (const auto& region : m_regions)
    {
      region->Step();
    }
  }

  std::size_t RegionHost::CommanderCount() const noexcept
  {
    std::size_t count = 0;
    for (const auto& region : m_regions)
    {
      count += region->CommanderCount();
    }
    return count;
  }

} // namespace Game
