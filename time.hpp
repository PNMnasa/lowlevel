#pragma once

#include <chrono>

namespace time {

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

template <typename T = float>
using Seconds = std::chrono::duration<T>;

template <typename T = double>
using Milliseconds = std::chrono::duration<T, std::milli>;

inline TimePoint now() noexcept {
    return Clock::now();
}

template <typename T = float>
constexpr T toSeconds(Clock::duration d) noexcept {
    return std::chrono::duration<T, std::milli>(d).count();
}

template <typename T = double>
constexpr T toMilliseconds(Clock::duration d) noexcept {
    return std::chrono::duration_cast<Milliseconds<T>>(d).count();
}

template <typename T = float>
struct DeltaTimer {
    TimePoint last{now()};

    constexpr void reset() noexcept {
        last = now();
    }

    constexpr T tick() noexcept {
        const TimePoint current = now();
        const T dt = toSeconds<T>(current - last);
        last = current;
        return dt;
    }
};

template <typename T = float>
struct Stopwatch {
    TimePoint start{now()};

    constexpr void reset() noexcept {
        start = now();
    }

    constexpr Clock::duration elapsed() const noexcept {
        return now() - start;
    }

    constexpr T elapsedSeconds() const noexcept {
        return toSeconds<T>(elapsed());
    }

    template <typename U = double>
    constexpr U elapsedMilliseconds() const noexcept {
        return toMilliseconds<U>(elapsed());
    }
};

using delta_timer = DeltaTimer<float>;
using stopwatch = Stopwatch<float>;

} // namespace time