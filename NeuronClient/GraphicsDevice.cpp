#include "pch.h"

#include "GraphicsDevice.h"

#include "GraphicsHelpers.h"

namespace Neuron
{

GraphicsDevice::GraphicsDevice(AdapterKind _kind)
{
  using Microsoft::WRL::ComPtr;

#if defined(_DEBUG)
  // Only present where the Graphics Tools feature is installed; its absence is not an error.
  ComPtr<ID3D12Debug> debug;
  if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
  {
    debug->EnableDebugLayer();
  }
#endif

  ThrowIfFailed(CreateDXGIFactory2(0, IID_PPV_ARGS(&m_factory)), "Creating the DXGI factory");

  HRESULT result = E_FAIL;
  if (_kind == AdapterKind::Hardware)
  {
    result = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device));
  }
  if (FAILED(result))
  {
    ComPtr<IDXGIAdapter> warp;
    ThrowIfFailed(m_factory->EnumWarpAdapter(IID_PPV_ARGS(&warp)), "Finding the software adapter");
    ThrowIfFailed(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)), "Creating the Direct3D 12 device");
  }

  const D3D12_COMMAND_QUEUE_DESC queueDesc{};
  ThrowIfFailed(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_queue)), "Creating the command queue");
  ThrowIfFailed(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)), "Creating the fence");
  for (ComPtr<ID3D12CommandAllocator>& allocator : m_allocators)
  {
    ThrowIfFailed(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)),
                  "Creating a command allocator");
  }
  ThrowIfFailed(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_allocators[0].Get(), nullptr, IID_PPV_ARGS(&m_commands)),
                "Creating the command list");
  ThrowIfFailed(m_commands->Close(), "Closing the command list");
}

GraphicsDevice::~GraphicsDevice()
{
  // A destructor must not throw. If the device is gone there is nothing left to wait for.
  const std::uint64_t value = m_lastFenceValue + 1;
  if (m_queue != nullptr && m_fence != nullptr && SUCCEEDED(m_queue->Signal(m_fence.Get(), value)) && m_fence->GetCompletedValue() < value)
  {
    m_fence->SetEventOnCompletion(value, nullptr);
  }
}

ID3D12GraphicsCommandList* GraphicsDevice::BeginFrame()
{
  WaitFor(m_slotFenceValues[m_frameSlot]);
  ID3D12CommandAllocator* allocator = m_allocators[m_frameSlot].Get();
  ThrowIfFailed(allocator->Reset(), "Resetting the command allocator");
  ThrowIfFailed(m_commands->Reset(allocator, nullptr), "Resetting the command list");
  return m_commands.Get();
}

void GraphicsDevice::EndFrame()
{
  ThrowIfFailed(m_commands->Close(), "Closing the command list");
  const std::array<ID3D12CommandList*, 1> lists{m_commands.Get()};
  m_queue->ExecuteCommandLists(static_cast<UINT>(lists.size()), lists.data());
  ++m_lastFenceValue;
  ThrowIfFailed(m_queue->Signal(m_fence.Get(), m_lastFenceValue), "Signaling the fence");
  m_slotFenceValues[m_frameSlot] = m_lastFenceValue;
  m_frameSlot = (m_frameSlot + 1) % FRAME_COUNT;
}

void GraphicsDevice::WaitUntilIdle()
{
  ++m_lastFenceValue;
  ThrowIfFailed(m_queue->Signal(m_fence.Get(), m_lastFenceValue), "Signaling the fence");
  WaitFor(m_lastFenceValue);
}

void GraphicsDevice::WaitFor(std::uint64_t _fenceValue)
{
  if (m_fence->GetCompletedValue() < _fenceValue)
  {
    // Without an event this call returns only once the value is reached.
    ThrowIfFailed(m_fence->SetEventOnCompletion(_fenceValue, nullptr), "Waiting for the GPU");
  }
}

} // namespace Neuron
