#include "pch.h"

#include "Window.h"

#include "SceneTarget.h"

#include <windowsx.h>

#include <bit>

namespace Neuron
{

  namespace
  {
    constexpr const wchar_t* CLASS_NAME = L"OutpostCommanderWindow";
    constexpr DWORD WINDOWED_STYLE = WS_OVERLAPPEDWINDOW;
    constexpr LPARAM KEY_WAS_DOWN = LPARAM{1} << 30;
  } // namespace

  Window::Window(HINSTANCE _instance, const wchar_t* _title)
  {
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = &Window::HandleMessage;
    windowClass.hInstance = _instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    // Without a brush Windows shows whatever was in that memory until the first frame, and loading takes a while.
    windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    windowClass.lpszClassName = CLASS_NAME;
    RegisterClassExW(&windowClass); // Fails harmlessly when the class is already there.

    ReadAnimationSetting();

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    RECT border{};
    AdjustWindowRectEx(&border, WINDOWED_STYLE, FALSE, 0);
    const LONG borderWidth = border.right - border.left;
    const LONG borderHeight = border.bottom - border.top;
    constexpr LONG SCENE_WIDTH = SCENE_WIDTH_PIXELS;
    constexpr LONG SCENE_HEIGHT = SCENE_HEIGHT_PIXELS;
    const LONG scale = std::max(1L, std::min((workArea.right - workArea.left - borderWidth) / SCENE_WIDTH,
                                             (workArea.bottom - workArea.top - borderHeight) / SCENE_HEIGHT));

    m_window = CreateWindowExW(0, CLASS_NAME, _title, WINDOWED_STYLE, CW_USEDEFAULT, CW_USEDEFAULT, SCENE_WIDTH * scale + borderWidth,
                               SCENE_HEIGHT * scale + borderHeight, nullptr, nullptr, _instance, this);
    if (m_window == nullptr)
    {
      throw std::runtime_error("Creating the window failed.");
    }
    // The framed window above is made first, so that F11 has a good place to go back to.
    ToggleFullScreen();
    ShowWindow(m_window, SW_SHOW);
    UpdateWindow(m_window); // Black now, and not when somebody reads the first message.
  }

  Window::~Window()
  {
    if (m_window != nullptr)
    {
      DestroyWindow(m_window);
    }
  }

  bool Window::ProcessMessages()
  {
    m_keysPressed.fill(false);
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE) != FALSE)
    {
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
    return m_open;
  }

  void Window::Close() noexcept
  {
    m_open = false;
  }

  void Window::ReadAnimationSetting() noexcept
  {
    BOOL isOn = TRUE; // Stays so when Windows does not answer.
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &isOn, 0);
    m_hasAnimations = isOn != FALSE;
  }

  void Window::ToggleFullScreen() noexcept
  {
    m_fullScreen = !m_fullScreen;
    if (!m_fullScreen)
    {
      SetWindowLongPtrW(m_window, GWL_STYLE, static_cast<LONG_PTR>(WINDOWED_STYLE | WS_VISIBLE));
      SetWindowPlacement(m_window, &m_windowedPlacement);
      SetWindowPos(m_window, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
      return;
    }
    m_windowedPlacement.length = sizeof(m_windowedPlacement);
    GetWindowPlacement(m_window, &m_windowedPlacement);
    MONITORINFO monitor{};
    monitor.cbSize = sizeof(monitor);
    GetMonitorInfoW(MonitorFromWindow(m_window, MONITOR_DEFAULTTONEAREST), &monitor);
    const RECT& area = monitor.rcMonitor;
    // While the window is being made it stays hidden, so that nobody sees it grow.
    const LONG_PTR visible = GetWindowLongPtrW(m_window, GWL_STYLE) & LONG_PTR{WS_VISIBLE};
    SetWindowLongPtrW(m_window, GWL_STYLE, static_cast<LONG_PTR>(WS_POPUP) | visible);
    SetWindowPos(m_window, HWND_TOP, area.left, area.top, area.right - area.left, area.bottom - area.top, SWP_FRAMECHANGED);
  }

  void Window::SetMouseButton(std::uint8_t _virtualKey, bool _isDown) noexcept
  {
    m_keysPressed[_virtualKey] = m_keysPressed[_virtualKey] || _isDown;
    m_keysDown[_virtualKey] = _isDown;
    // As long as a button is down, the mouse belongs to this window. Otherwise letting go outside it would never arrive here.
    if (m_keysDown[VK_LBUTTON] || m_keysDown[VK_RBUTTON])
    {
      SetCapture(m_window);
    }
    else
    {
      ReleaseCapture();
    }
  }

  LRESULT CALLBACK Window::HandleMessage(HWND _window, UINT _message, WPARAM _wide, LPARAM _long) noexcept
  {
    if (_message == WM_NCCREATE)
    {
      const auto* created = std::bit_cast<const CREATESTRUCTW*>(_long);
      SetWindowLongPtrW(_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created->lpCreateParams));
    }
    auto* self = std::bit_cast<Window*>(GetWindowLongPtrW(_window, GWLP_USERDATA));
    if (self == nullptr)
    {
      return DefWindowProcW(_window, _message, _wide, _long);
    }

    switch (_message)
    {
    case WM_SIZE:
      self->m_widthPixels = LOWORD(_long);
      self->m_heightPixels = HIWORD(_long);
      return 0;
    case WM_KEYDOWN:
      if (_wide < KEY_COUNT)
      {
        if ((_long & KEY_WAS_DOWN) == 0)
        {
          self->m_keysPressed[_wide] = true;
          if (_wide == VK_F11)
          {
            self->ToggleFullScreen();
          }
        }
        self->m_keysDown[_wide] = true;
      }
      return 0;
    case WM_KEYUP:
      if (_wide < KEY_COUNT)
      {
        self->m_keysDown[_wide] = false;
      }
      return 0;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
      if (_wide != VK_F10)
      {
        return DefWindowProcW(_window, _message, _wide, _long);
      }
      // Windows would open the menu that this window does not have, and stop the game until the next key.
      self->m_keysPressed[_wide] = self->m_keysPressed[_wide] || (_message == WM_SYSKEYDOWN && (_long & KEY_WAS_DOWN) == 0);
      return 0;
    case WM_SETTINGCHANGE:
      self->ReadAnimationSetting(); // It may change while the game runs.
      return DefWindowProcW(_window, _message, _wide, _long);
    case WM_KILLFOCUS:
      self->m_keysDown.fill(false); // The key-up goes to somebody else.
      return 0;
    case WM_MOUSEMOVE:
      self->m_mousePosition = {GET_X_LPARAM(_long), GET_Y_LPARAM(_long)};
      return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
      self->SetMouseButton(VK_LBUTTON, _message == WM_LBUTTONDOWN);
      return 0;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
      self->SetMouseButton(VK_RBUTTON, _message == WM_RBUTTONDOWN);
      return 0;
    case WM_SETCURSOR:
      if (LOWORD(_long) != HTCLIENT)
      {
        return DefWindowProcW(_window, _message, _wide, _long);
      }
      SetCursor(nullptr); // The game draws its own crosshair.
      return TRUE;
    case WM_CLOSE:
      self->Close();
      return 0;
    default:
      return DefWindowProcW(_window, _message, _wide, _long);
    }
  }

} // namespace Neuron
