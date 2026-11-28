#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace win32 {

enum class WindowKind : std::uint8_t {
    Overlapped,
    Popup,
    Tool,
    Child
};

struct WindowStyleSpec {
    DWORD exStyle = 0;
    DWORD style   = 0;
};

[[nodiscard]] constexpr WindowStyleSpec makeWindowStyle(WindowKind kind, bool visible = true) noexcept {
    const DWORD visFlag = visible ? WS_VISIBLE : 0;
    switch (kind) {
        case WindowKind::Overlapped:
            return WindowStyleSpec{
                .exStyle = WS_EX_APPWINDOW,
                .style   = WS_OVERLAPPEDWINDOW | visFlag
            };
        case WindowKind::Popup:
            return WindowStyleSpec{
                .exStyle = 0,
                .style   = WS_POPUP | WS_BORDER | visFlag
            };
        case WindowKind::Tool:
            return WindowStyleSpec{
                .exStyle = WS_EX_TOOLWINDOW,
                .style   = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | visFlag
            };
        case WindowKind::Child:
            return WindowStyleSpec{
                .exStyle = 0,
                .style   = WS_CHILD | visFlag
            };
    }
    return WindowStyleSpec{
        .exStyle = 0,
        .style   = WS_OVERLAPPEDWINDOW | visFlag
    };
}

struct WindowConfig {
    std::wstring title = L"Win32 Window";
    std::wstring className = L"Win32WindowClass";
    WindowKind kind = WindowKind::Overlapped;
    std::uint32_t width = 1280;
    std::uint32_t height = 720;
    std::optional<int> x = std::nullopt;
    std::optional<int> y = std::nullopt;
    bool visible = true;
    bool adjustClientRect = true;
    std::optional<HWND> parent = std::nullopt;
    std::optional<HMENU> menuOrChildId = std::nullopt;
    WNDPROC wndProc = ::DefWindowProcW;
    LONG_PTR userData = 0;
};

class WindowHandle {
private:
    std::optional<HWND> m_hwnd;
    std::optional<HINSTANCE> m_hInstance;

    void release() noexcept {
        if (m_hwnd.has_value() && ::IsWindow(*m_hwnd)) {
            ::DestroyWindow(*m_hwnd);
        }
        m_hwnd.reset();
    }

public:
    explicit WindowHandle(std::optional<HINSTANCE> hInstance = std::nullopt) noexcept
        : m_hInstance(hInstance.has_value()
            ? hInstance
            : std::optional<HINSTANCE>{ ::GetModuleHandleW(nullptr) }) {}

    explicit WindowHandle(
        std::optional<HWND> hwnd,
        std::optional<HINSTANCE> hInstance = std::nullopt) noexcept
        : m_hwnd(hwnd)
        , m_hInstance(hInstance.has_value()
            ? hInstance
            : std::optional<HINSTANCE>{ ::GetModuleHandleW(nullptr) }) {}

    ~WindowHandle() noexcept {
        release();
    }

    WindowHandle(const WindowHandle&) = delete;
    WindowHandle& operator=(const WindowHandle&) = delete;

    WindowHandle(WindowHandle&& other) noexcept
        : m_hwnd(std::exchange(other.m_hwnd, std::nullopt))
        , m_hInstance(std::exchange(other.m_hInstance, std::nullopt)) {}

    WindowHandle& operator=(WindowHandle&& other) noexcept {
        if (this != &other) {
            release();
            m_hwnd = std::exchange(other.m_hwnd, std::nullopt);
            m_hInstance = std::exchange(other.m_hInstance, std::nullopt);
        }
        return *this;
    }

    void reset(std::optional<HWND> hwnd = std::nullopt) noexcept {
        if (m_hwnd != hwnd) {
            release();
            m_hwnd = hwnd;
        }
    }

    [[nodiscard]] std::optional<HWND> detach() noexcept {
        return std::exchange(m_hwnd, std::nullopt);
    }

    [[nodiscard]] std::optional<HWND> get() const noexcept { return m_hwnd; }
    [[nodiscard]] std::optional<HINSTANCE> instance() const noexcept { return m_hInstance; }
    [[nodiscard]] explicit operator bool() const noexcept { return m_hwnd.has_value(); }
};

inline void ensureWindowClass(HINSTANCE hInstance, const std::wstring& className, WNDPROC wndProc) {
    WNDCLASSEXW existing{};
    if (::GetClassInfoExW(hInstance, className.c_str(), &existing) != FALSE) {
        return;
    }

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = wndProc ? wndProc : ::DefWindowProcW;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
    wc.hIcon         = ::LoadIconW(nullptr, IDI_APPLICATION);
    wc.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszMenuName  = nullptr;
    wc.lpszClassName = className.c_str();
    wc.hIconSm       = ::LoadIconW(nullptr, IDI_APPLICATION);

    if (::RegisterClassExW(&wc) == 0) {
        throw std::runtime_error("Failed to register Win32 window class");
    }
}

[[nodiscard]] inline WindowHandle createWindow(const WindowConfig& config) {
    if (config.kind == WindowKind::Child && !config.parent.has_value()) {
        throw std::runtime_error("Child window requires a valid parent HWND");
    }

    const HINSTANCE hInstance = config.parent.has_value()
        ? reinterpret_cast<HINSTANCE>(::GetWindowLongPtrW(*config.parent, GWLP_HINSTANCE))
        : ::GetModuleHandleW(nullptr);

    ensureWindowClass(hInstance, config.className, config.wndProc);

    const WindowStyleSpec spec = makeWindowStyle(config.kind, config.visible);

    RECT rect{
        0,
        0,
        static_cast<LONG>(config.width),
        static_cast<LONG>(config.height)
    };
    const BOOL hasMenu = (config.kind == WindowKind::Overlapped && config.menuOrChildId.has_value())
        ? TRUE
        : FALSE;

    if (config.adjustClientRect) {
        ::AdjustWindowRectEx(&rect, spec.style, hasMenu, spec.exStyle);
    }

    const int posX = config.x.value_or(CW_USEDEFAULT);
    const int posY = config.y.value_or(CW_USEDEFAULT);
    const int outW = (config.x.has_value() || !config.adjustClientRect)
        ? (rect.right - rect.left)
        : static_cast<int>(config.width);
    const int outH = (config.y.has_value() || !config.adjustClientRect)
        ? (rect.bottom - rect.top)
        : static_cast<int>(config.height);

    HWND rawHwnd = ::CreateWindowExW(
        spec.exStyle,
        config.className.c_str(),
        config.title.c_str(),
        spec.style,
        posX,
        posY,
        outW,
        outH,
        config.parent.value_or(nullptr),
        config.menuOrChildId.value_or(nullptr),
        hInstance,
        nullptr
    );

    if (!rawHwnd) {
        throw std::runtime_error("Failed to create Win32 window");
    }

    if (config.userData != 0) {
        ::SetWindowLongPtrW(rawHwnd, GWLP_USERDATA, config.userData);
    }

    return WindowHandle{ std::optional<HWND>{ rawHwnd }, std::optional<HINSTANCE>{ hInstance } };
}

} // namespace win32