#pragma once

#include "Audio/VolcaKickParams.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/AntiderivativeShaper.h>
#include <Audio/DcBlocker.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/NoteLines.h>
#include <Sequencer/Random.h>

namespace omega::volcakick
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int sequence = 0;
    MotionSequencer::Settings steps;
    int roll = 0;
    bool octave = false, twoOctaves = false, sustain = false;
    std::uint32_t effects = 0; // the keys held down after TOUCH FX
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// A filter turned up until it sings on its own, its pitch falling onto the note's; a click through a filter of its own; an
// amplifier, an overdrive and a tone knob. With the family's sequencer, whose steps can be accented, slid and bent the other
// way, and recorded knobs. No JUCE here: the processor calls tick() once per sample at twice the host rate.
class VolcaKickEngine
{
public:
    VolcaKickEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;

    PatchBay& patchBay() noexcept { return bay; }
    MotionSequencer& motionSequencer() noexcept { return sequence; }
    DrumSequencer& sequencer() noexcept { return sequence.patterns(); }
    StepNotes& notes() noexcept { return stepNotes; }

    void noteOn (int note, int velocity) noexcept { lines.press (*this, 0, note, velocity); } // written down while recording
    void noteOff (int note) noexcept { lines.release (*this, note); }
    void allNotesOff() noexcept;
    void setBend (float semitones) noexcept { wheel = semitones; }

    float tick() noexcept;
    int noteSounding() const noexcept { return gate ? played : -1; }

private:
    friend class NoteLines<1>;
    void begin (int line, const StepNotePlayer::Event&, bool byHand) noexcept;
    void end (int line, int note) noexcept;
    void strike (bool slides) noexcept;
    void rollOn() noexcept;
    bool has (int effect) const noexcept { return (settings.effects >> effect & 1u) != 0; }
    int rollNow() const noexcept;
    bool sustains() const noexcept { return settings.sustain || has (sustainFx); }
    float knob (int which) const noexcept { return moved[(size_t) which].getCurrent(); }

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, 1, numMotionKnobs, (1u << numMotionKnobs) - 1u };
    StepNotes stepNotes { numSequences, 1, 1 };
    NoteLines<1> lines { sequence, stepNotes };
    SmoothedKnobs<numKnobs> knobs;
    std::array<Smoother, numMotionKnobs> moved; // the knobs as the sequence has them, without its steps' edges

    AdsrEnvelope envelope;
    AntiderivativeShaper<> diodes, overdrive;
    StateVariableFilter click, dull;
    DcBlocker coupling;
    SwitchFade muted;
    Smoother accentNow;
    Random random { 0x7B0Bu };
    double sampleRate = 96000.0, phase = 0.0, octaves = 0.0;
    bool startsAfresh = true;            // nothing sounds, so the pitch is at once where it should be
    double glide = 45.0;                 // the pitch, in MIDI notes, on its way to the note's
    double fall = 0.0, fallShare = 0.0;  // of the bend: 1 as the kick is struck, down to 0
    float clickLeft = 0.0f;              // of the pulse, in samples
    float driveGain = 1.0f, driveLevel = 1.0f;
    std::array<float, 3> chance { 0.5f, 0.5f, 0.5f }; // PITCH, BEND and TIME while they move at random
    int played = 45, untilControl = 0;
    double rolled = 0.0;                 // how many strikes the roll has made, in all
    std::int64_t rollSeen = 0;
    bool isOpen = false;                 // the envelope: SUSTAIN lets it close with the key, else it falls by itself
    bool gate = false, sliding = false, upwards = false, isRolling = false;
    float accentTarget = 0.0f, wheel = 0.0f;
};
} // namespace omega::volcakick
