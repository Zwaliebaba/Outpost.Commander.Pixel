#include "pch.h"

#include "SpriteRenderer.h"

#include "GraphicsHelpers.h"
#include "SceneTarget.h"

#include "CompiledShader/SpritePS.h"
#include "CompiledShader/SpriteVS.h"

#include <cstddef>

namespace Engine
{

SpriteRenderer::SpriteRenderer(GraphicsDevice& _graphics, const Image& _sheet)
{
  ID3D12Device* device = _graphics.Device();
  CreatePipeline(device);
  UploadSheet(_graphics, _sheet);

  const D3D12_HEAP_PROPERTIES heap = HeapOf(D3D12_HEAP_TYPE_UPLOAD);
  const D3D12_RESOURCE_DESC desc = BufferDesc(sizeof(Sprite) * std::uint64_t{MAX_SPRITES});
  for (std::uint32_t slot = 0; slot < FRAME_COUNT; ++slot)
  {
    ThrowIfFailed(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                  IID_PPV_ARGS(&m_instances[slot])),
                  "Creating the sprite buffer");
    const D3D12_RANGE nothingRead{};
    ThrowIfFailed(m_instances[slot]->Map(0, &nothingRead, &m_mappedInstances[slot]), "Mapping the sprite buffer");
  }
}

void SpriteRenderer::CreatePipeline(ID3D12Device* _device)
{
  D3D12_DESCRIPTOR_RANGE sheetRange{};
  sheetRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
  sheetRange.NumDescriptors = 1;

  std::array<D3D12_ROOT_PARAMETER, 2> parameters{};
  parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  parameters[0].Constants.Num32BitValues = 2;
  parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
  parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[1].DescriptorTable = {1, &sheetRange};
  parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

  D3D12_ROOT_SIGNATURE_DESC signatureDesc{};
  signatureDesc.NumParameters = static_cast<UINT>(parameters.size());
  signatureDesc.pParameters = parameters.data();
  signatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
  Microsoft::WRL::ComPtr<ID3DBlob> blob;
  ThrowIfFailed(D3D12SerializeRootSignature(&signatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr),
                "Describing the sprite pipeline");
  ThrowIfFailed(_device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature)),
                "Creating the sprite root signature");

  constexpr D3D12_INPUT_CLASSIFICATION PER_SPRITE = D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA;
  const std::array<D3D12_INPUT_ELEMENT_DESC, 3> layout{{
    {"TARGET", 0, DXGI_FORMAT_R32G32B32A32_SINT, 0, offsetof(Sprite, x), PER_SPRITE, 1},
    {"SOURCE", 0, DXGI_FORMAT_R32G32B32A32_SINT, 0, offsetof(Sprite, source), PER_SPRITE, 1},
    {"TINT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(Sprite, tint), PER_SPRITE, 1},
  }};

  D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = FlatPipelineDesc(m_rootSignature.Get(), g_SpriteVS, g_SpritePS);
  desc.InputLayout = {layout.data(), static_cast<UINT>(layout.size())};
  D3D12_RENDER_TARGET_BLEND_DESC& blend = desc.BlendState.RenderTarget[0];
  blend.BlendEnable = TRUE;
  blend.SrcBlend = D3D12_BLEND_SRC_ALPHA;
  blend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
  blend.BlendOp = D3D12_BLEND_OP_ADD;
  blend.SrcBlendAlpha = D3D12_BLEND_ONE;
  blend.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
  blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
  ThrowIfFailed(_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_pipeline)), "Creating the sprite pipeline");
}

