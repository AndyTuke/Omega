#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace omega
{
// White noise, -1 to +1, from a small xorshift generator. The seed is a plain number so a
// sequence is repeatable (tests, saved projects) and the audio thread never touches a global.
class WhiteNoise
{
public:
    explicit WhiteNoise (std::uint32_t seed = 0x9E3779B9u) noexcept { setSeed (seed); }
    void setSeed (std::uint32_t seed) noexcept { state = seed != 0 ? seed : 0x9E3779B9u; }

    // One value a sample spreads the noise thinner over what we hear the higher the rate. After this each value is held for
    // as many samples as the rate is times 96 kHz, so it is as loud, and as big, at every rate. An engine that makes up for
    // the rate itself leaves this out.
    void prepare (double sampleRate) noexcept
    {
        every = std::max (1, (int) std::lround (sampleRate / 96000.0));
        left = 0;
    }

    float next() noexcept
    {
        if (every > 1)
        {
            if (left == 0)
            {
                left = every;
                held = fresh();
            }
            --left;
            return held;
        }
        return fresh();
    }

private:
    float fresh() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (float) ((double) state / 2147483648.0 - 1.0);
    }

    std::uint32_t state = 0x9E3779B9u;
    int every = 1, left = 0;
    float held = 0.0f;
};

// White noise with a tone control: 0 is dark (low frequencies), 0.5 is plain white, 1 is
// bright (low frequencies removed).
class ToneNoise
{
public:
    void prepare (double newSampleRate) noexcept
    {
        smoothing = (float) (1.0 - std::exp (-6.283185307179586 * 800.0 / newSampleRate));
        source.prepare (newSampleRate);
        reset();
    }

    void reset() noexcept { low = 0.0f; }
    void setSeed (std::uint32_t seed) noexcept { source.setSeed (seed); }
    void setTone (float newTone) noexcept { tone = std::clamp (newTone, 0.0f, 1.0f); }

    float next() noexcept
    {
        const float white = source.next();
        low += smoothing * (white - low);

        if (tone < 0.5f)
            return low + (white - low) * (tone * 2.0f);

        const float high = white - low;
        return white + (high - white) * ((tone - 0.5f) * 2.0f);
    }

private:
    WhiteNoise source;
    float low = 0.0f, smoothing = 0.1f, tone = 0.5f;
};
} // namespace omega
