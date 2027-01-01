#include "pch.h"

#include "TickClock.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronServerTests
{

  TEST_CLASS(TickClockTests)
  {
  public:
    TEST_METHOD(NoTimeIsLostBetweenFrames)
    {
      Neuron::TickClock clock(120);
      std::uint32_t ticks = 0;
      for (int frame = 0; frame < 144; ++frame)
      {
        ticks += clock.Advance(1.0F / 144.0F);
      }
      // One second of frames that do not line up with the ticks. The last tick may still be a hair away.
      Assert::IsTrue(ticks == 119 || ticks == 120);
    }

    TEST_METHOD(AHitchSlowsTheGameDownInsteadOfLeapingAhead)
    {
      Neuron::TickClock clock(120);
      Assert::IsTrue(clock.Advance(5.0F) <= 12);
    }
  };

} // namespace NeuronServerTests
