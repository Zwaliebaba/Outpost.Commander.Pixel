#include "pch.h"

#include "GraphicsDevice.h"

#include "Debug.h"
#include "GraphicsHelpers.h"

using namespace winrt;

namespace Neuron
{

  GraphicsDevice::GraphicsDevice(AdapterKind _kind)
  {
#if defined(_DEBUG)
    // Only present where the Graphics Tools feature is installed; its absence is not an error.
    com_ptr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(debug.put()))))
    {
      debug->EnableDebugLayer();
    }
    else
    {
      DebugTrace("Graphics: no debug layer. It comes with the Graphics Tools of Windows.\n");
    }
#endif

    check_hresult(CreateDXGIFactory2(0, IID_PPV_ARGS(m_factory.put())));

    HRESULT result = E_FAIL;
    if (_kind == AdapterKind::Hardware)
    {
      result = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(m_device.put()));
    }
    if (FAILED(result))
    {
      DEBUG_WARNING(_kind == AdapterKind::Hardware, "Graphics: no graphics card for Direct3D 12 (0x{:08X}), so the processor draws.\n",
                    static_cast<std::uint32_t>(result));
      com_ptr<IDXGIAdapter> warp;
      check_hresult(m_factory->EnumWarpAdapter(IID_PPV_ARGS(warp.put())));
      check_hresult(D3D12CreateDevice(warp.get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(m_device.put())));
    }

    const D3D12_COMMAND_QUEUE_DESC queueDesc{};
    check_hresult(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(m_queue.put())));
    check_hresult(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(m_fence.put())));
    for (com_ptr<ID3D12CommandAllocator>& allocator : m_allocators)
    {
      check_hresult(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(allocator.put())));
    }
    check_hresult(
      m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_allocators[0].get(), nullptr, IID_PPV_ARGS(m_commands.put())));
    check_hresult(m_commands->Close());
  }

  GraphicsDevice::~GraphicsDevice()
  {
    // A destructor must not throw. If the device is gone there is nothing left to wait for.
    const std::uint64_t value = m_lastFenceValue + 1;
    if (m_queue != nullptr && m_fence != nullptr && SUCCEEDED(m_queue->Signal(m_fence.get(), value)) &&
        m_fence->GetCompletedValue() < value)
    {
      m_fence->SetEventOnCompletion(value, nullptr);
    }
  }

  ID3D12GraphicsCommandList* GraphicsDevice::BeginFrame()
  {
    WaitFor(m_slotFenceValues[m_frameSlot]);
    ID3D12CommandAllocator* allocator = m_allocators[m_frameSlot].get();
    check_hresult(allocator->Reset());
    check_hresult(m_commands->Reset(allocator, nullptr));
    return m_commands.get();
  }

  void GraphicsDevice::EndFrame()
  {
    check_hresult(m_commands->Close());
    const std::array<ID3D12CommandList*, 1> lists{m_commands.get()};
    m_queue->ExecuteCommandLists(static_cast<UINT>(lists.size()), lists.data());
    ++m_lastFenceValue;
    check_hresult(m_queue->Signal(m_fence.get(), m_lastFenceValue));
    m_slotFenceValues[m_frameSlot] = m_lastFenceValue;
    m_frameSlot = (m_frameSlot + 1) % FRAME_COUNT;
  }

  void GraphicsDevice::WaitUntilIdle()
  {
    ++m_lastFenceValue;
    check_hresult(m_queue->Signal(m_fence.get(), m_lastFenceValue));
    WaitFor(m_lastFenceValue);
  }

  void GraphicsDevice::WaitFor(std::uint64_t _fenceValue)
  {
    if (m_fence->GetCompletedValue() < _fenceValue)
    {
      // Without an event this call returns only once the value is reached.
      check_hresult(m_fence->SetEventOnCompletion(_fenceValue, nullptr));
    }
  }

} // namespace Neuron
