#pragma once

#include "math_constants.hpp"

#include <algorithm>
#include <cmath>

namespace math {

using std::abs;
using std::clamp;
using std::cos;
using std::lerp;
using std::sin;
using std::sqrt;
using std::tan;

template <typename T>
constexpr T radians(T deg) noexcept {
    return static_cast<T>(deg * constants::deg_to_rad_v<T>);
}

template <typename T>
constexpr T degrees(T rad) noexcept {
    return static_cast<T>(rad * constants::rad_to_deg_v<T>);
}

template <typename T>
constexpr bool approxEqual(T a, T b, T eps = static_cast<T>(1e-5)) noexcept {
    return abs(a - b) <= eps;
}

} // namespace math