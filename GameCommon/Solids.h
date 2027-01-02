#pragma once

#include "RockField.h"

#include <DirectXMath.h>

#include <span>
#include <vector>

namespace Game
{

  /// Everything in the region that stops a ship and never moves: the rocks first, in their own order, and then the station, the large wreck
  /// with its buoy, and the two wrecks that drift near the courier. Client and server each build it, like the rocks. Only rocks stop a shot
  /// or hide somebody, so whoever asks about those asks the rocks alone.
  ///
  /// The shapes follow the models in Art/, seen from above. Whoever changes a model changes its shape here.
  [[nodiscard]] std::vector<Rock> BuildSolids(std::span<const Rock> _rocks);

  /// Where to go first on the way from one place to another, when the station or the large wreck is in between. They have corners that somebody
  /// who only keeps away from what is near never gets out of.
  [[nodiscard]] DirectX::XMFLOAT2 NextAroundHulls(const DirectX::XMFLOAT2& _here, const DirectX::XMFLOAT2& _goal) noexcept;

} // namespace Game
