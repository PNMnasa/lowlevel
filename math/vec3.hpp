#pragma once

#include "common.hpp"

#include <cstddef>

namespace math {

template <typename T>
struct Vec3 {
    T x{};
    T y{};
    T z{};

    constexpr Vec3() noexcept = default;
    constexpr Vec3(T xVal, T yVal, T zVal) noexcept : x(xVal), y(yVal), z(zVal) {}

    constexpr T& operator[](std::size_t i) noexcept {
        return i == 0 ? x : (i == 1 ? y : z);
    }

    constexpr const T& operator[](std::size_t i) const noexcept {
        return i == 0 ? x : (i == 1 ? y : z);
    }

    constexpr Vec3 operator+() const noexcept { return *this; }
    constexpr Vec3 operator-() const noexcept { return {-x, -y, -z}; }

    constexpr Vec3& operator+=(const Vec3& rhs) noexcept {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        return *this;
    }

    constexpr Vec3& operator-=(const Vec3& rhs) noexcept {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        return *this;
    }

    constexpr Vec3& operator*=(T s) noexcept {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }

    constexpr Vec3& operator/=(T s) noexcept {
        x /= s;
        y /= s;
        z /= s;
        return *this;
    }

    friend constexpr Vec3 operator+(Vec3 lhs, const Vec3& rhs) noexcept {
        lhs += rhs;
        return lhs;
    }

    friend constexpr Vec3 operator-(Vec3 lhs, const Vec3& rhs) noexcept {
        lhs -= rhs;
        return lhs;
    }

    friend constexpr Vec3 operator*(Vec3 lhs, T s) noexcept {
        lhs *= s;
        return lhs;
    }

    friend constexpr Vec3 operator*(T s, Vec3 rhs) noexcept {
        rhs *= s;
        return rhs;
    }

    friend constexpr Vec3 operator/(Vec3 lhs, T s) noexcept {
        lhs /= s;
        return lhs;
    }

    friend constexpr bool operator==(const Vec3&, const Vec3&) noexcept = default;
};

using vec3 = Vec3<float>;

// --- Phép toán đại số tuyến tính cho Vec3 ---

template <typename T>
constexpr T dot(const Vec3<T>& a, const Vec3<T>& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

template <typename T>
constexpr Vec3<T> cross(const Vec3<T>& a, const Vec3<T>& b) noexcept {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

template <typename T>
constexpr T lengthSq(const Vec3<T>& v) noexcept {
    return dot(v, v);
}

template <typename T>
constexpr T length(const Vec3<T>& v) noexcept {
    return sqrt(lengthSq(v));
}

template <typename T>
constexpr Vec3<T> normalize(const Vec3<T>& v) noexcept {
    const T len = length(v);
    return len > static_cast<T>(0) ? (v / len) : Vec3<T>{};
}

template <typename T>
constexpr T distanceSq(const Vec3<T>& a, const Vec3<T>& b) noexcept {
    return lengthSq(b - a);
}

template <typename T>
constexpr T distance(const Vec3<T>& a, const Vec3<T>& b) noexcept {
    return length(b - a);
}

// Chiếu vector a lên hướng n (n nên là vector đơn vị)
template <typename T>
constexpr Vec3<T> project(const Vec3<T>& a, const Vec3<T>& n) noexcept {
    return n * dot(a, n);
}

// Phản xạ vector tới d qua pháp tuyến đơn vị n: d - 2 * (d . n) * n
template <typename T>
constexpr Vec3<T> reflect(const Vec3<T>& d, const Vec3<T>& n) noexcept {
    return d - n * (static_cast<T>(2) * dot(d, n));
}

template <typename T>
constexpr Vec3<T> lerp(const Vec3<T>& a, const Vec3<T>& b, T t) noexcept {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t)};
}

template <typename T>
constexpr bool approxEqual(
    const Vec3<T>& a,
    const Vec3<T>& b,
    T eps = static_cast<T>(1e-5)
) noexcept {
    return approxEqual(a.x, b.x, eps) &&
           approxEqual(a.y, b.y, eps) &&
           approxEqual(a.z, b.z, eps);
}

} // namespace math