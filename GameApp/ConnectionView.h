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

    /// The addresses of this computer help to find out why nobody answers.
    [[nodiscard]] std::span<const Neuron::Sprite> Build(TextId _trouble, std::string_view _address, std::string_view _ownAddresses);
  };

} // namespace Game
