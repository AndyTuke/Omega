#pragma once

#include <array>
#include <cmath>
#include <initializer_list>

namespace omega
{
// The scales a generative sequencer can snap its voltages to, in the order the reference
// instrument numbers them (mode 1 is the first). Pitch is 1 volt per octave, so a semitone
// is 1/12 V.
enum class Scale : int
{
    unquantised, chromatic, major, pentatonic, melodicMinor, harmonicMinor, diminished,
    wholeTone, hirajoshi, suspendedSeventh, majorSeventh, majorThirteenth, minorSeventh,
    minorEleventh, hangDrum, minorThirds,
    count
};

struct ScaleInfo
{
    const char* name;
    unsigned noteMask; // bit n set: n semitones above the root is allowed
};

namespace detail
{
constexpr unsigned notes (std::initializer_list<int> semitones)
{
    unsigned mask = 0;
    for (int s : semitones)
        mask |= 1u << s;
    return mask;
}
} // namespace detail

// The manual names these scales but lists the notes of only some. Pentatonic is taken as major
// pentatonic, Diminished 6th as the whole-half octatonic scale, Hang Drum as a natural-minor
// ("Kurd") layout; the rest follow the chord and scale names directly.
inline constexpr std::array<ScaleInfo, (size_t) Scale::count> scaleTable
{{
    { "Unquantized",         0 },
    { "Chromatic",           detail::notes ({ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }) },
    { "Major",               detail::notes ({ 0, 2, 4, 5, 7, 9, 11 }) },
    { "Pentatonic",          detail::notes ({ 0, 2, 4, 7, 9 }) },
    { "Melodic Minor",       detail::notes ({ 0, 2, 3, 5, 7, 9, 11 }) },
    { "Harmonic Minor",      detail::notes ({ 0, 2, 3, 5, 7, 8, 11 }) },
    { "Diminished 6th",      detail::notes ({ 0, 2, 3, 5, 6, 8, 9, 11 }) },
    { "Whole Tone",          detail::notes ({ 0, 2, 4, 6, 8, 10 }) },
    { "Hirajoshi Pentatonic", detail::notes ({ 0, 2, 3, 7, 8 }) },
    { "7 Sus 4",             detail::notes ({ 0, 5, 7, 10 }) },
    { "Major 7th",           detail::notes ({ 0, 4, 7, 11 }) },
    { "Major 13th",          detail::notes ({ 0, 2, 4, 7, 9, 11 }) },
    { "Minor 7th",           detail::notes ({ 0, 3, 7, 10 }) },
    { "Minor 11th",          detail::notes ({ 0, 2, 3, 5, 7, 10 }) },
    { "Hang Drum",           detail::notes ({ 0, 2, 3, 5, 7, 8, 10 }) },
    { "Quads (Minor 3rds)",  detail::notes ({ 0, 3, 6, 9 }) },
}};

// Snaps a pitch voltage to the nearest note of the chosen scale. A root offset moves the whole
// scale (a MIDI note transposes it); when two notes are equally near the lower one wins.
class Quantizer
{
public:
    void setScale (Scale s) noexcept { scale = s; notes = scaleTable[(size_t) s].noteMask; }
    Scale getScale() const noexcept { return scale; }
    void setNotes (unsigned noteMask) noexcept { notes = noteMask; } // a scale of one's own, as ScaleInfo's

    // Semitones above the nominal root; may be fractional or negative.
    void setRootSemitones (float semitones) noexcept { root = semitones; }

    float process (float volts) const noexcept
    {
        if (notes == 0)
            return volts;

        const float fromRoot = volts * 12.0f - root;
        const float octave = std::floor (fromRoot / 12.0f);
        const float within = fromRoot - octave * 12.0f; // 0 up to (just under) 12

        float best = 0.0f;
        float bestDistance = 1.0e9f;
        for (int note = 0; note <= 12; ++note)
        {
            if (! (notes & (1u << (note % 12))))
                continue;

            const float distance = std::fabs (within - (float) note);
            if (distance < bestDistance) // strict, so a tie keeps the lower note
            {
                bestDistance = distance;
                best = (float) note;
            }
        }
        return (octave * 12.0f + best + root) / 12.0f;
    }

private:
    Scale scale = Scale::major;
    unsigned notes = scaleTable[(size_t) Scale::major].noteMask;
    float root = 0.0f;
};
} // namespace omega
