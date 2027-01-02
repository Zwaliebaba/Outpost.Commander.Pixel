#pragma once

#include "GraphicsDevice.h"
#include "Image.h"
#include "Light.h"
#include "Sprite.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace Neuron
{

  /// Draws sprites from any of its textures in one call, in the order given.
  class SpriteRenderer
  {
  public:
    static constexpr std::uint32_t MAX_SPRITES = 8192;
    static constexpr std::uint32_t MAX_TEXTURES = 64; // SpritePS.hlsl has the same number.
    static constexpr std::uint32_t MAX_LIGHTS = 32;   // This one as well.

    /// A sprite names a texture by its place in _textures. The palette has one row per material, one column
    /// per step of light, and one slice for each set of colors.
    SpriteRenderer(GraphicsDevice& _graphics, std::span<const Image> _textures, const Image& _palette);

    /// Records the sprites into the open command list. Anything past MAX_SPRITES or MAX_LIGHTS is dropped. Only sprites with
    /// a palette take light.
    void Draw(ID3D12GraphicsCommandList* _commands, std::uint32_t _frameSlot, std::span<const Sprite> _sprites,
              std::span<const Light> _lights = {});

  private:
    void CreatePipeline(ID3D12Device* _device);
    void UploadTextures(GraphicsDevice& _graphics, std::span<const Image> _textures, const Image& _palette);

    std::uint32_t m_paletteCount = 0;
    winrt::com_ptr<ID3D12RootSignature> m_rootSignature;
    winrt::com_ptr<ID3D12PipelineState> m_pipeline;
    std::vector<winrt::com_ptr<ID3D12Resource>> m_textures; // The palette is the last one.
    winrt::com_ptr<ID3D12DescriptorHeap> m_viewHeap;
    std::array<winrt::com_ptr<ID3D12Resource>, FRAME_COUNT> m_instances;
    std::array<void*, FRAME_COUNT> m_mappedInstances{};
  };

} // namespace Neuron
