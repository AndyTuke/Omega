#pragma once

#include "Audio/Effects/InsertEffect.h"

#include <cmath>
#include <memory>

namespace omega
{
// One knob of an insert effect. A knob's place from 0 to 1 turns into its value here and nowhere else, for the sound and for
// the window.
struct InsertKnob
{
    const char* label = nullptr; // printed, six letters at most; none: the effect has no such knob
    const char* name = nullptr;  // in full, for the status bar
    const char* unit = "";
    float from = 0.0f, to = 1.0f;
    float middle = 0.5f;         // the value half way round
    float standard = 0.5f;       // where it starts
    const char* const* choices = nullptr; // a name for each whole number, or a plain value

    float valueAt (float place) const noexcept
    {
        place = std::fmin (1.0f, std::fmax (0.0f, place));
        const float v = from + (to - from) * std::pow (place, 1.0f / bend());
        return choices != nullptr ? std::round (v) : v;
    }
    float placeOf (float value) const noexcept { return std::pow (std::fmin (1.0f, std::fmax (0.0f, (value - from) / (to - from))), bend()); }

private:
    float bend() const noexcept { return std::log (0.5f) / std::log ((middle - from) / (to - from)); }
};

struct InsertType
{
    enum Kind { level, colour, movement, pitch, numKinds };
    const char* name = nullptr; // "Compressor"
    const char* shown = nullptr; // on the button, ten letters at most
    Kind kind = level;
    bool mainOnly = false; // it delays the sound, so it is offered on the main output only
    InsertKnob knobs[InsertEffect::numKnobs];
};

// The numbers are saved with projects: a new type goes at the end, and none is ever taken out or moved. 0 is none.
enum class Insert { none, equaliser, compressor, gate, limiter, overdrive, tape, folder, crusher, tremolo, ringModulator, shifter, comb, vowel, filter, count };
inline constexpr int numInsertTypes = (int) Insert::count;

const InsertType& insertType (int number) noexcept; // any number: one there is no type for is none
std::unique_ptr<InsertEffect> makeInsert (int number); // nullptr for none
} // namespace omega
