#include "pch.h"

#include "ByteStream.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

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
    Neuron::ByteWriter writer;
    writer.Write(std::uint8_t{7});
    writer.Write(-1.5F);
    writer.Write(true);
    writer.Write(Color::Green);
    Assert::AreEqual(std::size_t{7}, writer.Bytes().size()); // Without any gap.
    Neuron::ByteReader reader(writer.Bytes());
    Assert::IsTrue(reader.Read<std::uint8_t>() == 7);
    Assert::AreEqual(-1.5F, reader.Read<float>(), 0.0F);
    Assert::IsTrue(reader.Read<bool>());
    Assert::IsTrue(reader.ReadUpTo(Color::Green) == Color::Green);
    Assert::IsTrue(reader.IsComplete());
  }

  TEST_METHOD(NothingFromOutsideIsTrusted)
  {
    Neuron::ByteWriter writer;
    writer.Write(std::numeric_limits<float>::quiet_NaN());
    writer.Write(std::uint8_t{200});
    Neuron::ByteReader notANumber(writer.Bytes());
    Assert::AreEqual(0.0F, notANumber.Read<float>(), 0.0F);
    Assert::IsTrue(notANumber.IsBroken());
    Neuron::ByteReader noSuchColor(writer.Bytes().last(1));
    Assert::IsTrue(noSuchColor.ReadUpTo(Color::Green) == Color::Red);
    Assert::IsTrue(noSuchColor.IsBroken());
    Neuron::ByteReader tooShort(writer.Bytes().first(3));
    Assert::AreEqual(0.0F, tooShort.Read<float>(), 0.0F);
    Assert::IsTrue(tooShort.IsBroken());
  }
};

} // namespace NeuronCoreTests