void SpriteRenderer::UploadSheet(GraphicsDevice& _graphics, const Image& _sheet)
{
  ID3D12Device* device = _graphics.Device();
  const D3D12_RESOURCE_DESC desc = TextureDesc(_sheet.widthPixels, _sheet.heightPixels, D3D12_RESOURCE_FLAG_NONE);
  const D3D12_HEAP_PROPERTIES defaultHeap = HeapOf(D3D12_HEAP_TYPE_DEFAULT);
  ThrowIfFailed(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                IID_PPV_ARGS(&m_sheet)),
                "Creating the sprite sheet");

  D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
  std::uint64_t uploadBytes = 0;
  device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, nullptr, nullptr, &uploadBytes);

  Microsoft::WRL::ComPtr<ID3D12Resource> upload;
  const D3D12_HEAP_PROPERTIES uploadHeap = HeapOf(D3D12_HEAP_TYPE_UPLOAD);
  const D3D12_RESOURCE_DESC uploadDesc = BufferDesc(uploadBytes);
  ThrowIfFailed(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &uploadDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                IID_PPV_ARGS(&upload)),
                "Creating the sheet upload buffer");
  void* mapped = nullptr;
  const D3D12_RANGE nothingRead{};
  ThrowIfFailed(upload->Map(0, &nothingRead, &mapped), "Mapping the sheet upload buffer");
  const std::size_t rowBytes = std::size_t{_sheet.widthPixels} * 4;
  for (std::size_t row = 0; row < _sheet.heightPixels; ++row)
  {
    std::memcpy(static_cast<std::byte*>(mapped) + row * footprint.Footprint.RowPitch, _sheet.bytes.data() + row * rowBytes, rowBytes);
  }
  upload->Unmap(0, nullptr);

  D3D12_TEXTURE_COPY_LOCATION target{};
  target.pResource = m_sheet.Get();
  target.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  D3D12_TEXTURE_COPY_LOCATION source{};
  source.pResource = upload.Get();
  source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  source.PlacedFootprint = footprint;

  ID3D12GraphicsCommandList* commands = _graphics.BeginFrame();
  commands->CopyTextureRegion(&target, 0, 0, 0, &source, nullptr);
  Transition(commands, m_sheet.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  _graphics.EndFrame();
  _graphics.WaitUntilIdle(); // The upload buffer dies with this function.

  D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
  heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
  heapDesc.NumDescriptors = 1;
  heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  ThrowIfFailed(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_viewHeap)), "Creating the sheet view");
  device->CreateShaderResourceView(m_sheet.Get(), nullptr, m_viewHeap->GetCPUDescriptorHandleForHeapStart());
}

void SpriteRenderer::Draw(ID3D12GraphicsCommandList* _commands, std::uint32_t _frameSlot, std::span<const Sprite> _sprites)
{
  const std::span<const Sprite> drawn = _sprites.first(std::min<std::size_t>(_sprites.size(), MAX_SPRITES));
  if (drawn.empty())
  {
    return;
  }
  std::memcpy(m_mappedInstances[_frameSlot], drawn.data(), drawn.size_bytes());

  const std::array<float, 2> sceneSize{static_cast<float>(SCENE_WIDTH_PIXELS), static_cast<float>(SCENE_HEIGHT_PIXELS)};
  const D3D12_VERTEX_BUFFER_VIEW view{m_instances[_frameSlot]->GetGPUVirtualAddress(), static_cast<UINT>(drawn.size_bytes()),
                                      sizeof(Sprite)};
  const std::array<ID3D12DescriptorHeap*, 1> heaps{m_viewHeap.Get()};
  _commands->SetDescriptorHeaps(static_cast<UINT>(heaps.size()), heaps.data());
  _commands->SetGraphicsRootSignature(m_rootSignature.Get());
  _commands->SetGraphicsRoot32BitConstants(0, static_cast<UINT>(sceneSize.size()), sceneSize.data(), 0);
  _commands->SetGraphicsRootDescriptorTable(1, m_viewHeap->GetGPUDescriptorHandleForHeapStart());
  _commands->SetPipelineState(m_pipeline.Get());
  _commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
  _commands->IASetVertexBuffers(0, 1, &view);
  _commands->DrawInstanced(4, static_cast<UINT>(drawn.size()), 0, 0);
}

} // namespace Engine
