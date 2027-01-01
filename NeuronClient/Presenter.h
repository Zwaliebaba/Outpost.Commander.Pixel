#pragma once

#include "GraphicsDevice.h"
#include "SceneTarget.h"

#include <array>
#include <cstdint>

namespace Neuron
{

  /// Where the scene lands in the window: enlarged by the largest whole number that fits, centered, black around it.
  struct ScenePlacement
  {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t scale = 1;
  };

  [[nodiscard]] ScenePlacement PlaceScene(std::uint32_t _windowWidthPixels, std::uint32_t _windowHeightPixels) noexcept;

  /// The swap chain of one window, and the pass that copies the scene into it.
  class Presenter
  {
  public:
    Presenter(GraphicsDevice& _graphics, HWND _window, const SceneTarget& _scene);

    /// Follows the size of the window. Does nothing when it did not change.
    void Resize(std::uint32_t _widthPixels, std::uint32_t _heightPixels);
    void Draw(ID3D12GraphicsCommandList* _commands);
    /// Shows the frame, in step with the display.
    void Present();

  private:
    void CreatePipeline(const SceneTarget& _scene);
    void CreateTargets();

    GraphicsDevice& m_graphics;
    winrt::com_ptr<IDXGISwapChain3> m_swapChain;
    std::array<winrt::com_ptr<ID3D12Resource>, FRAME_COUNT> m_targets;
    winrt::com_ptr<ID3D12DescriptorHeap> m_targetHeap;
    winrt::com_ptr<ID3D12DescriptorHeap> m_viewHeap;
    winrt::com_ptr<ID3D12RootSignature> m_rootSignature;
    winrt::com_ptr<ID3D12PipelineState> m_pipeline;
    std::uint32_t m_targetStepBytes = 0;
    std::uint32_t m_widthPixels = 0;
    std::uint32_t m_heightPixels = 0;
  };

} // namespace Neuron
