#pragma once

#include <atomic>
#include <future>
#include <thread>
#include <type_traits>

namespace GameLogicTests
{

  /// Calls _play with every number below _count, on all cores, and returns what it said in the order of the numbers. So the result does not
  /// depend on the number of cores. What _play does must depend on its number alone. It must not call Assert, which belongs to the thread of
  /// the test: an exception reaches the test, and the test looks at the results.
  template <typename Play> auto PlayAll(std::uint32_t _count, const Play& _play)
  {
    using Outcome = std::invoke_result_t<const Play&, std::uint32_t>;
    static_assert(!std::is_same_v<Outcome, bool>, "Two threads cannot write to neighbors in a vector of bool.");
    std::vector<Outcome> outcomes(_count);
    std::atomic<std::uint32_t> next = 0;
    const auto work = [&]
    {
      for (std::uint32_t i = next++; i < _count; i = next++)
      {
        outcomes[i] = _play(i);
      }
    };
    std::vector<std::future<void>> workers(std::clamp(std::thread::hardware_concurrency(), 1U, std::max(_count, 1U)));
    for (std::future<void>& worker : workers)
    {
      worker = std::async(std::launch::async, work);
    }
    for (std::future<void>& worker : workers)
    {
      worker.get();
    }
    return outcomes;
  }

} // namespace GameLogicTests
