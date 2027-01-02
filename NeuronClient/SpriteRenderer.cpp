#include "pch.h"

#include "SpriteRenderer.h"

#include "Debug.h"
#include "GraphicsHelpers.h"
#include "SceneTarget.h"

#include "CompiledShader/SpritePS.h"
#include "CompiledShader/SpriteVS.h"

#include <cstddef>
#include <utility>

using namespace winrt;

namespace Neuron
{

  namespace
  {

    /// The lights of one frame. They stand behind the sprites in the same buffer.
    struct LightBlock
    {
      std::uint32_t lightCount;
      std::array<std::uint32_t, 3> padding;
      std::array<Light, SpriteRenderer::MAX_LIGHTS> lights;
    };
    constexpr std::size_t LIGHTS_OFFSET_BYTES = sizeof(Sprite) * SpriteRenderer::MAX_SPRITES;
    static_assert(LIGHTS_OFFSET_BYTES % D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT == 0);
    constexpr std::size_t FRAME_BYTES = LIGHTS_OFFSET_BYTES + sizeof(LightBlock);

    /// Records the copy of one image into a new texture. The buffer it is copied from joins _uploads and must outlive the copy.
    com_ptr<ID3D12Resource> UploadTexture(ID3D12Device* _device, ID3D12GraphicsCommandList* _commands, const Image& _image,
                                          std::vector<com_ptr<ID3D12Resource>>& _uploads)
    {
      D3D12_RESOURCE_DESC desc = TextureDesc(_image.widthPixels, _image.heightPixels, D3D12_RESOURCE_FLAG_NONE);
      desc.DepthOrArraySize = static_cast<UINT16>(_image.sliceCount);
      const D3D12_HEAP_PROPERTIES defaultHeap = HeapOf(D3D12_HEAP_TYPE_DEFAULT);
      com_ptr<ID3D12Resource> texture;
      check_hresult(_device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                     IID_PPV_ARGS(texture.put())));

      std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints(_image.sliceCount);
      std::uint64_t uploadBytes = 0;
      _device->GetCopyableFootprints(&desc, 0, _image.sliceCount, 0, footprints.data(), nullptr, nullptr, &uploadBytes);
      const D3D12_HEAP_PROPERTIES uploadHeap = HeapOf(D3D12_HEAP_TYPE_UPLOAD);
      const D3D12_RESOURCE_DESC uploadDesc = BufferDesc(uploadBytes);
      com_ptr<ID3D12Resource> upload;
      check_hresult(_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &uploadDesc, D3D12_RESOURCE_STATE_GENERIC_READ,
                                                     nullptr, IID_PPV_ARGS(upload.put())));
      void* mapped = nullptr;
      const D3D12_RANGE nothingRead{};
      check_hresult(upload->Map(0, &nothingRead, &mapped));
      const std::size_t rowBytes = std::size_t{_image.widthPixels} * 4;
      const std::byte* row = _image.bytes.data();
      for (std::uint32_t slice = 0; slice < _image.sliceCount; ++slice)
      {
        std::byte* target = static_cast<std::byte*>(mapped) + footprints[slice].Offset;
        for (std::uint32_t y = 0; y < _image.heightPixels; ++y)
        {
          std::memcpy(target, row, rowBytes);
          target += footprints[slice].Footprint.RowPitch;
          row += rowBytes;
        }
      }
      upload->Unmap(0, nullptr);

