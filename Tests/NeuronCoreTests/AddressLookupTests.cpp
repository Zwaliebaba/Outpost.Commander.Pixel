#include "pch.h"

#include "AddressLookup.h"

#include <chrono>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  TEST_CLASS(AddressLookupTests)
  {
  public:
    TEST_METHOD(ANameLeadsToAnAddress)
    {
      Assert::IsTrue(AddressesOf("10.0.0.127") == std::vector<std::string>{"10.0.0.127"});
      Assert::IsTrue(AddressesOf("").empty());
      Assert::IsTrue(AddressesOf("not a name").empty());

      const AddressLookup lookup("localhost");
      for (int i = 0; i < 1000 && !lookup.Found().has_value(); ++i)
      {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
      Assert::IsTrue(lookup.Found() == std::vector<std::string>{"127.0.0.1"});
    }
  };

} // namespace NeuronCoreTests
