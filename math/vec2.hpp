#pragma once

#include "common.hpp"

#include <cstddef>

namespace math {

template <typename T>
struct Vec2 {
    T x{};
    T y{};

    constexpr Vec2() noexcept = default;
    constexpr Vec2(T xVal, T yVal) noexcept : x(xVal), y(yVal) {}

    constexpr T& operator[](std::size_t i) noexcept { return i == 0 ? x : y; }
    constexpr const T& operator[](std::size_t i) const noexcept { return i == 0 ? x : y; }

    constexpr Vec2 operator+() const noexcept { return *this; }
    constexpr Vec2 operator-() const noexcept { return {-x, -y}; }

    constexpr Vec2& operator+=(const Vec2& rhs) noexcept {
        x += rhs.x;
        y += rhs.y;
        return *this;
    }

    constexpr Vec2& operator-=(const Vec2& rhs) noexcept {
        x -= rhs.x;
        y -= rhs.y;
        return *this;
    }

    constexpr Vec2& operator*=(T s) noexcept {
        x *= s;
        y *= s;
        return *this;
    }

    constexpr Vec2& operator/=(T s) noexcept {
        x /= s;
        y /= s;
        return *this;
    }

    friend constexpr Vec2 operator+(Vec2 lhs, const Vec2& rhs) noexcept {
        lhs += rhs;
        return lhs;
    }

    friend constexpr Vec2 operator-(Vec2 lhs, const Vec2& rhs) noexcept {
        lhs -= rhs;
        return lhs;
    }

    friend constexpr Vec2 operator*(Vec2 lhs, T s) noexcept {
        lhs *= s;
        return lhs;
    }

    friend constexpr Vec2 operator*(T s, Vec2 rhs) noexcept {
        rhs *= s;
        return rhs;
    }

    friend constexpr Vec2 operator/(Vec2 lhs, T s) noexcept {
        lhs /= s;
        return lhs;
    }

    friend constexpr bool operator==(const Vec2&, const Vec2&) noexcept = default;
};

using vec2 = Vec2<float>;

// --- Phép toán đại số tuyến tính cho Vec2 ---

template <typename T>
constexpr T dot(const Vec2<T>& a, const Vec2<T>& b) noexcept {
    return a.x * b.x + a.y * b.y;
}

template <typename T>
constexpr T lengthSq(const Vec2<T>& v) noexcept {
    return dot(v, v);
}

template <typename T>
constexpr T length(const Vec2<T>& v) noexcept {
    return sqrt(lengthSq(v));
}

template <typename T>
constexpr Vec2<T> normalize(const Vec2<T>& v) noexcept {
    const T len = length(v);
    return len > static_cast<T>(0) ? (v / len) : Vec2<T>{};
}

template <typename T>
constexpr T distanceSq(const Vec2<T>& a, const Vec2<T>& b) noexcept {
    return lengthSq(b - a);
}

template <typename T>
constexpr T distance(const Vec2<T>& a, const Vec2<T>& b) noexcept {
    return length(b - a);
}

template <typename T>
constexpr Vec2<T> lerp(const Vec2<T>& a, const Vec2<T>& b, T t) noexcept {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)};
}

template <typename T>
constexpr bool approxEqual(
    const Vec2<T>& a,
    const Vec2<T>& b,
    T eps = static_cast<T>(1e-5)
) noexcept {
    return approxEqual(a.x, b.x, eps) && approxEqual(a.y, b.y, eps);
}

} // namespace math