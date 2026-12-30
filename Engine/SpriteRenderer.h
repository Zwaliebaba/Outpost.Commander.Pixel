#pragma once

#include "GraphicsDevice.h"
#include "Image.h"
#include "Sprite.h"

#include <array>
#include <cstdint>
#include <span>

namespace Engine
{

/// Draws sprites from one sheet, in the order given.
class SpriteRenderer
{
public:
  static constexpr std::uint32_t MAX_SPRITES = 8192;

  SpriteRenderer(GraphicsDevice& _graphics, const Image& _sheet);

  /// Records the sprites into the open command list. Anything past MAX_SPRITES is dropped.
  void Draw(ID3D12GraphicsCommandList* _commands, std::uint32_t _frameSlot, std::span<const Sprite> _sprites);

private:
  void CreatePipeline(ID3D12Device* _device);
  void UploadSheet(GraphicsDevice& _graphics, const Image& _sheet);

  Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipeline;
  Microsoft::WRL::ComPtr<ID3D12Resource> m_sheet;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_viewHeap;
  std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, FRAME_COUNT> m_instances;
  std::array<void*, FRAME_COUNT> m_mappedInstances{};
};

} // namespace Engine
