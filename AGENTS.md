# AGENTS.md

## What this is
Windows-only C++20 Vulkan RAII demo (`VulkanRaiiApp`). Effectively one translation unit: `main.cpp`, which includes `app.hpp` (RAII state structs), `tools.hpp` (benchmark helpers), and `windows.hpp` (header-only Win32 window wrapper). No tests, linter, or package manager; CI builds on Windows via `.github/workflows/ci.yml` — "verification" means build + manually run the GUI app.

## Toolchain / setup (non-obvious)
- Windows is required by design: `CMakeLists.txt` issues `FATAL_ERROR` on non-Win32. Builds need `VK_USE_PLATFORM_WIN32_KHR`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, supplied by the build (CMake `target_compile_definitions`, `-D` flags, and `.vscode/c_cpp_properties.json`), not defined in source.
- Toolchain is MSYS2 **UCRT64**: `C:/msys64/ucrt64/bin/g++` (GCC 16), with CMake + Ninja from there. Vulkan headers and `libvulkan-1.dll.a` come from UCRT64 too — there is no standalone Vulkan SDK install to hunt for. `.vscode/c_cpp_properties.json` pins the same compiler/C++20 setup.
- The direct `g++` path needs `-DVK_USE_PLATFORM_WIN32_KHR -DNOMINMAX -DWIN32_LEAN_AND_MEAN`; see `build-powershell.txt`.

## Build / run
- Author's quick path (from `build-powershell.txt`): `g++ main.cpp -o main -O3 -DVK_USE_PLATFORM_WIN32_KHR -DNOMINMAX -DWIN32_LEAN_AND_MEAN -luser32 -lvulkan-1` then run `./main` (PowerShell: `if ($?) { ./main }`). Produces `main.exe` at the repo root.
- CMake/Ninja path (build dir is already configured): `cmake --build build` → `build/VulkanRaiiApp.exe`. To reconfigure from scratch: `cmake -S . -B build -G Ninja` (`build/CMakeCache.txt` currently uses Debug).
- No test target exists. At runtime the app opens a 640x360 outer-size Win32 window (the client area is smaller; `AdjustWindowRect` is not used) and clears to an animated color; it throws if no GPU/queue supports both graphics and present. The loop blocks until `WM_QUIT`, so it is not headless/CI-friendly.

## Traps
- Only `main.cpp` is in the CMake target. `time.hpp` and `math/*` are unused experiments — not compiled and not included by `main.cpp`.
- `CMakeLists.txt` adds `${CMAKE_CURRENT_SOURCE_DIR}/include`, which does not exist; headers live at the repo root. Harmless, but don't waste time looking for that directory.
- Comments and exception messages are in Vietnamese — match the existing style when editing.
- Warning flags are enforced: MSVC `/W4 /Wall /permissive-`, otherwise `-Wall -Wextra -Wpedantic`. Keep new code warning-clean.
