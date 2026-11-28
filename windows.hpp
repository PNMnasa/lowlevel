#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "type.hpp"

namespace win32 {

inline constexpr u32 defaultWindowWidth = 1280;
inline constexpr u32 defaultWindowHeight = 720;

struct Size2D {
    u32 width = 0;
    u32 height = 0;
};

struct WindowDesc {
    std::string title = "Win32 Window";
    std::string className = "Win32WindowClass";
    u32 width = defaultWindowWidth;
    u32 height = defaultWindowHeight;
    DWORD exStyle = 0;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
};

class Window {
public:
    explicit Window(const WindowDesc& desc)
        : hInstance_(::GetModuleHandleA(nullptr)) {
        ensureWindowClass(hInstance_, desc.className);

        HWND rawHwnd = ::CreateWindowExA(
            desc.exStyle,
            desc.className.c_str(),
            desc.title.c_str(),
            desc.style,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            static_cast<int>(desc.width),
            static_cast<int>(desc.height),
            nullptr,
            nullptr,
            hInstance_,
            this
        );

        if (!rawHwnd) {
            throw std::runtime_error("Không thể tạo cửa sổ Win32!");
        }
        hwnd_ = rawHwnd;
    }

    ~Window() noexcept {
        release();
    }

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    Window(Window&& other) noexcept
        : hwnd_(std::exchange(other.hwnd_, nullptr))
        , hInstance_(std::exchange(other.hInstance_, nullptr)) {
        bindUserData();
    }

    Window& operator=(Window&& other) noexcept {
        if (this != &other) {
            release();
            hwnd_ = std::exchange(other.hwnd_, nullptr);
            hInstance_ = std::exchange(other.hInstance_, nullptr);
            bindUserData();
        }
        return *this;
    }

    [[nodiscard]] HWND handle() const noexcept { return hwnd_; }
    [[nodiscard]] HINSTANCE instance() const noexcept { return hInstance_; }

    [[nodiscard]] bool pollEvents() noexcept {
        MSG msg{};
        while (::PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                return false;
            }
            ::TranslateMessage(&msg);
            ::DispatchMessageA(&msg);
        }
        return true;
    }

    [[nodiscard]] Size2D clientSize() const noexcept {
        if (!hwnd_) {
            return {};
        }
        RECT rect{};
        ::GetClientRect(hwnd_, &rect);
        return Size2D{
            static_cast<u32>(std::max<LONG>(0, rect.right - rect.left)),
            static_cast<u32>(std::max<LONG>(0, rect.bottom - rect.top))
        };
    }

    [[nodiscard]] bool isMinimized() const noexcept {
        if (!hwnd_) {
            return true;
        }
        const Size2D size = clientSize();
        return ::IsIconic(hwnd_) != FALSE || size.width == 0 || size.height == 0;
    }

private:
    static void ensureWindowClass(HINSTANCE hInstance, const std::string& className) {
        WNDCLASSA existing{};
        if (::GetClassInfoA(hInstance, className.c_str(), &existing) != FALSE) {
            return;
        }

        WNDCLASSA wc{};
        wc.lpfnWndProc   = &Window::wndProc;
        wc.hInstance     = hInstance;
        wc.lpszClassName = className.c_str();
        wc.hCursor       = ::LoadCursorA(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

        if (::RegisterClassA(&wc) == 0) {
            throw std::runtime_error("Không thể đăng ký Win32 Window Class!");
        }
    }

    // Lưu con trỏ Window vào GWLP_USERDATA để wndProc gọi lại đúng đối tượng.
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept {
        if (msg == WM_NCCREATE) {
            auto* createStruct = reinterpret_cast<CREATESTRUCTA*>(lParam);
            ::SetWindowLongPtrA(
                hwnd,
                GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(createStruct->lpCreateParams)
            );
            return ::DefWindowProcA(hwnd, msg, wParam, lParam);
        }

        const auto* self = reinterpret_cast<const Window*>(
            ::GetWindowLongPtrA(hwnd, GWLP_USERDATA)
        );
        if (msg == WM_DESTROY && self != nullptr) {
            ::PostQuitMessage(0);
            return 0;
        }
        return ::DefWindowProcA(hwnd, msg, wParam, lParam);
    }

    void release() noexcept {
        if (hwnd_) {
            ::SetWindowLongPtrA(hwnd_, GWLP_USERDATA, 0);
            ::DestroyWindow(hwnd_);
            hwnd_ = nullptr;
        }
    }

    void bindUserData() noexcept {
        if (hwnd_) {
            ::SetWindowLongPtrA(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
    }

    HWND hwnd_ = nullptr;
    HINSTANCE hInstance_ = nullptr;
};

inline void sleep(u32 milliseconds) noexcept {
    ::Sleep(milliseconds);
}

} // namespace win32
