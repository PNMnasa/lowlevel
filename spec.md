# Specification: VulkanRaiiApp

## 1. Overview

`VulkanRaiiApp` is a Windows-only C++20 demo that opens a Win32 window and clears it to an animated color using Vulkan. All Vulkan objects are owned through `vk::raii` wrappers, so correctness of ownership and setup/teardown order is a primary goal of the project.

The program is effectively one translation unit: `main.cpp` includes `app.hpp` (RAII state structs), `tools.hpp` (benchmark helpers), and `windows.hpp` (header-only C++ Win32 window wrapper).

## 2. Goals and non-goals

### Goals

- Create a Win32 window and present to it through a Vulkan swapchain.
- Use RAII wrappers for every Vulkan resource (`Context`, `Instance`, `SurfaceKHR`, `PhysicalDevice`, `Device`, `Queue`, `SwapchainKHR`, `ImageView`, `CommandPool`, `CommandBuffer`, `Semaphore`, `Fence`).
- Select the first GPU/queue family that supports both graphics and presentation.
- Render a simple animated clear color with dynamic rendering (no render pass object) and Vulkan 1.2 synchronization (`pipelineBarrier2`).
- Keep the code warning-clean under the enforced compiler flags.

### Non-goals (current scope)

- Drawing geometry, pipelines, shaders, depth buffers, or UI.
- Resize handling and swapchain recreation (`VK_ERROR_OUT_OF_DATE_KHR` is ignored for the frame, not repaired).
- Multiple frames in flight; exactly one command buffer, one fence, and two semaphores are used.
- Validation layers, debug messenger, GPU timing, or headless/CI execution.
- Input handling beyond closing the window.

## 3. Platform and toolchain

- Windows is required by design. `CMakeLists.txt` fails with `FATAL_ERROR` on non-Win32.
- Required compile definitions: `VK_USE_PLATFORM_WIN32_KHR`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`. They belong to the build configuration (CMake `target_compile_definitions`, or `-D` flags in `build-powershell.txt`), never to preprocessor `#define` in source files.
- Toolchain in use: MSYS2 UCRT64 (`C:/msys64/ucrt64/bin/g++`, CMake and Ninja from the same environment). Vulkan headers and `libvulkan-1.dll.a` come from UCRT64; no standalone Vulkan SDK is required.
- Language level: C++20, extensions off.

## 4. Architecture

### 4.1 State structs (`app.hpp`)

- `VulkanContext` — groups `context`, `instance`, `surface`, `physicalDevice`, `queueFamilyIndex`, `device`, and `queue`. Currently declared but not used by `main.cpp`; each object is created locally in `runApp()` instead.
- `SwapchainResources` — holds `extent`, `swapchain`, raw `images`, and RAII `imageViews`.
- `FrameSync` — holds `commandPool`, one primary `commandBuffers` entry, `imageAvailable`, `renderFinished`, and `inFlightFence` (created signaled).

### 4.2 Win32 window (`windows.hpp`)

Header-only `win32` wrapper: `WindowDesc` (title, class name, size, styles), `Window` (RAII owner of `HWND` with move semantics), `Size2D`, and `sleep()`. `main.cpp` builds a `WindowDesc` with `MainWindowClass`, `Vulkan RAII Window`, and 640x360; `Window::instance()` / `Window::handle()` supply the values for the Vulkan Win32 surface.

- `Window` registers the class only if `GetClassInfoA` does not find it, then calls `CreateWindowExA` with the configured styles; the `Window` pointer is passed as `lpCreateParams`.
- The static `wndProc` stores that pointer in `GWLP_USERDATA` on `WM_NCCREATE`, calls `PostQuitMessage(0)` on `WM_DESTROY`, and forwards everything else to `DefWindowProcA`. `release()` clears `GWLP_USERDATA` before `DestroyWindow`, so normal destruction does not post a second quit.
- `pollEvents()` pumps messages and returns `false` on `WM_QUIT`; `clientSize()` / `isMinimized()` expose the client area state.
- Startup failure to register the class or create the window throws `std::runtime_error` with Vietnamese messages (`"Không thể đăng ký Win32 Window Class!"`, `"Không thể tạo cửa sổ Win32!"`).

### 4.3 Vulkan setup sequence (`runApp()`)

