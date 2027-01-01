#include "pch.h"

#include "TickMeter.h"
#include "TickTimer.h"

#include <chrono>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronServerTests
{

  TEST_CLASS(TickMeterTests)
  {
  public:
    TEST_METHOD(ItCountsWhatIsLate)
    {
      TickMeter meter;
      Assert::AreEqual(100.0F, meter.OnTimePercent());
      meter.Add(0.001F, 0.0F);
      meter.Add(0.001F, 0.0F);
      meter.Add(0.001F, 0.0F);
      meter.Add(0.005F, 0.002F);
      Assert::AreEqual(75.0F, meter.OnTimePercent(), 0.001F);
      Assert::AreEqual(2.0F, meter.AverageMilliseconds(), 0.001F);
      Assert::AreEqual(5.0F, meter.WorstMilliseconds(), 0.001F);
    }

    TEST_METHOD(TheTimerNeverRunsAhead)
    {
      // That it is never slow cannot be tested on a computer that does other things as well.
      constexpr int TICK_COUNT = 24;
      TickTimer timer(120);
      const auto start = std::chrono::steady_clock::now();
      for (int i = 0; i < TICK_COUNT; ++i)
      {
        static_cast<void>(timer.WaitForNext());
      }
      Assert::IsTrue(std::chrono::steady_clock::now() - start >= std::chrono::milliseconds(195));
    }
  };

} // namespace NeuronServerTests
