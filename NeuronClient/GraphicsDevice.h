#pragma once

#include "NeuronCore.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <winrt/base.h>

#include <array>
#include <cstdint>

namespace Neuron
{

  /// How many frames the CPU may prepare ahead of the GPU. Per-frame resources come in this number.
  inline constexpr std::uint32_t FRAME_COUNT = 2;

  enum class AdapterKind : std::uint8_t
  {
    Hardware,
    Software // WARP. The tests use it, because a build machine has no graphics card.
  };

  /// The device, its one queue and the fence that keeps CPU and GPU apart.
  class GraphicsDevice
  {
  public:
    explicit GraphicsDevice(AdapterKind _kind);
    ~GraphicsDevice();

    GraphicsDevice(const GraphicsDevice&) = delete;
    GraphicsDevice& operator=(const GraphicsDevice&) = delete;
    GraphicsDevice(GraphicsDevice&&) = delete;
    GraphicsDevice& operator=(GraphicsDevice&&) = delete;

    [[nodiscard]] ID3D12Device* Device() const noexcept
    {
      return m_device.get();
    }
    [[nodiscard]] ID3D12CommandQueue* Queue() const noexcept
    {
      return m_queue.get();
    }
    [[nodiscard]] IDXGIFactory4* Factory() const noexcept
    {
      return m_factory.get();
    }
    [[nodiscard]] std::uint32_t FrameSlot() const noexcept
    {
      return m_frameSlot;
    }

    /// Waits until this frame's slot is free and opens the command list.
    [[nodiscard]] ID3D12GraphicsCommandList* BeginFrame();
    /// Closes the command list, runs it and moves to the next slot.
    void EndFrame();
    void WaitUntilIdle();

  private:
    void WaitFor(std::uint64_t _fenceValue);

    winrt::com_ptr<IDXGIFactory4> m_factory;
    winrt::com_ptr<ID3D12Device> m_device;
    winrt::com_ptr<ID3D12CommandQueue> m_queue;
    winrt::com_ptr<ID3D12Fence> m_fence;
    winrt::com_ptr<ID3D12GraphicsCommandList> m_commands;
    std::array<winrt::com_ptr<ID3D12CommandAllocator>, FRAME_COUNT> m_allocators;
    std::array<std::uint64_t, FRAME_COUNT> m_slotFenceValues{};
    std::uint64_t m_lastFenceValue = 0;
    std::uint32_t m_frameSlot = 0;
  };

} // namespace Neuron
