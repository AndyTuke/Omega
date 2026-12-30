#pragma once

#include <Audio/StereoSample.h>

#include <array>
#include <vector>

namespace omega
{
// A small, dark metal tank, as a cheap digital reverb of few delays makes it: they are short and far apart, so it rings instead of
// spreading. Call it at a low rate of its own, about 31 kHz:
// the delays are counted in samples, so a lower one makes a bigger, darker room.
class TankReverb
{
public:
    void prepare()
    {
        for (size_t i = 0; i < spreads.size(); ++i)
            spreads[i].assign ((size_t) spreadLengths[i], 0.0f);
        for (size_t i = 0; i < lines.size(); ++i)
            lines[i].assign ((size_t) lineLengths[i], 0.0f);
        spreadAt = {};
        lineAt = {};
        dark = {};
        softened = 0.0f;
    }

    StereoSample next (float in) noexcept
    {
        softened += 0.62f * (in - softened); // about 5 kHz
        float x = softened;
        for (size_t i = 0; i < spreads.size(); ++i)
        {
            auto& cell = spreads[i][spreadAt[i]];
            const float out = cell - 0.62f * x;
            cell = x + 0.62f * out;
            x = out;
            spreadAt[i] = (spreadAt[i] + 1) % spreads[i].size();
        }
        std::array<float, 4> o {};
        for (size_t i = 0; i < o.size(); ++i)
            o[i] = dark[i] += 0.42f * (lines[i][lineAt[i]] - dark[i]); // each time round it loses its top, from about 2.7 kHz
        // Each line hears all four, turned so that nothing is gained or lost but by the share.
        const float a = o[0] + o[1], b = o[0] - o[1], c = o[2] + o[3], d = o[2] - o[3];
        const std::array<float, 4> mixed { a + c, b + d, a - c, b - d };
        for (size_t i = 0; i < o.size(); ++i)
        {
            lines[i][lineAt[i]] = x + 0.5f * shares[i] * mixed[i];
            lineAt[i] = (lineAt[i] + 1) % lines[i].size();
        }
        return { 0.75f * (o[0] - o[2]) + 0.35f * o[1], 0.75f * (o[1] - o[3]) + 0.35f * o[2] };
    }

private:
    static constexpr std::array<int, 3> spreadLengths { 97, 211, 337 };          // 3 to 11 ms
    static constexpr std::array<int, 4> lineLengths { 419, 563, 743, 881 };     // 13 to 28 ms
    static constexpr std::array<float, 4> shares { 0.89f, 0.86f, 0.82f, 0.79f }; // together about 0.8 s
    std::array<std::vector<float>, 3> spreads;
    std::array<std::vector<float>, 4> lines;
    std::array<size_t, 3> spreadAt {};
    std::array<size_t, 4> lineAt {}; // of the value about to come out, and be written over
    std::array<float, 4> dark {};
    float softened = 0.0f;
};
} // namespace omega
