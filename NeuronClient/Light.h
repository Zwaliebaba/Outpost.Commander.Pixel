#pragma once

#include <DirectXMath.h>

namespace Neuron
{

  /// Something that lights the surfaces near it, as the GPU reads it. It stands on the plane the ships fly in.
  struct Light
  {
    DirectX::XMFLOAT2 position{}; // In pixels of the scene.
    float reachPixels = 0.0F;     // Beyond this it gives nothing.
    float strength = 0.0F;        // 1 lifts a surface that faces it from black to white.
    DirectX::XMFLOAT3 color{};
    float padding = 0.0F;
  };
  static_assert(sizeof(Light) == 32);

} // namespace Neuron
