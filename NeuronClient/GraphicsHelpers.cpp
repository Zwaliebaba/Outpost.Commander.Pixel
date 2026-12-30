#include "pch.h"

#include "GraphicsHelpers.h"

#include <format>

namespace Neuron
{

void ThrowIfFailed(HRESULT _result, const char* _step)
{
  if (FAILED(_result))
  {
    throw std::runtime_error(std::format("{} failed with 0x{:08X}.", _step, static_cast<std::uint32_t>(_result)));
  }
}

D3D12_HEAP_PROPERTIES HeapOf(D3D12_HEAP_TYPE _type) noexcept
{
  return {_type, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
}

D3D12_RESOURCE_DESC BufferDesc(std::uint64_t _sizeBytes) noexcept
{
  D3D12_RESOURCE_DESC desc{};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  desc.Width = _sizeBytes;
  desc.Height = 1;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  return desc;
}

D3D12_RESOURCE_DESC TextureDesc(std::uint32_t _widthPixels, std::uint32_t _heightPixels, D3D12_RESOURCE_FLAGS _flags) noexcept
{
  D3D12_RESOURCE_DESC desc{};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  desc.Width = _widthPixels;
  desc.Height = _heightPixels;
  desc.DepthOrArraySize = 1;
  desc.MipLevels = 1;
  desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  desc.SampleDesc.Count = 1;
  desc.Flags = _flags;
  return desc;
}

void Transition(ID3D12GraphicsCommandList* _commands, ID3D12Resource* _resource, D3D12_RESOURCE_STATES _before,
                D3D12_RESOURCE_STATES _after)
{
  D3D12_RESOURCE_BARRIER barrier{};
  barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  barrier.Transition.pResource = _resource;
  barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  barrier.Transition.StateBefore = _before;
  barrier.Transition.StateAfter = _after;
  _commands->ResourceBarrier(1, &barrier);
}

D3D12_GRAPHICS_PIPELINE_STATE_DESC FlatPipelineDesc(ID3D12RootSignature* _rootSignature, std::span<const BYTE> _vertexShader,
                                                    std::span<const BYTE> _pixelShader) noexcept
{
  // Zero means "not used" for blending, depth and stencil while they are off, although their enums name no zero.
  D3D12_GRAPHICS_PIPELINE_STATE_DESC desc;
  std::memset(&desc, 0, sizeof(desc));
  desc.pRootSignature = _rootSignature;
  desc.VS = {_vertexShader.data(), _vertexShader.size()};
  desc.PS = {_pixelShader.data(), _pixelShader.size()};
  desc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
  desc.SampleMask = UINT_MAX;
  desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
  desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
  desc.RasterizerState.DepthClipEnable = TRUE;
  desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
  desc.NumRenderTargets = 1;
  desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
  desc.SampleDesc.Count = 1;
  return desc;
}

} // namespace Neuron
