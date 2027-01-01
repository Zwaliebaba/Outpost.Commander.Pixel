#include "pch.h"

#include "RandomSequence.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronCoreTests
{

  TEST_CLASS(RandomSequenceTests)
  {
  public:
    TEST_METHOD(TheSameSeedGivesTheSameNumbers)
    {
      Neuron::RandomSequence first(42);
      Neuron::RandomSequence second(42);
      Neuron::RandomSequence other(43);
      bool isOtherDifferent = false;
      for (int i = 0; i < 100; ++i)
      {
        const std::uint32_t value = first.Below(1000);
        Assert::AreEqual(value, second.Below(1000));
        isOtherDifferent = isOtherDifferent || other.Below(1000) != value;
      }
      Assert::IsTrue(isOtherDifferent);
    }

    TEST_METHOD(NumbersStayInsideTheirRangeAndReachAllOfIt)
    {
      Neuron::RandomSequence random(7);
      std::array<int, 6> counts{};
      for (int i = 0; i < 6000; ++i)
      {
        const std::uint32_t side = random.Below(6);
        Assert::IsTrue(side < 6);
        ++counts[side];
        const float between = random.Between(-2.0F, 3.0F);
        Assert::IsTrue(between >= -2.0F && between <= 3.0F);
      }
      for (const int count : counts)
      {
        Assert::IsTrue(count > 800 && count < 1200);
      }
    }
  };

} // namespace NeuronCoreTests
