#include "pch.h"

#include "RockField.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameCommonTests
{

  TEST_CLASS(RockFieldTests)
  {
  public:
    TEST_METHOD(ClientAndServerBuildTheSameRocks)
    {
      const std::vector<Rock> first = BuildRockField();
      const std::vector<Rock> second = BuildRockField();
      Assert::IsTrue(first.size() > 60 && first.size() < 90);
      Assert::AreEqual(first.size(), second.size());
      Assert::AreEqual(first.back().position.x, second.back().position.x);
      Assert::AreEqual(first.back().position.y, second.back().position.y);
    }

    TEST_METHOD(RocksToHideBehindStayWhereRaidersKeepTo)
    {
      const std::vector<Rock> rocks = BuildRockField();
      constexpr std::array<DirectX::XMFLOAT2, 3> POSTS{{{360.0F, -240.0F}, {-190.0F, 330.0F}, {-420.0F, -300.0F}}};
      for (const DirectX::XMFLOAT2& post : POSTS)
      {
        const auto isCover = [&](const Rock& _rock)
        { return _rock.radiusUnits > 15.0F && std::hypot(_rock.position.x - post.x, _rock.position.y - post.y) < 170.0F; };
        Assert::IsTrue(std::ranges::count_if(rocks, isCover) >= 2);
      }
    }
  };

} // namespace GameCommonTests
