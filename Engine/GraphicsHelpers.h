#pragma once

#include "framework.h"

#include <d3d12.h>

#include <cstdint>
#include <span>

namespace Engine
{

/// Throws std::runtime_error naming the step that failed. Everything that calls it runs under the handler in wWinMain.
void ThrowIfFailed(HRESULT _result, const char* _step);

[[nodiscard]] D3D12_HEAP_PROPERTIES HeapOf(D3D12_HEAP_TYPE _type) noexcept;
[[nodiscard]] D3D12_RESOURCE_DESC BufferDesc(std::uint64_t _sizeBytes) noexcept;
[[nodiscard]] D3D12_RESOURCE_DESC TextureDesc(std::uint32_t _widthPixels, std::uint32_t _heightPixels,
                                              D3D12_RESOURCE_FLAGS _flags) noexcept;

void Transition(ID3D12GraphicsCommandList* _commands, ID3D12Resource* _resource, D3D12_RESOURCE_STATES _before,
                D3D12_RESOURCE_STATES _after);

/// The state both pipelines share: no depth, no culling, one RGBA8 target. The caller adds shaders, blending and input.
[[nodiscard]] D3D12_GRAPHICS_PIPELINE_STATE_DESC FlatPipelineDesc(ID3D12RootSignature* _rootSignature, std::span<const BYTE> _vertexShader,
                                                                  std::span<const BYTE> _pixelShader) noexcept;

} // namespace Engine
