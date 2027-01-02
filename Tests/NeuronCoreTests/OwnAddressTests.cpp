#include "pch.h"

#include "OwnAddress.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  TEST_CLASS(OwnAddressTests)
  {
  public:
    TEST_METHOD(AComputerKnowsItsOwnAddresses)
    {
      Assert::IsTrue(IsOwnAddress("127.0.0.1"));
      Assert::IsFalse(IsOwnAddress("192.0.2.1")); // Kept free for examples, so nobody has it.
      for (const char* const nonsense : {"", "10.0.0", "somewhere", "10.0.0.256"})
      {
        Assert::IsFalse(IsOwnAddress(nonsense));
      }
      for (const std::string& address : OwnAddresses())
      {
        Assert::IsTrue(IsOwnAddress(address));
      }
    }
  };

} // namespace NeuronCoreTests
