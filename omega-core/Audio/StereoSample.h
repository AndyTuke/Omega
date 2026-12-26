#pragma once

namespace omega
{
// One sample for each ear. A mono instrument's float becomes one with both sides the same.
struct StereoSample
{
    constexpr StereoSample (float both = 0.0f) noexcept : left (both), right (both) {}
    constexpr StereoSample (float l, float r) noexcept : left (l), right (r) {}

    // Both in one ear, for a mono output: a sound in the middle keeps its level.
    constexpr float mono() const noexcept { return 0.5f * (left + right); }

    float left, right;
};

constexpr StereoSample operator* (StereoSample s, float gain) noexcept { return { s.left * gain, s.right * gain }; }
} // namespace omega
