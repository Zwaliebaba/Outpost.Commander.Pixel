#include "pch.h"

#include "ByteStream.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  namespace
  {

    enum class Color : std::uint8_t
    {
      Red,
      Green
    };

  } // namespace

  TEST_CLASS(ByteStreamTests)
  {
  public:
    TEST_METHOD(WhatIsWrittenIsReadBack)
    {
      ByteWriter writer;
      writer.Write(std::uint8_t{7});
      writer.Write(-1.5F);
      writer.Write(true);
      writer.Write(Color::Green);
      Assert::AreEqual(std::size_t{7}, writer.Bytes().size()); // Without any gap.
      ByteReader reader(writer.Bytes());
      Assert::IsTrue(reader.Read<std::uint8_t>() == 7);
      Assert::AreEqual(-1.5F, reader.Read<float>(), 0.0F);
      Assert::IsTrue(reader.Read<bool>());
      Assert::IsTrue(reader.ReadUpTo(Color::Green) == Color::Green);
      Assert::IsTrue(reader.IsComplete());
    }

    TEST_METHOD(NothingFromOutsideIsTrusted)
    {
      ByteWriter writer;
      writer.Write(std::numeric_limits<float>::quiet_NaN());
      writer.Write(std::uint8_t{200});
      ByteReader notANumber(writer.Bytes());
      Assert::AreEqual(0.0F, notANumber.Read<float>(), 0.0F);
      Assert::IsTrue(notANumber.IsBroken());
      ByteReader noSuchColor(writer.Bytes().last(1));
      Assert::IsTrue(noSuchColor.ReadUpTo(Color::Green) == Color::Red);
      Assert::IsTrue(noSuchColor.IsBroken());
      ByteReader tooShort(writer.Bytes().first(3));
      Assert::AreEqual(0.0F, tooShort.Read<float>(), 0.0F);
      Assert::IsTrue(tooShort.IsBroken());
    }
  };

} // namespace NeuronCoreTests
