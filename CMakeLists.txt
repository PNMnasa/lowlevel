cmake_minimum_required(VERSION 3.20)
project(VulkanRaiiApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "Dự án này đang cấu hình riêng cho nền tảng Windows (Win32 + VK_USE_PLATFORM_WIN32_KHR).")
endif()

find_package(Vulkan REQUIRED)

add_executable(${PROJECT_NAME}
    main.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    VK_USE_PLATFORM_WIN32_KHR
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Vulkan::Vulkan
    user32
    gdi32
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /Wall /permissive-)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()