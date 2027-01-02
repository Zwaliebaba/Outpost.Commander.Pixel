#include "pch.h"

#include "KeyRing.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;

namespace GameAppTests
{

  TEST_CLASS(KeyRingTests)
  {
  public:
    TEST_METHOD(EachServerGetsAKeyOfItsOwn)
    {
      const Digest first = RandomSecret();
      const Digest second = RandomSecret();
      KeyRing ring;
      Assert::IsFalse(ring.MarkAt("192.168.1.20").has_value());
      const Digest key = ring.KeyFor(first, "192.168.1.20");
      Assert::IsTrue(key != Digest{} && key == ring.KeyFor(first, "192.168.1.21")); // The same server, somewhere else.
      Assert::IsTrue(key != ring.KeyFor(second, {}));
      Assert::IsTrue(ring.MarkAt("192.168.1.20") == first && ring.MarkAt("192.168.1.21") == first);
      Assert::IsFalse(ring.MarkAt({}).has_value());
    }

    TEST_METHOD(TheKeysSurviveTheFileAndAreHiddenInIt)
    {
      KeyRing ring;
      const Digest mark = RandomSecret();
      const Digest key = ring.KeyFor(mark, "127.0.0.1");
      static_cast<void>(ring.KeyFor(mark, "10.0.0.2"));
      static_cast<void>(ring.KeyFor(RandomSecret(), {}));
      const std::string text = ring.WriteText();
      Assert::IsTrue(KeyRing::ReadText(text) == ring);
      Assert::IsTrue(text.find(HexOf(key)) == std::string::npos);
      Assert::IsFalse(KeyRing::ReadText(std::string_view(text).substr(0, text.size() / 2)).has_value());
      Assert::IsFalse(KeyRing::ReadText("{}").has_value());
      Assert::IsTrue(KeyRing::ReadText(KeyRing{}.WriteText()) == KeyRing{});
    }

    TEST_METHOD(AFileFromAnotherComputerIsNotABrokenOne)
    {
      KeyRing ring;
      static_cast<void>(ring.KeyFor(RandomSecret(), "127.0.0.1"));
      std::string text = ring.WriteText();
      Assert::IsFalse(KeyRing::IsFromElsewhere(text));
      Assert::IsFalse(KeyRing::IsFromElsewhere(std::string_view(text).substr(0, text.size() / 2)));
      Assert::IsFalse(KeyRing::IsFromElsewhere(KeyRing{}.WriteText()));
      char& letter = text[text.rfind('"') - 1]; // The end of the secret. Windows refuses it then, as it does on another computer.
      letter = letter == '0' ? '1' : '0';
      Assert::IsTrue(KeyRing::IsFromElsewhere(text));
      Assert::IsFalse(KeyRing::ReadText(text).has_value());
    }
  };

} // namespace GameAppTests
