#pragma once

#include "Audio/VTrioParams.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/DiodeRingFilter.h>
#include <Audio/Drift.h>
#include <Audio/Oscillator.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/HeldKeys.h>
#include <Sequencer/MotionSequencer.h>
#include <Sequencer/StepNotePlayer.h>

namespace omega::vtrio
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int sequence = 0;
    MotionSequencer::Settings steps;
    int group = together;
    int chosen = 0;                                      // the oscillator whose sequence the keys play
    std::array<bool, numOscillators> muted {}, square {};
    bool lfoToAmp = false, lfoToPitch = false, lfoToCutoff = true, lfoSquare = false;
    bool sustain = false, ampEnvelope = false;
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// Three oscillators, each played by a line of its own or together with others, into one filter, one envelope, one LFO and one
// amplifier: a new note on any line starts the envelope again for all. With the family's sequencer and recorded knobs.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class VTrioEngine
{
public:
    VTrioEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;

    PatchBay& patchBay() noexcept { return bay; }
    MotionSequencer& motionSequencer() noexcept { return sequence; }
    DrumSequencer& sequencer() noexcept { return sequence.patterns(); }
    StepNotes& notes() noexcept { return stepNotes; }

    // A key, on the panel or over MIDI, plays the chosen oscillator's line, and is written down while recording.
    void noteOn (int note, int velocity) noexcept;
    void noteOff (int note) noexcept;
    void allNotesOff() noexcept;
    void setBend (float semitones) noexcept { bend = semitones; }

    float tick() noexcept;
    int noteSounding (int oscillator) const noexcept { return voices[(size_t) oscillator].gate ? voices[(size_t) oscillator].note : -1; }

private:
    struct Voice
    {
        Oscillator oscillator;
        Drift drift;
        SwitchFade heard, shape;
        Smoother tuning;             // the PITCH knob and OCTAVE, in octaves
        int note = 45;
        double glide = 45.0;         // on its way to that note
        bool gate = false;           // its key is down
        bool open = false;           // it is heard: from its note on, until another line plays after its key is up
        bool sliding = false;
    };

    void begin (int line, int note, bool slides) noexcept;
    void end (int line, int note) noexcept;
    void play (int line, const StepNotePlayer::Event&) noexcept;
    void startStep() noexcept;
    float knob (int which) const noexcept { return moved[(size_t) which].getCurrent(); }

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, 1, numMotionKnobs, (1u << numMotionKnobs) - 1u - (1u << octave | 1u << pitch1 | 1u << pitch2 | 1u << pitch3) };
    StepNotes stepNotes { numSequences, numOscillators, 1 };
    std::array<StepNotePlayer, numOscillators> players;
    std::array<HeldKeys, numOscillators> held;
    SmoothedKnobs<numKnobs> knobs;
    std::array<Smoother, numMotionKnobs> moved; // the knobs as the sequence has them, without its steps' edges
    std::array<Voice, numOscillators> voices;
    AdsrEnvelope envelope, gateEnvelope;
    DiodeRingFilter filter;
    DcBlocker coupling;
    CornerRounder lfoCorner;
    SwitchFade byEnvelope;
    double lfoPhase = 0.0, lfoIncrement = 0.0, sampleRate = 96000.0;
    float bend = 0.0f;
    int untilControl = 0;
};
} // namespace omega::vtrio