1. `vk::raii::Context`, then `createInstance()` — application/engine name and version 1.0.0.0, requested API version `vk::ApiVersion14`, extensions `VK_KHR_surface` and `VK_KHR_win32_surface`, no layers.
2. `vk::raii::SurfaceKHR` built from `HINSTANCE` and `HWND`.
3. `pickPhysicalDeviceAndQueue()` — walks all physical devices and their queue families; returns the first family with `eGraphics` and `getSurfaceSupportKHR(...) == VK_TRUE`. Throws `"Không tìm thấy GPU hỗ trợ Vulkan!"` or `"Không tìm thấy queue hỗ trợ cả Graphics và Present!"` otherwise.
4. `createLogicalDevice()` — one queue from the selected family at priority `1.0`, extension `VK_KHR_swapchain`, `VkPhysicalDeviceDynamicRenderingFeatures` enabled via `pNext`, default `PhysicalDeviceFeatures`.
5. `createSwapchainAndViews()`:
   - Surface format: prefer `eB8G8R8A8Srgb` + `eSrgbNonlinear`, otherwise the first available format.
   - Present mode: prefer `eMailbox`, otherwise `eFifo`.
   - Extent: `caps.currentExtent`; if its width is `UINT32_MAX`, clamp the 640x360 fallback into `[minImageExtent, maxImageExtent]`.
   - Image count: `minImageCount + 1`, capped by `maxImageCount` when it is non-zero.
   - Usage `eColorAttachment`, sharing `eExclusive`, transform `caps.currentTransform`, alpha `eOpaque`, `clipped = vk::True`.
   - One 2D image view per swapchain image, color aspect, one mip level and one array layer.
6. `createFrameSync()` — command pool with `eResetCommandBuffer`, one primary command buffer, two binary semaphores, and a fence created in the signaled state.

### 4.4 Frame loop (`renderFrame()`)

1. Wait on `inFlightFence` (infinite timeout) and require `eSuccess`, then reset it.
2. `acquireNextImage(UINT64_MAX, imageAvailable, nullptr)`. Return early on `eErrorOutOfDateKHR`; accept `eSuccess` / `eSuboptimalKHR`; throw on any other result.
3. Reset and begin the command buffer.
4. `pipelineBarrier2`: `eUndefined` → `eColorAttachmentOptimal`, with `eColorAttachmentWrite` as destination access.
5. `beginRendering` / `endRendering` over the swapchain image view, `eClear` / `eStore`, clear color:
   - R = `0.5f + 0.5f * sin(elapsedSeconds)`
   - G = `0.25f`, B = `0.45f`, A = `1.0f`
6. `pipelineBarrier2`: `eColorAttachmentOptimal` → `ePresentSrcKHR`.
7. Submit: wait on `imageAvailable` at `eColorAttachmentOutput`, signal `renderFinished`, signal `inFlightFence`.
8. `presentKHR` waiting on `renderFinished`. Return early on `eErrorOutOfDateKHR`; accept `eSuccess` / `eSuboptimalKHR`; throw on any other result.

The outer loop in `runApp()` runs while `window.pollEvents()` is true, skips a frame with `win32::sleep(10)` when `window.isMinimized()` reports an empty/iconic client area, computes elapsed seconds from `std::chrono::steady_clock` relative to startup, and calls `device.waitIdle()` before the `Window` is destroyed on return.

## 5. Error handling

`main()` catches `vk::SystemError`, `std::exception`, and `...`, prints to `std::cerr` with the prefixes `Vulkan error: `, `Error: `, and `Unknown error`, and returns `EXIT_FAILURE`; success returns `EXIT_SUCCESS`. Existing exception messages in the code are in Vietnamese and should stay that way when editing.

## 6. Build and run

Quick path (from the repo root, PowerShell):

```powershell
g++ main.cpp -o main -O3 -DVK_USE_PLATFORM_WIN32_KHR -DNOMINMAX -DWIN32_LEAN_AND_MEAN -luser32 -lvulkan-1; if ($?) { ./main }
```

CMake/Ninja path (build directory is already configured as Debug):

```powershell
cmake --build build
.\build\VulkanRaiiApp.exe
```

Reconfigure from scratch with `cmake -S . -B build -G Ninja`.

CMake details: target `VulkanRaiiApp` contains only `main.cpp`; it links `Vulkan::Vulkan`, `user32`, and `gdi32`, and enables `/W4 /Wall /permissive-` on MSVC or `-Wall -Wextra -Wpedantic` elsewhere. The added include path `${CMAKE_CURRENT_SOURCE_DIR}/include` does not exist; headers live at the repository root. This is harmless.

## 7. Repository notes

- `windows.hpp` is the active window wrapper; it is header-only and needs no CMake source entry. `win32.hpp` (message constants) and `win32_window.hpp/.cpp`, `time.hpp`, `math/*` are unused experiments; they are not compiled and not included by `main.cpp`.
- `win32_window.cpp` does not compile against its current header (it references `WindowDesc` and a `className_` member from an older API). Do not add it to the build without reconciling the header first.
- `type.hpp` (integer/float aliases) is consumed by `win32.hpp` and `windows.hpp`; `main.cpp` no longer includes `win32.hpp`.
- Code style rules (pointer/optional preference, include grouping, naming, magic numbers, `vk::True`) live in `a.md`.

## 8. Verification criteria

Manual verification only; there is no test target or CI.

1. Build succeeds with the direct `g++` command and with `cmake --build build`, without warnings under the enforced flags.
2. Launching the app opens a 640x360 window that clears to an animated red channel while green/blue stay at 0.25/0.45.
3. Closing the window terminates the process cleanly after `device.waitIdle()` and returns `EXIT_SUCCESS`.
4. With no Vulkan-capable GPU or no graphics+present queue family, the app prints a Vietnamese error message and returns `EXIT_FAILURE` without crashing.
