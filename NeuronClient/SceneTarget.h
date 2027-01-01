#pragma once

#include "NeuronCore.h"
#include "SceneSize.h"

#include <d3d12.h>
#include <winrt/base.h>

namespace Neuron
{

  /// The texture the game is drawn into. Between Begin and End it is a render target, otherwise a shader can read it.
  class SceneTarget
  {
  public:
    explicit SceneTarget(ID3D12Device* _device);

    void Begin(ID3D12GraphicsCommandList* _commands);
    void End(ID3D12GraphicsCommandList* _commands);

    [[nodiscard]] ID3D12Resource* Texture() const noexcept
    {
      return m_texture.get();
    }

  private:
    winrt::com_ptr<ID3D12Resource> m_texture;
    winrt::com_ptr<ID3D12DescriptorHeap> m_targetHeap;
  };

} // namespace Neuron
