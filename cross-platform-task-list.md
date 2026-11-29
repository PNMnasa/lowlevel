# Cross-platform task list: VulkanRaiiApp on Windows, Linux, macOS

Scope: port the existing `VulkanRaiiApp` demo to all three desktop platforms using raw OS windowing APIs, with no third-party windowing library. Keep C++20, Vulkan-Hpp RAII, and the single-translation-unit structure where practical.

## 0. Decisions to lock first

- [ ] Supported compilers: MSVC and MinGW/UCRT64 GCC on Windows, GCC/Clang on Linux, AppleClang on macOS.
- [ ] Linux windowing: Xlib first; Wayland as a later optional backend (raw Wayland clients are much more code).
- [ ] macOS: Cocoa through Objective-C++ (`.mm`) + `VK_EXT_metal_surface` / MoltenVK; confirm the Vulkan API version target since `ApiVersion14` may exceed MoltenVK support — likely drop to 1.3.
- [ ] Decide whether resize/swapchain recreation is in scope (it effectively becomes required for a usable cross-platform window).

## 1. Build system (`CMakeLists.txt`)

- [ ] Replace the `if(NOT WIN32) FATAL_ERROR` guard with per-platform branches.
- [ ] Move all defines into `target_compile_definitions`:
  - Windows: `VK_USE_PLATFORM_WIN32_KHR`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`
  - Linux: `VK_USE_PLATFORM_XLIB_KHR`
  - macOS: `VK_USE_PLATFORM_METAL_EXT`
- [ ] Per-platform sources and link libraries: `user32`/`gdi32`; `X11` via `find_package(X11)`; Apple frameworks `Cocoa`, `QuartzCore`, `Metal`.
- [ ] Keep MSVC `/W4 /permissive-` and GCC/Clang `-Wall -Wextra -Wpedantic`; ensure the `.mm` file compiles cleanly.
- [ ] Add per-OS build commands/scripts (extend `build-powershell.txt`, add Linux/macOS equivalents) and keep `.vscode/c_cpp_properties.json` defines in sync.

## 2. Platform window layer (replaces `windows.hpp`)

- [ ] Introduce a common `platform/window.hpp` with the current API shape: `WindowDesc`, `Window`, `Size2D`, `handle()`, `instance()`, `pollEvents()`, `clientSize()`, `isMinimized()`, `sleep()`.
- [ ] Add implementations: `platform/win32_window.cpp` (lift current `windows.hpp` code), `platform/x11_window.cpp`, `platform/cocoa_window.mm`.
- [ ] Implement quit events on each platform: `WM_DESTROY`, `WM_DELETE_WINDOW` ClientMessage, `windowShouldClose:`.
- [ ] Preserve RAII and move semantics; update the user-data thunks for X11 and Cocoa delegate storage.
- [ ] Decide DPI handling: report physical pixels for swapchain sizing, logical pixels for window creation.

## 3. Vulkan surface creation

- [ ] Replace the hard-coded `vk::Win32SurfaceCreateInfoKHR` in `runApp()` with a `createSurface(instance, window)` helper using the platform handle.
- [ ] Select instance extensions per platform (`VK_KHR_surface` + the platform surface extension; Metal/MoltenVK on macOS).
- [ ] Keep the existing queue-family selection — `getSurfaceSupportKHR` already makes it platform-neutral.
- [ ] Verify `_KHR` / `_EXT` result handling (`eSuboptimalKHR`, `eErrorOutOfDateKHR`) remains correct with each surface type.

## 4. Renderer changes required by portability

- [ ] Rebuild the swapchain on resize/out-of-date using `window.clientSize()` instead of the 640x360 fallback.
- [ ] Fix the `currentExtent` sentinel check (handle zero width/height as well as `UINT32_MAX`).
- [ ] Guard against zero-size client area before acquire/present on every platform.
- [ ] Keep single-frame-in-flight for the port; leave multi-frame and depth as follow-ups.

## 5. Error handling and logging

- [ ] Keep the existing `vk::SystemError` / `std::exception` / `...` structure, with results checked rather than discarded.
- [ ] Add platform-specific error detail: `GetLastError`, X11 error status, `NSError` at the Cocoa boundary (catch `NSException` before it crosses into C++).
- [ ] Decide whether Vietnamese exception messages stay or become English for the cross-platform docs.

## 6. Verification

- [ ] Build on: UCRT64 g++ and MSVC (Windows), GCC and Clang with X11 headers (Linux), AppleClang with MoltenVK (macOS).
- [ ] Smoke test each OS: window opens, animated clear color, clean close, no `[[nodiscard]]`/warning regressions.
- [ ] Add validation layers in Debug builds; note the GUI loop blocks, so CI needs a timeout or a dedicated headless smoke target.
- [x] Added Windows MSYS2 UCRT64 build CI (`.github/workflows/ci.yml`).
- [ ] Extend the GitHub Actions matrix to `ubuntu-latest` and `macos-latest` after the port.

## 7. Cleanup and docs

- [ ] Update `spec.md`, `a.md`, `AGENTS.md`, and build instructions for all three OSes.
- [x] Removed the stale `win32_window.hpp`/`.cpp` (broken `.cpp` and symbol collision with `windows.hpp`).
- [ ] Decide what to do with the remaining `win32.hpp`, `time.hpp`, and `math/*` experiments — delete, archive, or leave.
- [ ] Rename `windows.hpp` to the platform-neutral location as part of step 2.

## Suggested order

0 → 1 → 2 → 3 → 4 → 5 → 6 → 7. Steps 1–3 are the critical path; step 4 is the main behavioral change; the rest are hardening and documentation.
