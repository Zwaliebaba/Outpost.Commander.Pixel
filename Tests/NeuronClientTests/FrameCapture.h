#pragma once

#include "GraphicsDevice.h"
#include "GraphicsHelpers.h"
#include "SceneTarget.h"
#include "SpriteRenderer.h"

#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

// Shared by every test library that looks at what was drawn.
namespace NeuronClientTests
{

/// The instance of this test library.
inline HINSTANCE ThisLibrary()
{
  HMODULE module = nullptr;
  GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                     reinterpret_cast<const wchar_t*>(&ThisLibrary), &module);
  return module;
}

/// Draws one frame on the software adapter and copies it back to memory.
inline std::vector<std::uint32_t> RenderFrame(Neuron::GraphicsDevice& _graphics, Neuron::SceneTarget& _scene,
                                              Neuron::SpriteRenderer& _sprites, std::span<const Neuron::Sprite> _frame,
                                              std::span<const Neuron::Light> _lights = {})
{
  constexpr std::uint32_t ROW_BYTES = Neuron::SCENE_WIDTH_PIXELS * 4; // 2560, a multiple of the 256 the copy asks for.
  const D3D12_HEAP_PROPERTIES heap = Neuron::HeapOf(D3D12_HEAP_TYPE_READBACK);
  const D3D12_RESOURCE_DESC desc = Neuron::BufferDesc(std::uint64_t{ROW_BYTES} * Neuron::SCENE_HEIGHT_PIXELS);
  Microsoft::WRL::ComPtr<ID3D12Resource> readback;
  Neuron::ThrowIfFailed(_graphics.Device()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST,
                                                                    nullptr, IID_PPV_ARGS(&readback)),
                        "Creating the readback buffer");

  const std::uint32_t slot = _graphics.FrameSlot();
  ID3D12GraphicsCommandList* commands = _graphics.BeginFrame();
  _scene.Begin(commands);
  _sprites.Draw(commands, slot, _frame, _lights);
  _scene.End(commands);
  Neuron::Transition(commands, _scene.Texture(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
  D3D12_TEXTURE_COPY_LOCATION source{};
  source.pResource = _scene.Texture();
  source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  D3D12_TEXTURE_COPY_LOCATION target{};
  target.pResource = readback.Get();
  target.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  target.PlacedFootprint.Footprint = {DXGI_FORMAT_R8G8B8A8_UNORM, Neuron::SCENE_WIDTH_PIXELS, Neuron::SCENE_HEIGHT_PIXELS, 1, ROW_BYTES};
  commands->CopyTextureRegion(&target, 0, 0, 0, &source, nullptr);
  Neuron::Transition(commands, _scene.Texture(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  _graphics.EndFrame();
  _graphics.WaitUntilIdle();

  std::vector<std::uint32_t> pixels(std::size_t{Neuron::SCENE_WIDTH_PIXELS} * Neuron::SCENE_HEIGHT_PIXELS);
  void* mapped = nullptr;
  Neuron::ThrowIfFailed(readback->Map(0, nullptr, &mapped), "Mapping the readback buffer");
  std::memcpy(pixels.data(), mapped, pixels.size() * sizeof(std::uint32_t));
  const D3D12_RANGE nothingWritten{};
  readback->Unmap(0, &nothingWritten);
  return pixels;
}

} // namespace NeuronClientTests
