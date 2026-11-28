#pragma once

#include <numbers>

namespace math::constants {

using namespace std::numbers;

template <typename T = float>
inline constexpr T tau_v = static_cast<T>(2.0L) * std::numbers::pi_v<long double>;

template <typename T = float>
inline constexpr T half_pi_v = static_cast<T>(0.5L) * std::numbers::pi_v<long double>;

template <typename T = float>
inline constexpr T quarter_pi_v = static_cast<T>(0.25L) * std::numbers::pi_v<long double>;

template <typename T = float>
inline constexpr T inv_tau_v = static_cast<T>(0.5L) * std::numbers::inv_pi_v<long double>;

template <typename T = float>
inline constexpr T inv_sqrt2_v = static_cast<T>(1.0L) / std::numbers::sqrt2_v<long double>;

template <typename T = float>
inline constexpr T deg_to_rad_v = std::numbers::pi_v<long double> / static_cast<T>(180.0L);

template <typename T = float>
inline constexpr T rad_to_deg_v = static_cast<T>(180.0L) / std::numbers::pi_v<long double>;

} // namespace math::constants