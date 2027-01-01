#include "pch.h"

#include "Debug.h"

#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  namespace
  {
    /// What was thrown, or nothing. With a debugger attached, the tests below stop at a breakpoint first: continue from there.
    template <typename Fn> std::string TextThrownBy(const Fn& _function)
    {
      try
      {
        _function();
      }
      catch (const std::runtime_error& error)
      {
        return error.what();
      }
      return {};
    }
  } // namespace

  TEST_CLASS(DebugTests)
  {
  public:
    TEST_METHOD(FatalThrowsItsText)
    {
      Assert::AreEqual(std::string("3 of 4 engines"), TextThrownBy([] { Fatal("{} of {} engines", 3, 4); }));
      Assert::AreEqual(std::string("3 of 4 engines"), TextThrownBy([] { Fatal(L"{} of {} engines", 3, 4); }));
    }

    TEST_METHOD(AnAssertNamesWhatDidNotHoldAndWhere)
    {
      const int count = 5;
      const std::string plain = TextThrownBy([&] { ASSERT(count < 4); });
      Assert::IsTrue(plain.starts_with("DebugTests.cpp line "));
      Assert::IsTrue(plain.ends_with(": count < 4 does not hold."));
      Assert::IsTrue(
        TextThrownBy([&] { ASSERT_TEXT(count < 4, "There are {}", count); }).ends_with("count < 4 does not hold. There are 5"));
      Assert::IsTrue(TextThrownBy([&] { ASSERT_TEXT(count < 4, L"There are {}", count); }).ends_with("There are 5"));
    }

    TEST_METHOD(AnAssertThatHoldsComputesItsExpressionOnce)
    {
      int count = 0;
      const auto holds = [&count]
      {
        ++count;
        return true;
      };
      ASSERT(holds());
      ASSERT_TEXT(holds(), "It is {}", count);
      Assert::AreEqual(2, count);
    }

    TEST_METHOD(TheDebugOnesDoNothingInRelease)
    {
#ifdef _DEBUG
      constexpr bool IS_DEBUG = true;
#else
      constexpr bool IS_DEBUG = false;
#endif
      const int count = 5;
      Assert::AreEqual(IS_DEBUG, !TextThrownBy([&] { DEBUG_ASSERT(count < 4); }).empty());
      Assert::AreEqual(IS_DEBUG, !TextThrownBy([&] { DEBUG_ASSERT_TEXT(count < 4, "There are {}", count); }).empty());
      Assert::IsTrue(TextThrownBy([&] { DEBUG_WARNING(count > 4, "There are {}\n", count); }).empty());
    }

    TEST_METHOD(NewGivesAnOrdinaryObject)
    {
      const std::unique_ptr<std::string> text(NEW std::string("whole"));
      Assert::AreEqual(std::string("whole"), *text);
    }
  };

} // namespace NeuronCoreTests
