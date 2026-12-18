#pragma once

namespace leon {

/// Function object returning the smaller argument (the first one on ties), by value.
/// Handy as a combine operation, e.g. `leon::segment_tree<int, leon::minimum>`.
struct minimum {
    template <typename T>
    constexpr T operator()(const T& a, const T& b) const {
        return b < a ? b : a;
    }
};

/// Function object returning the larger argument (the first one on ties), by value.
struct maximum {
    template <typename T>
    constexpr T operator()(const T& a, const T& b) const {
        return a < b ? b : a;
    }
};

} // namespace leon
