#include "pch.h"

#include "Presenter.h"

#include "GraphicsHelpers.h"

#include "CompiledShader/PresentPS.h"
#include "CompiledShader/PresentVS.h"

namespace Neuron
{

ScenePlacement PlaceScene(std::uint32_t _windowWidthPixels, std::uint32_t _windowHeightPixels) noexcept
{
  const std::uint32_t fits = std::min(_windowWidthPixels / SCENE_WIDTH_PIXELS, _windowHeightPixels / SCENE_HEIGHT_PIXELS);
  ScenePlacement placement;
  placement.scale = static_cast<std::int32_t>(std::max(fits, 1U));
  placement.x = (static_cast<std::int32_t>(_windowWidthPixels) - static_cast<std::int32_t>(SCENE_WIDTH_PIXELS) * placement.scale) / 2;
  placement.y = (static_cast<std::int32_t>(_windowHeightPixels) - static_cast<std::int32_t>(SCENE_HEIGHT_PIXELS) * placement.scale) / 2;
  return placement;
}

Presenter::Presenter(GraphicsDevice& _graphics, HWND _window, const SceneTarget& _scene)
  : m_graphics(_graphics)
{
  using Microsoft::WRL::ComPtr;

  DXGI_SWAP_CHAIN_DESC1 desc{};
  desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  desc.SampleDesc.Count = 1;
  desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  desc.BufferCount = FRAME_COUNT;
  desc.Scaling = DXGI_SCALING_NONE;
  desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  ComPtr<IDXGISwapChain1> swapChain;
  ThrowIfFailed(m_graphics.Factory()->CreateSwapChainForHwnd(m_graphics.Queue(), _window, &desc, nullptr, nullptr, &swapChain),
                "Creating the swap chain");
  // The window handles its own full screen, on F11.
  ThrowIfFailed(m_graphics.Factory()->MakeWindowAssociation(_window, DXGI_MWA_NO_ALT_ENTER), "Configuring the swap chain");
  ThrowIfFailed(swapChain.As(&m_swapChain), "Querying the swap chain");

  D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
  heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  heapDesc.NumDescriptors = FRAME_COUNT;
  ThrowIfFailed(m_graphics.Device()->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_targetHeap)), "Creating the window target views");
  m_targetStepBytes = m_graphics.Device()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  CreateTargets();
  CreatePipeline(_scene);
}

void Presenter::CreatePipeline(const SceneTarget& _scene)
{
  ID3D12Device* device = m_graphics.Device();

  D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
  heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
  heapDesc.NumDescriptors = 1;
  heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  ThrowIfFailed(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_viewHeap)), "Creating the scene view");
  device->CreateShaderResourceView(_scene.Texture(), nullptr, m_viewHeap->GetCPUDescriptorHandleForHeapStart());

  D3D12_DESCRIPTOR_RANGE sceneRange{};
  sceneRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
  sceneRange.NumDescriptors = 1;
  std::array<D3D12_ROOT_PARAMETER, 2> parameters{};
  parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  parameters[0].Constants.Num32BitValues = sizeof(ScenePlacement) / sizeof(std::int32_t);
  parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
  parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  parameters[1].DescriptorTable = {1, &sceneRange};
  parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

  D3D12_ROOT_SIGNATURE_DESC signatureDesc{};
  signatureDesc.NumParameters = static_cast<UINT>(parameters.size());
  signatureDesc.pParameters = parameters.data();
  Microsoft::WRL::ComPtr<ID3DBlob> blob;
  ThrowIfFailed(D3D12SerializeRootSignature(&signatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr),
                "Describing the present pipeline");
  ThrowIfFailed(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature)),
                "Creating the present root signature");

  const D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = FlatPipelineDesc(m_rootSignature.Get(), g_PresentVS, g_PresentPS);
  ThrowIfFailed(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_pipeline)), "Creating the present pipeline");
}

void Presenter::CreateTargets()
{
  DXGI_SWAP_CHAIN_DESC1 desc{};
  ThrowIfFailed(m_swapChain->GetDesc1(&desc), "Reading the swap chain");
  m_widthPixels = desc.Width;
  m_heightPixels = desc.Height;
  D3D12_CPU_DESCRIPTOR_HANDLE view = m_targetHeap->GetCPUDescriptorHandleForHeapStart();
  for (std::uint32_t i = 0; i < FRAME_COUNT; ++i)
  {
    ThrowIfFailed(m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_targets[i])), "Opening a window target");
    m_graphics.Device()->CreateRenderTargetView(m_targets[i].Get(), nullptr, view);
    view.ptr += m_targetStepBytes;
  }
}

void Presenter::Resize(std::uint32_t _widthPixels, std::uint32_t _heightPixels)
{
  if (_widthPixels == 0 || _heightPixels == 0 || (_widthPixels == m_widthPixels && _heightPixels == m_heightPixels))
  {
    return;
  }
  m_graphics.WaitUntilIdle();
  for (Microsoft::WRL::ComPtr<ID3D12Resource>& target : m_targets)
  {
    target.Reset();
  }
  ThrowIfFailed(m_swapChain->ResizeBuffers(FRAME_COUNT, _widthPixels, _heightPixels, DXGI_FORMAT_UNKNOWN, 0), "Resizing the swap chain");
  CreateTargets();
}

void Presenter::Draw(ID3D12GraphicsCommandList* _commands)
{
  const UINT index = m_swapChain->GetCurrentBackBufferIndex();
  ID3D12Resource* target = m_targets[index].Get();
  D3D12_CPU_DESCRIPTOR_HANDLE view = m_targetHeap->GetCPUDescriptorHandleForHeapStart();
  view.ptr += std::size_t{index} * m_targetStepBytes;
  Transition(_commands, target, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
  constexpr std::array<float, 4> BLACK{0.0F, 0.0F, 0.0F, 1.0F};
  _commands->OMSetRenderTargets(1, &view, FALSE, nullptr);
  _commands->ClearRenderTargetView(view, BLACK.data(), 0, nullptr);

  const ScenePlacement placement = PlaceScene(m_widthPixels, m_heightPixels);
  const D3D12_VIEWPORT viewport{0.0F, 0.0F, static_cast<float>(m_widthPixels), static_cast<float>(m_heightPixels), 0.0F, 1.0F};
  const D3D12_RECT scissor{placement.x, placement.y, placement.x + static_cast<LONG>(SCENE_WIDTH_PIXELS) * placement.scale,
                           placement.y + static_cast<LONG>(SCENE_HEIGHT_PIXELS) * placement.scale};
  const std::array<ID3D12DescriptorHeap*, 1> heaps{m_viewHeap.Get()};
  _commands->RSSetViewports(1, &viewport);
  _commands->RSSetScissorRects(1, &scissor);
  _commands->SetDescriptorHeaps(static_cast<UINT>(heaps.size()), heaps.data());
  _commands->SetGraphicsRootSignature(m_rootSignature.Get());
  _commands->SetGraphicsRoot32BitConstants(0, sizeof(ScenePlacement) / sizeof(std::int32_t), &placement, 0);
  _commands->SetGraphicsRootDescriptorTable(1, m_viewHeap->GetGPUDescriptorHandleForHeapStart());
  _commands->SetPipelineState(m_pipeline.Get());
  _commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  _commands->DrawInstanced(3, 1, 0, 0);
  Transition(_commands, target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
}

void Presenter::Present()
{
  ThrowIfFailed(m_swapChain->Present(1, 0), "Presenting the frame");
}

} // namespace Neuron
