#pragma once

#include "framework.h"

#include <DirectXMath.h>

#include <array>
#include <cstdint>

namespace Neuron
{

/// One window, its keyboard and its mouse. It opens as a borderless window over the whole display; F11 switches to a window with a frame and back.
class Window
{
public:
  static constexpr std::size_t KEY_COUNT = 256;

  Window(HINSTANCE _instance, const wchar_t* _title);
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  /// Handles everything Windows has queued. Returns false once the window is closed.
  [[nodiscard]] bool ProcessMessages();
  void Close() noexcept;

  [[nodiscard]] HWND Handle() const noexcept
  {
    return m_window;
  }
  [[nodiscard]] std::uint32_t WidthPixels() const noexcept
  {
    return m_widthPixels;
  }
  [[nodiscard]] std::uint32_t HeightPixels() const noexcept
  {
    return m_heightPixels;
  }
  [[nodiscard]] bool IsMinimized() const noexcept
  {
    return m_widthPixels == 0 || m_heightPixels == 0;
  }

  [[nodiscard]] bool IsKeyDown(std::uint8_t _virtualKey) const noexcept
  {
    return m_keysDown[_virtualKey];
  }
  /// True only in the frame in which the key went down.
  [[nodiscard]] bool WasKeyPressed(std::uint8_t _virtualKey) const noexcept
  {
    return m_keysPressed[_virtualKey];
  }

  /// Where the mouse is, in pixels of the window.
  [[nodiscard]] const DirectX::XMINT2& MousePosition() const noexcept
  {
    return m_mousePosition;
  }
  /// True only in the frame in which the left button went down.
  [[nodiscard]] bool WasMousePressed() const noexcept
  {
    return m_wasMousePressed;
  }

private:
  static LRESULT CALLBACK HandleMessage(HWND _window, UINT _message, WPARAM _wide, LPARAM _long) noexcept;
  void ToggleFullScreen() noexcept;

  HWND m_window = nullptr;
  std::uint32_t m_widthPixels = 0;
  std::uint32_t m_heightPixels = 0;
  bool m_open = true;
  bool m_fullScreen = false;
  WINDOWPLACEMENT m_windowedPlacement{}; // Where the framed window goes back to.
  DirectX::XMINT2 m_mousePosition{};
  bool m_wasMousePressed = false;
  std::array<bool, KEY_COUNT> m_keysDown{};
  std::array<bool, KEY_COUNT> m_keysPressed{};
};

} // namespace Neuron
