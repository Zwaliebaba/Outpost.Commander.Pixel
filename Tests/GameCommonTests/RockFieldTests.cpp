#include "pch.h"

#include "RockField.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace GameCommonTests
{

TEST_CLASS(RockFieldTests)
{
public:
  TEST_METHOD(ClientAndServerBuildTheSameRocks)
  {
    const std::vector<Game::Rock> first = Game::BuildRockField();
    const std::vector<Game::Rock> second = Game::BuildRockField();
    Assert::IsTrue(first.size() > 60);
    Assert::AreEqual(first.size(), second.size());
    Assert::AreEqual(first.back().position.x, second.back().position.x);
    Assert::AreEqual(first.back().position.y, second.back().position.y);
  }
};

} // namespace GameCommonTests
