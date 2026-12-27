#pragma once

#include <Sequencer/DrumSequencer.h>

#include <cstdint>

namespace omega
{
// Steps on a drum machine with two strengths of hit. A soft one is half velocity, -12 dB; a drum played by hand is recorded
// as soft when it is nearer that than a full hit.
enum class Loudness { off, soft, loud };
inline constexpr float softVelocity = 0.5f, softBelow = 0.75f;

// Any thread.
inline Loudness stepOf (const DrumPattern& p, int voice, int step) noexcept
{
    const auto v = (std::size_t) voice;
    return (p.hits[v] >> step & 1) == 0 ? Loudness::off : (p.soft[v] >> step & 1) != 0 ? Loudness::soft : Loudness::loud;
}

// others: the voices that cannot sound together with this one, a bit each. A hit takes their place on the step.
inline void setStepAlone (DrumSequencer& s, std::uint32_t others, int pattern, int voice, int step, Loudness loudness) noexcept
{
    if (loudness != Loudness::off)
        for (int other = 0; other < DrumPattern::maxVoices; ++other)
            if ((others >> other & 1u) != 0)
                s.setHit (pattern, other, step, false);
    s.setHit (pattern, voice, step, loudness != Loudness::off, loudness == Loudness::soft);
}

// For patterns made up on the spot. state: any number but 0.
inline std::uint32_t nextRandom (std::uint32_t& state) noexcept
{
    state ^= state << 13; state ^= state >> 17; state ^= state << 5;
    return state >> 8;
}
} // namespace omega
