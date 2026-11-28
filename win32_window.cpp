#include "win32_window.hpp"

#include <algorithm>
#include <stdexcept>

namespace win32 {

Window::Window(const WindowDesc& desc)
    : hInstance_(desc.hInstance ? desc.hInstance : GetModuleHandleA(nullptr))
    , className_(desc.className) {
    WNDCLASSA wc{};
    wc.lpfnWndProc   = desc.customWndProc ? desc.customWndProc : &Window::defaultWndProc;
    wc.hInstance     = hInstance_;
    wc.lpszClassName = className_.c_str();
    wc.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassA(&wc)) {
        const DWORD err = GetLastError();
        if (err != ERROR_CLASS_ALREADY_EXISTS) {
            throw std::runtime_error("Không thể đăng ký Win32 Window Class!");
        }
    }

    hwnd_ = CreateWindowExA(
        desc.exStyle,
        className_.c_str(),
        desc.title.c_str(),
        desc.style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        static_cast<int>(desc.width),
        static_cast<int>(desc.height),
        nullptr,
        nullptr,
        hInstance_,
        desc.customWndProc ? nullptr : this
    );

    if (!hwnd_) {
        throw std::runtime_error("Không thể tạo cửa sổ Win32!");
    }
}

Window::~Window() {
    release();
}

Window::Window(Window&& other) noexcept
    : hInstance_(other.hInstance_)
    , className_(std::move(other.className_))
    , hwnd_(other.hwnd_)
    , hook_(std::move(other.hook_))
    , resized_(other.resized_) {
    other.hwnd_ = nullptr;
    other.resized_ = false;
    if (hwnd_) {
        SetWindowLongPtrA(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }
}

Window& Window::operator=(Window&& other) noexcept {
    if (this != &other) {
        release();
        hInstance_ = other.hInstance_;
        className_ = std::move(other.className_);
        hwnd_      = other.hwnd_;
        hook_      = std::move(other.hook_);
        resized_   = other.resized_;

        other.hwnd_ = nullptr;
        other.resized_ = false;
        if (hwnd_) {
            SetWindowLongPtrA(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
    }
    return *this;
}

void Window::release() noexcept {
    if (hwnd_) {
        SetWindowLongPtrA(hwnd_, GWLP_USERDATA, 0);
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
}

void Window::setMessageHook(MessageHook hook) {
    hook_ = std::move(hook);
}

bool Window::pollEvents() {
    MSG msg{};
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            return false;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return true;
}

bool Window::consumeResized() {
    const bool wasResized = resized_;
    resized_ = false;
    return wasResized;
}

Size2D Window::clientSize() const {
    if (!hwnd_) {
        return {};
    }
    RECT rect{};
    GetClientRect(hwnd_, &rect);
    return Size2D{
        static_cast<uint32_t>(std::max<LONG>(0, rect.right - rect.left)),
        static_cast<uint32_t>(std::max<LONG>(0, rect.bottom - rect.top))
    };
}

bool Window::isMinimized() const {
    if (!hwnd_) {
        return true;
    }
    const auto sz = clientSize();
    return IsIconic(hwnd_) != FALSE || sz.width == 0 || sz.height == 0;
}

LRESULT CALLBACK Window::defaultWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Window* self = nullptr;

    if (msg == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTA*>(lParam);
        self = reinterpret_cast<Window*>(createStruct->lpCreateParams);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<Window*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->handleMessage(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

LRESULT Window::handleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (hook_) {
        const MessageResult res = hook_(hwnd, msg, wParam, lParam);
        if (res.handled) {
            return res.code;
        }
    }

    switch (msg) {
        case WM_SIZE:
            resized_ = true;
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

} // namespace win32