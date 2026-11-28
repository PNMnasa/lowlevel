# Code Style

## Pointers & Optional Values

- Do not use `NULL` for pointers.
- Prefer order: `std::optional` > `nullptr` >> `NULL`.

## Libraries, Namespaces & Includes

- Treat a library as its **namespace** paired with its **include** directives.
- Order `#include` groups as follows:
  1. Standard C++ (`std C++`)
  2. Third-party libraries (`third party`)
  3. Local project headers (`Local`)
  4. Corresponding header file of the current translation unit (`Header's file`)

## Magic Numbers & Naming

- Avoid magic numbers; extract named constants (`constexpr` / `const`) with clear intent.
- Use `camelCase` for variables, functions, and parameters.

## Observed Conventions

- Use `PascalCase` for struct/class names (`VulkanContext`, `SwapchainResources`, `FrameSync`, `WindowDesc`, `Window`); short lowercase aliases in `type.hpp` (`u32`, `i32`, `f32`, ...) are the exception. Keep `camelCase` for variables, functions, and parameters.
- Namespace-scope constants are `inline constexpr` (e.g. `win32::windowMessage`); file-local fixed values are `constexpr` (e.g. `width`, `height`). Close a namespace with a `} // namespace ...` comment.
- Include fixed-width integer/float aliases from `type.hpp` rather than redefining them locally.
- All headers use `#pragma once` as their include guard (`app.hpp`, `tools.hpp`, `type.hpp`, `win32.hpp`, `windows.hpp`).
- Use angle brackets for standard/third-party headers (`<vulkan/vulkan.hpp>`, `<Windows.h>`) and quotes for local headers (`"app.hpp"`, `"win32.hpp"`).
- Supply compile definitions (`VK_USE_PLATFORM_WIN32_KHR`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`) through the build configuration, not with `#define` in core source (`main.cpp`, `windows.hpp`).
- Prefer `vk::True` / `vk::False` over `VK_TRUE` / `VK_FALSE`; use plain `bool` for application logic.
- Comments and exception messages are in Vietnamese — match that style when editing existing files.