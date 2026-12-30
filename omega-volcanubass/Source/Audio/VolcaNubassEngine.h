#pragma once

#include "Audio/TubeStage.h"
#include "Audio/VolcaNubassParams.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DiodeLadder.h>
#include <Audio/Drift.h>
#include <Audio/Oscillator.h>
#include <Audio/PedalDistortion.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/NoteLines.h>

#include <utility>

namespace omega::volcanubass
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int sequence = 0;
    MotionSequencer::Settings steps;
    bool square = false, lfoSquare = false, lfoToAmp = false, lfoToPitch = false, lfoToCutoff = true, lfoSync = false, sustain = false;
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// An oscillator through one valve and its sub-oscillator, an octave down, driven through another; a diode ladder, an amplifier
// opened by the key, and an overdrive with a tone knob. With the family's sequencer, whose steps can be lifted by octaves,
// accented and slid, and recorded knobs. No JUCE here: the processor calls tick() once per sample at twice the host rate.
class VolcaNubassEngine
{
public:
    VolcaNubassEngine();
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
    void setBend (float semitones) noexcept { bend = semitones; }

    float tick() noexcept;
    int noteSounding() const noexcept { return gate ? played : -1; }
    float takeGlow() noexcept { return std::exchange (glow, 0.0f); } // how hard the valve has worked since it was last asked

private:
    friend class NoteLines<1>;
    void begin (int line, const StepNotePlayer::Event&, bool byHand) noexcept;
    void end (int line, int note) noexcept;
    float knob (int which) const noexcept { return moved[(size_t) which].getCurrent(); }

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, 1, numMotionKnobs, (1u << numMotionKnobs) - 1u - (1u << pitch) };
    StepNotes stepNotes { numSequences, 1, 1 };
    NoteLines<1> lines { sequence, stepNotes };
    SmoothedKnobs<numKnobs> knobs;
    std::array<Smoother, numMotionKnobs> moved; // the knobs as the sequence has them, without its steps' edges

    Oscillator oscillator, sub;
    TubeStage valve, subValve;
    Drift drift;
    SwitchFade shape;
    AdsrEnvelope envelope, gateEnvelope;
    DiodeLadder filter;
    PedalDistortion overdrive;
    DcBlocker coupling;
    CornerRounder lfoCorner;
    Smoother accentNow;
    double lfoPhase = 0.0, lfoIncrement = 0.0, sampleRate = 96000.0;
    double glide = 45.0, target = 45.0, slide = slideSeconds[0]; // the pitch, in MIDI notes, on its way to the note's
    int played = 45;
    bool gate = false, sliding = false, slideNext = false; // slideNext: the slide out of the step now playing is a long one
    float bend = 0.0f, accentTarget = 0.0f, glow = 0.0f;
    int untilControl = 0;
};
} // namespace omega::volcanubass
