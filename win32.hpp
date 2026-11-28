#pragma once
#include <cstdint>

#include <Windows.h>

#include "type.hpp"

namespace win32::windowMessage {

inline constexpr u32 NOEVENT = WM_NULL;
inline constexpr u32 CREATE  = WM_CREATE;
inline constexpr u32 DESTROY = WM_DESTROY;
inline constexpr u32 MOVE    = WM_MOVE;
inline constexpr u32 SIZE    = WM_SIZE;
    
} // namespace win32::windowMessage