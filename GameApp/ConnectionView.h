#pragma once

#include "GameCanvas.h"
#include "GameTexts.h"
#include "Sprite.h"

#include <span>
#include <string_view>

namespace Game
{

  /// What is on the screen while there is no server to play on, and why.
  class ConnectionView : private GameCanvas
  {
  public:
    explicit ConnectionView(const GameTextures& _textures);

    [[nodiscard]] std::span<const Neuron::Sprite> Build(TextId _trouble, std::string_view _address);
  };

} // namespace Game
