#include "pch.h"

#include "Json.h"

#include <stdexcept>
#include <string>
#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  namespace
  {

    /// What ParseJson says about a text that is wrong. Empty when it takes it.
    std::string ProblemWith(std::string_view _text)
    {
      try
      {
        static_cast<void>(ParseJson(_text));
        return {};
      }
      catch (const std::runtime_error& error)
      {
        return error.what();
      }
    }

  } // namespace

  TEST_CLASS(JsonTests)
  {
  public:
    TEST_METHOD(EveryKindOfValueIsRead)
    {
      const JsonValue file = ParseJson("\xEF\xBB\xBF{ \"a\": -12.5e1, \"b\": [true, false, null, {}],\r\n\t\"c\": \"x\" }");
      const auto* members = file.As<std::vector<JsonMember>>();
      Assert::IsNotNull(members);
      Assert::AreEqual(std::size_t{3}, members->size());
      Assert::AreEqual(std::string("a"), (*members)[0].name);
      Assert::AreEqual(-125.0, *(*members)[0].value.As<double>());
      const auto* list = (*members)[1].value.As<std::vector<JsonValue>>();
      Assert::IsNotNull(list);
      Assert::AreEqual(std::size_t{4}, list->size());
      Assert::IsTrue(*(*list)[0].As<bool>());
      Assert::IsFalse(*(*list)[1].As<bool>());
      Assert::IsNotNull((*list)[2].As<std::nullptr_t>());
      Assert::AreEqual(std::string("x"), *(*members)[2].value.As<std::string>());
      Assert::IsNull((*members)[2].value.As<double>());
    }

    TEST_METHOD(EscapesBecomeTheirCharacters)
    {
      const JsonValue text = ParseJson(R"("a\"\\\/\n\u0041\u00e9\u20ac\ud83d\ude80")");
      Assert::AreEqual(std::string("a\"\\/\nA\xC3\xA9\xE2\x82\xAC\xF0\x9F\x9A\x80"), *text.As<std::string>());
    }

    TEST_METHOD(AMistakeIsFoundOnItsLine)
    {
      Assert::AreEqual(std::string("Line 3: a , or a } is missing."), ProblemWith("{\n\"a\": 1\n\"b\": 2 }"));
      Assert::AreEqual(std::string("Line 2: a is there twice."), ProblemWith("{ \"a\": 1,\n\"a\": 2 }"));
    }

    TEST_METHOD(WhatIsNotJsonIsRefused)
    {
      for (const std::string_view text :
           {"",    "{",   "[1,]",    "{\"a\":1,}", "01",          "1.",          ".5",       "+1",  "1e",    "nan",   "inf",
            "tru", "\"a", "\"\\x\"", "\"\\u12\"",  "\"\\ud83d\"", "\"\\ude80\"", "\"a\nb\"", "1 2", "{a:1}", "1e999", "// no\n1"})
      {
        Assert::IsFalse(ProblemWith(text).empty(), std::wstring(text.begin(), text.end()).c_str());
      }
      Assert::IsFalse(ProblemWith(std::string(100000, '[')).empty()); // And without a stack overflow.
    }
  };

} // namespace NeuronCoreTests