      for (std::uint32_t slice = 0; slice < _image.sliceCount; ++slice)
      {
        D3D12_TEXTURE_COPY_LOCATION target{};
        target.pResource = texture.get();
        target.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        target.SubresourceIndex = slice;
        D3D12_TEXTURE_COPY_LOCATION source{};
        source.pResource = upload.get();
        source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        source.PlacedFootprint = footprints[slice];
        _commands->CopyTextureRegion(&target, 0, 0, 0, &source, nullptr);
      }
      Transition(_commands, texture.get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
      _uploads.push_back(std::move(upload));
      return texture;
    }

  } // namespace

  SpriteRenderer::SpriteRenderer(GraphicsDevice& _graphics, std::span<const Image> _textures, const Image& _palette)
    : m_paletteCount(_palette.sliceCount)
  {
    ID3D12Device* device = _graphics.Device();
    CreatePipeline(device);
    UploadTextures(_graphics, _textures, _palette);

    const D3D12_HEAP_PROPERTIES heap = HeapOf(D3D12_HEAP_TYPE_UPLOAD);
    const D3D12_RESOURCE_DESC desc = BufferDesc(FRAME_BYTES);
    for (std::uint32_t slot = 0; slot < FRAME_COUNT; ++slot)
    {
      check_hresult(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                    IID_PPV_ARGS(m_instances[slot].put())));
      const D3D12_RANGE nothingRead{};
      check_hresult(m_instances[slot]->Map(0, &nothingRead, &m_mappedInstances[slot]));
    }
  }

  void SpriteRenderer::CreatePipeline(ID3D12Device* _device)
  {
    std::array<D3D12_DESCRIPTOR_RANGE, 2> ranges{};
    ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    ranges[0].NumDescriptors = MAX_TEXTURES;
    ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; // The palette, behind the textures.
    ranges[1].NumDescriptors = 1;
    ranges[1].RegisterSpace = 1;
    ranges[1].OffsetInDescriptorsFromTableStart = MAX_TEXTURES;

    std::array<D3D12_ROOT_PARAMETER, 3> parameters{};
    parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parameters[0].Constants.Num32BitValues = 2;
    parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[1].DescriptorTable = {static_cast<UINT>(ranges.size()), ranges.data()};
    parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    parameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // The lights.
    parameters[2].Descriptor.ShaderRegister = 1;
    parameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC signatureDesc{};
    signatureDesc.NumParameters = static_cast<UINT>(parameters.size());
    signatureDesc.pParameters = parameters.data();
    signatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    com_ptr<ID3DBlob> blob;
    check_hresult(D3D12SerializeRootSignature(&signatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, blob.put(), nullptr));
    check_hresult(_device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(m_rootSignature.put())));

    constexpr D3D12_INPUT_CLASSIFICATION PER_SPRITE = D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA;
    const std::array<D3D12_INPUT_ELEMENT_DESC, 4> layout{{
      {"TARGET", 0, DXGI_FORMAT_R32G32B32A32_SINT, 0, offsetof(Sprite, x), PER_SPRITE, 1},
      {"SOURCE", 0, DXGI_FORMAT_R32G32B32A32_SINT, 0, offsetof(Sprite, source), PER_SPRITE, 1},
      {"TINT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(Sprite, tint), PER_SPRITE, 1},
      {"PICTURE", 0, DXGI_FORMAT_R32G32B32_UINT, 0, offsetof(Sprite, textureIndex), PER_SPRITE, 1},
    }};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = FlatPipelineDesc(m_rootSignature.get(), g_SpriteVS, g_SpritePS);
    desc.InputLayout = {layout.data(), static_cast<UINT>(layout.size())};
    D3D12_RENDER_TARGET_BLEND_DESC& blend = desc.BlendState.RenderTarget[0];
    blend.BlendEnable = TRUE;
    blend.SrcBlend = D3D12_BLEND_SRC_ALPHA;
    blend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    blend.BlendOp = D3D12_BLEND_OP_ADD;
    blend.SrcBlendAlpha = D3D12_BLEND_ONE;
    blend.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
    blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    check_hresult(_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(m_pipeline.put())));
  }

  void SpriteRenderer::UploadTextures(GraphicsDevice& _graphics, std::span<const Image> _textures, const Image& _palette)
  {
    ASSERT_TEXT(_textures.size() <= MAX_TEXTURES, "The sprite shader has no room for {} textures.", _textures.size());
    ID3D12Device* device = _graphics.Device();
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = MAX_TEXTURES + 1;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    check_hresult(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(m_viewHeap.put())));
    D3D12_CPU_DESCRIPTOR_HANDLE view = m_viewHeap->GetCPUDescriptorHandleForHeapStart();
    const std::uint32_t viewBytes = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    std::vector<com_ptr<ID3D12Resource>> uploads;
    ID3D12GraphicsCommandList* commands = _graphics.BeginFrame();
    for (std::uint32_t i = 0; i <= MAX_TEXTURES; ++i)
    {
      // Places without a texture get an empty view: the simplest hardware wants every one of them filled.
      const bool isPalette = i == MAX_TEXTURES;
      ID3D12Resource* texture = nullptr;
      std::uint32_t sliceCount = 1;
      if (isPalette || i < _textures.size())
      {
        const Image& image = isPalette ? _palette : _textures[i];
        sliceCount = image.sliceCount;
        texture = m_textures.emplace_back(UploadTexture(device, commands, image, uploads)).get();
      }
      D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
      viewDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
      viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
      viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
      viewDesc.Texture2DArray.MipLevels = 1;
      viewDesc.Texture2DArray.ArraySize = sliceCount;
      device->CreateShaderResourceView(texture, &viewDesc, view);
      view.ptr += viewBytes;
    }
    _graphics.EndFrame();
    _graphics.WaitUntilIdle(); // The upload buffers die with this function.
  }

  void SpriteRenderer::Draw(ID3D12GraphicsCommandList* _commands, std::uint32_t _frameSlot, std::span<const Sprite> _sprites,
                            std::span<const Light> _lights)
  {
    DEBUG_WARNING(_sprites.size() > MAX_SPRITES, "Graphics: {} sprites, and only {} are drawn.\n", _sprites.size(), MAX_SPRITES);
    const std::span<const Sprite> drawn = _sprites.first(std::min<std::size_t>(_sprites.size(), MAX_SPRITES));
    if (drawn.empty())
    {
      return;
    }
    DEBUG_ASSERT_TEXT(std::ranges::all_of(drawn, [this](const Sprite& _sprite) { return _sprite.palette <= m_paletteCount; }),
                      "A sprite asks for a palette past the last of {}.", m_paletteCount);
    std::memcpy(m_mappedInstances[_frameSlot], drawn.data(), drawn.size_bytes());
    LightBlock block{};
    block.lightCount = static_cast<std::uint32_t>(std::min<std::size_t>(_lights.size(), MAX_LIGHTS));
    std::ranges::copy(_lights.first(block.lightCount), block.lights.begin());
    std::memcpy(static_cast<std::byte*>(m_mappedInstances[_frameSlot]) + LIGHTS_OFFSET_BYTES, &block, sizeof(block));

    const std::array<float, 2> sceneSize{static_cast<float>(SCENE_WIDTH_PIXELS), static_cast<float>(SCENE_HEIGHT_PIXELS)};
    const D3D12_VERTEX_BUFFER_VIEW view{m_instances[_frameSlot]->GetGPUVirtualAddress(), static_cast<UINT>(drawn.size_bytes()),
                                        sizeof(Sprite)};
    const std::array<ID3D12DescriptorHeap*, 1> heaps{m_viewHeap.get()};
    _commands->SetDescriptorHeaps(static_cast<UINT>(heaps.size()), heaps.data());
    _commands->SetGraphicsRootSignature(m_rootSignature.get());
    _commands->SetGraphicsRoot32BitConstants(0, static_cast<UINT>(sceneSize.size()), sceneSize.data(), 0);
    _commands->SetGraphicsRootDescriptorTable(1, m_viewHeap->GetGPUDescriptorHandleForHeapStart());
    _commands->SetGraphicsRootConstantBufferView(2, m_instances[_frameSlot]->GetGPUVirtualAddress() + LIGHTS_OFFSET_BYTES);
    _commands->SetPipelineState(m_pipeline.get());
    _commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    _commands->IASetVertexBuffers(0, 1, &view);
    _commands->DrawInstanced(4, static_cast<UINT>(drawn.size()), 0, 0);
  }

} // namespace Neuron
