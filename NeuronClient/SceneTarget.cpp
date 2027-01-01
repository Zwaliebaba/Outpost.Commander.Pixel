#include "pch.h"

#include "SceneTarget.h"

#include "GraphicsHelpers.h"

namespace Neuron
{

  namespace
  {
    constexpr D3D12_CLEAR_VALUE CLEAR_VALUE{DXGI_FORMAT_R8G8B8A8_UNORM, {{8.0F / 255.0F, 7.0F / 255.0F, 18.0F / 255.0F, 1.0F}}};
  } // namespace

  SceneTarget::SceneTarget(ID3D12Device* _device)
  {
    const D3D12_HEAP_PROPERTIES heap = HeapOf(D3D12_HEAP_TYPE_DEFAULT);
    const D3D12_RESOURCE_DESC desc = TextureDesc(SCENE_WIDTH_PIXELS, SCENE_HEIGHT_PIXELS, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    winrt::check_hresult(_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
                                                          &CLEAR_VALUE, IID_PPV_ARGS(m_texture.put())));

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    heapDesc.NumDescriptors = 1;
    winrt::check_hresult(_device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(m_targetHeap.put())));
    _device->CreateRenderTargetView(m_texture.get(), nullptr, m_targetHeap->GetCPUDescriptorHandleForHeapStart());
  }

  void SceneTarget::Begin(ID3D12GraphicsCommandList* _commands)
  {
    Transition(_commands, m_texture.get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    const D3D12_CPU_DESCRIPTOR_HANDLE view = m_targetHeap->GetCPUDescriptorHandleForHeapStart();
    const D3D12_VIEWPORT viewport{0.0F, 0.0F, static_cast<float>(SCENE_WIDTH_PIXELS), static_cast<float>(SCENE_HEIGHT_PIXELS), 0.0F, 1.0F};
    const D3D12_RECT scissor{0, 0, static_cast<LONG>(SCENE_WIDTH_PIXELS), static_cast<LONG>(SCENE_HEIGHT_PIXELS)};
    _commands->OMSetRenderTargets(1, &view, FALSE, nullptr);
    _commands->ClearRenderTargetView(view, &CLEAR_VALUE.Color[0], 0, nullptr);
    _commands->RSSetViewports(1, &viewport);
    _commands->RSSetScissorRects(1, &scissor);
  }

  void SceneTarget::End(ID3D12GraphicsCommandList* _commands)
  {
    Transition(_commands, m_texture.get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  }

} // namespace Neuron
