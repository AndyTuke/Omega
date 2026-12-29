#pragma once

#include <Sequencer/NoteSequencer.h>

#include <array>
#include <cmath>

namespace omega
{
// The ASSIGN socket of a semi-modular synth with a note sequencer: one of sixteen signals, in volts.
inline constexpr const char* assignNames[16] =
{
    "Accent", "Clock", "Clock / 2", "Clock / 4", "Step Ramp", "Step Saw", "Step Triangle", "Step Random",
    "Step 1 Trigger", "MIDI Velocity", "MIDI Pressure", "MIDI Pitch Bend", "MIDI CC1", "MIDI CC2", "MIDI CC4", "MIDI CC7"
};

// Live MIDI values it can carry, 0 to 1 (pitch bend -1 to +1).
enum MidiValue { midiVelocity, midiPressure, midiBend, midiCc1, midiCc2, midiCc4, midiCc7, numMidiValues };
using MidiValues = std::array<float, numMidiValues>;

inline float assignedVolts (int mode, const NoteSequencer& head, int length, bool clockHigh, bool accented, float randomVolts,
                            const MidiValues& midi, double sampleRate) noexcept
{
    const auto progress = (float) head.progress();
    switch (mode)
    {
        case 0:  return accented ? 5.0f : 0.0f;
        case 1:  return clockHigh ? 5.0f : 0.0f;
        case 2:  return clockHigh && head.pulsesPlayed() % 2 == 0 ? 5.0f : 0.0f;
        case 3:  return clockHigh && head.pulsesPlayed() % 4 == 0 ? 5.0f : 0.0f;
        case 4:  return length > 1 ? 5.0f * (float) head.place() / (float) (length - 1) : 0.0f;
        case 5:  return 5.0f * progress;
        case 6:  return 5.0f * (1.0f - std::fabs (progress * 2.0f - 1.0f));
        case 7:  return randomVolts;
        case 8:  return head.place() == 0 && head.samplesInto() < 0.005 * sampleRate ? 5.0f : 0.0f;
        case 9:  return 5.0f * midi[midiVelocity];
        case 10: return 5.0f * midi[midiPressure];
        case 11: return 5.0f * midi[midiBend];
        case 12: return 5.0f * midi[midiCc1];
        case 13: return 5.0f * midi[midiCc2];
        case 14: return 5.0f * midi[midiCc4];
        default: return 5.0f * midi[midiCc7];
    }
}
} // namespace omega
