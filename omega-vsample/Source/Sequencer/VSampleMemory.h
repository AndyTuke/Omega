#pragma once

#include "Audio/VSampleParams.h"

#include <atomic>
#include <cmath>
#include <cstdint>

namespace omega::vsample
{
// Where a knob goes on each step: a row for every one, and a second for the three that move within a step, to where they end.
enum Lane { speedEnd = numPartKnobs, levelEnd, panEnd, numLanes };
constexpr int endLaneOf (int knob) noexcept { return knob == speed ? speedEnd : knob == level ? levelEnd : knob == pan ? panEnd : -1; }
constexpr int knobOfLane (int lane) noexcept { return lane == speedEnd ? speed : lane == levelEnd ? level : lane == panEnd ? pan : lane; }

// What a sequence keeps for one part besides its steps. Plain data, for presets and saved states.
struct PartSound
{
    int sample = 0;                                  // 0 to 99
    std::array<float, numPartKnobs> knobs {};        // in each knob's own units
    std::array<bool, numPartSwitches> switches {};
    std::array<std::array<std::uint8_t, stepCount>, numLanes> moves {}; // 0: the knob is left alone on the step, else as stored

    static constexpr std::uint8_t stored (float share) noexcept { return (std::uint8_t) (1.5f + 127.0f * std::clamp (share, 0.0f, 1.0f)); } // 128 places, as on the original
    static constexpr float shareOf (std::uint8_t value) noexcept { return (float) (value - 1) / 127.0f; }
    static constexpr PartSound initial (int part) noexcept
    {
        PartSound s;
        constexpr int kit[numParts] { 0, 12, 22, 28, 34, 40, 46, 52, 58, 64 }; // VSampleRecordings.cpp
        s.sample = kit[part];
        for (int k = 0; k < numPartKnobs; ++k)
            s.knobs[(size_t) k] = partKnobs[k].initially;
        for (int w = 0; w < numPartSwitches; ++w)
            s.switches[(size_t) w] = partSwitches[w].initially;
        return s;
    }
    bool operator== (const PartSound&) const = default;
};

// The sounds of all ten sequences, and the six songs. Any thread may read and write it at any time: each value is atomic, as in
// DrumSequencer, which keeps the steps.
class VSampleMemory
{
public:
    VSampleMemory() noexcept { clear(); }
    void clear() noexcept
    {
        for (int s = 0; s < numSequences; ++s)
            clearSequence (s);
        for (int s = 0; s < numSongs; ++s)
            setSong (s, {});
    }
    void clearSequence (int sequence) noexcept
    {
        for (int p = 0; p < numParts; ++p)
            setSound (sequence, p, PartSound::initial (p));
    }

    PartSound sound (int sequence, int part) const noexcept
    {
        const auto& s = at (sequence, part);
        PartSound out;
        out.sample = s.sample.load (relaxed);
        for (size_t k = 0; k < numPartKnobs; ++k)
            out.knobs[k] = s.knobs[k].load (relaxed);
        for (size_t w = 0; w < numPartSwitches; ++w)
            out.switches[w] = s.switches[w].load (relaxed);
        for (size_t l = 0; l < numLanes; ++l)
            for (size_t i = 0; i < stepCount; ++i)
                out.moves[l][i] = s.moves[l][i].load (relaxed);
        return out;
    }
    void setSound (int sequence, int part, const PartSound& from) noexcept
    {
        setSample (sequence, part, from.sample);
        for (int k = 0; k < numPartKnobs; ++k)
            setKnob (sequence, part, k, from.knobs[(size_t) k]);
        for (int w = 0; w < numPartSwitches; ++w)
            setSwitch (sequence, part, w, from.switches[(size_t) w]);
        for (int l = 0; l < numLanes; ++l)
            for (int i = 0; i < stepCount; ++i)
                setMove (sequence, part, l, i, from.moves[(size_t) l][(size_t) i]);
    }

    int sample (int sequence, int part) const noexcept { return at (sequence, part).sample.load (relaxed); }
    void setSample (int sequence, int part, int place) noexcept { at (sequence, part).sample.store (std::clamp (place, 0, numPlaces - 1), relaxed); }
    float knob (int sequence, int part, int which) const noexcept { return at (sequence, part).knobs[(size_t) which].load (relaxed); }
    void setKnob (int sequence, int part, int which, float value) noexcept
    {
        const auto& spec = partKnobs[which];
        at (sequence, part).knobs[(size_t) which].store (std::isfinite (value) ? std::clamp (value, spec.min, spec.max) : spec.initially, relaxed);
    }
    bool isOn (int sequence, int part, int which) const noexcept { return at (sequence, part).switches[(size_t) which].load (relaxed); }
    void setSwitch (int sequence, int part, int which, bool on) noexcept { at (sequence, part).switches[(size_t) which].store (on, relaxed); }

    std::uint8_t move (int sequence, int part, int lane, int step) const noexcept { return at (sequence, part).moves[(size_t) lane][(size_t) step].load (relaxed); }
    void setMove (int sequence, int part, int lane, int step, std::uint8_t value) noexcept { at (sequence, part).moves[(size_t) lane][(size_t) step].store (std::min<std::uint8_t> (value, 128), relaxed); }
    void clearMoves (int sequence, int part) noexcept
    {
        for (int l = 0; l < numLanes; ++l)
            for (int i = 0; i < stepCount; ++i)
                setMove (sequence, part, l, i, 0);
    }
    bool hasMoves (int sequence, int part) const noexcept
    {
        for (const auto& lane : at (sequence, part).moves)
            for (const auto& m : lane)
                if (m.load (relaxed) != 0)
                    return true;
        return false;
    }

    // A song: up to sixteen sequences in order; one below 0 is a place left out.
    using Song = std::array<std::int8_t, numSongPlaces>;
    static constexpr Song noSong() noexcept
    {
        Song s {};
        s.fill (-1);
        return s;
    }
    Song song (int which) const noexcept
    {
        Song out;
        for (size_t i = 0; i < out.size(); ++i)
            out[i] = songs[(size_t) which][i].load (relaxed);
        return out;
    }
    void setSong (int which, std::initializer_list<int> order) noexcept
    {
        auto s = noSong();
        size_t place = 0;
        for (const int sequence : order)
            if (place < s.size())
                s[place++] = (std::int8_t) sequence;
        setSong (which, s);
    }
    void setSong (int which, const Song& s) noexcept
    {
        for (int i = 0; i < numSongPlaces; ++i)
            setSongPlace (which, i, s[(size_t) i]);
    }
    void setSongPlace (int which, int place, int sequence) noexcept { songs[(size_t) which][(size_t) place].store ((std::int8_t) std::clamp (sequence, -1, numSequences - 1), relaxed); }

private:
    static constexpr auto relaxed = std::memory_order_relaxed;
    struct Part
    {
        std::atomic<int> sample { 0 };
        std::array<std::atomic<float>, numPartKnobs> knobs {};
        std::array<std::atomic<bool>, numPartSwitches> switches {};
        std::array<std::array<std::atomic<std::uint8_t>, stepCount>, numLanes> moves {};
    };
    Part& at (int sequence, int part) noexcept { return parts[(size_t) (sequence * numParts + part)]; }
    const Part& at (int sequence, int part) const noexcept { return parts[(size_t) (sequence * numParts + part)]; }

    std::array<Part, (size_t) (numSequences * numParts)> parts {};
    std::array<std::array<std::atomic<std::int8_t>, numSongPlaces>, numSongs> songs {};
};
} // namespace omega::vsample
