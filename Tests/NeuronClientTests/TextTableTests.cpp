#include "pch.h"

#include "TextTable.h"

#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronClientTests
{

  namespace
  {

    template <typename Fn> std::string MessageOf(const Fn& _function)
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

  TEST_CLASS(TextTableTests)
  {
  public:
    TEST_METHOD(TheWayToATextIsItsId)
    {
      TextTable table(R"({"skill": {"lance": {"name": "Lance"}}, "title": "Hello"})");
      const std::string_view name = table.Take("skill.lance.name");
      const TextTable moved = std::move(table);
      Assert::IsTrue(name == "Lance"); // It did not move with the table.
      Assert::IsTrue(MessageOf([&] { moved.RefuseUntaken(); }).contains("title"));
    }

    TEST_METHOD(AMistakeNamesTheText)
    {
      TextTable table(R"({"skill": {"lance": ""}})");
      Assert::IsTrue(MessageOf([&] { static_cast<void>(table.Take("skill.lance")); }).contains("skill.lance"));
      Assert::IsTrue(MessageOf([&] { static_cast<void>(table.Take("skill.burner")); }).contains("skill.burner"));
      Assert::IsTrue(MessageOf([] { TextTable(R"({"skill": {"count": 3}})"); }).contains("skill.count"));
      Assert::IsTrue(MessageOf([] { TextTable(R"({"a": {"b": "1"}, "a.b": "2"})"); }).contains("a.b"));
    }

    TEST_METHOD(InAListTheWayIsANumber)
    {
      TextTable table(R"({"scene": [{"ines": "Hello"}, "Bye"]})");
      Assert::IsTrue(table.Take("scene.0.ines") == "Hello" && table.Find("scene.1") == "Bye");
      Assert::IsFalse(table.Find("scene.2").has_value());
      table.RefuseUntaken();
    }

    TEST_METHOD(ALetterMayBeTwoBytes)
    {
      Assert::AreEqual(std::size_t{3}, LetterCount("\xC3\xA9\xC3\xA9n"));
      Assert::IsTrue(Capitalized("warm") == "Warm" && Capitalized("\xC3\xA9"
                                                                  "en") == "\xC3\x89"
                                                                           "en");
      Assert::IsTrue(Capitalized("").empty() && Capitalized("3 m") == "3 m" && Capitalized("\xC3\x9F") == "\xC3\x9F");
    }

    TEST_METHOD(EachLanguageHasItsOwnOrder)
    {
      const std::string done = "2";
      const std::string all = "3";
      Assert::IsTrue(FillText("{done} of {all}", {{"done", done}, {"all", all}}) == "2 of 3");
      Assert::IsTrue(FillText("Of {all}: {done}!", {{"done", done}, {"all", all}}) == "Of 3: 2!");
      Assert::IsTrue(FillText("{done} {wrong} {", {{"done", done}}) == "2 {wrong} {");
      Assert::IsTrue(FillText("{done}", {{"done", "{all}"}, {"all", all}}) == "{all}"); // A value is not filled in again.
    }
  };

} // namespace NeuronClientTests
