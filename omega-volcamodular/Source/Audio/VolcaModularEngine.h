#pragma once

#include "Audio/VolcaModularParams.h"
#include "Audio/VolcaModularParts.h"

#include <Audio/AntiderivativeShaper.h>
#include <Audio/CornerRounder.h>
#include <Audio/DcBlocker.h>
#include <Audio/Noise.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/StateVariableFilter.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/NoteLines.h>

namespace omega::volcamodular
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int sequence = 0;
    MotionSequencer::Settings steps;
    std::array<float, 12> cents {}; // each note's own tuning, from C
    int octave = 0;
    bool longGates = true;
};

enum Input
{
    inPitch, inRatio, inFold, inMod, inClock, inGate, inAttack, inRelease, inTrigger, inShape, inTime, inSample, inHold,
    inSplitOne, inSplitTwo, inGateOne, inLevelOne, inGateTwo, inLevelTwo, inA, inB, inC, inSpace, inAmount, inCv, inSync, numInputs
};
enum Output
{
    outModulator, outCarrier, outFourth, outThird, outHalf, outGate, outPitch, outHold, outHoldInverted, outHoldEnd, outRise, outRiseInverted, outRiseEnd,
    outStepped, outSmooth, outSplitOneA, outSplitOneB, outSplitTwoA, outSplitTwoB, outCv, outCvPitch, outGateOne, outGateTwo, outSum, outDifference, outSpace,
    outSync, outMix, outBothGates, numOutputs
};

// Two triangle oscillators, one bending the other's pitch, and a wave folder; two envelopes; two low-pass gates; a sample and
// hold; a mixer; a small room. Every connection between them is a normal of the patch bay, so any can be patched over. With
// the family's sequencer and recorded knobs. No JUCE here: the processor calls tick() once per sample at twice the host rate.
class VolcaModularEngine
{
public:
    VolcaModularEngine();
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
    float steppedVolts() const noexcept { return bay.readOutput (outStepped); }
    float smoothVolts() const noexcept { return bay.readOutput (outSmooth); }

private:
    friend class NoteLines<1>;
    void begin (int line, const StepNotePlayer::Event&, bool byHand) noexcept;
    void end (int line, int note) noexcept;

    float knob (int which) const noexcept { return moved[(size_t) which].getCurrent(); }
    float driven (int which, int input) const noexcept { return std::clamp (knob (which) + 0.2f * bay.read (input), 0.0f, 1.0f); } // a knob and the voltage at its pin
    void tickSequence() noexcept;
    void tickFunctions() noexcept;
    void tickSource() noexcept;

    // The more it is opened the louder and the brighter.
    struct LowPassGate
    {
        CornerRounder level;
        StateVariableFilter filter;
        int untilControl = 0;
    };
    float throughGate (LowPassGate&, float in, float levelVolts, float cutoffKnob) noexcept;

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, 1, numMotionKnobs, (1u << numMotionKnobs) - 1u };
    StepNotes stepNotes { numSequences, 1, 1 };
    NoteLines<1> lines { sequence, stepNotes };
    SmoothedKnobs<numKnobs> knobs;
    std::array<Smoother, numMotionKnobs> moved; // the knobs as the sequence has them, without its steps' edges

    AntiderivativeShaper<> folder;
    CornerRounder foldNow, amountNow;
    AttackHoldRelease holds;
    RiseFall rises;
    EdgeDetector riseEdge, gateEdge;
    Pulse holdEnd, riseEnd;
    Woggle woggle;
    WhiteNoise white;
    std::array<LowPassGate, 2> gates;
    SpaceOut room;
    DcBlocker coupling;

    double sampleRate = 96000.0, carrier = 0.0, modulator = 0.0;
    double attackTime = 0.001, releaseTime = 0.1, cycleTime = 0.1;
    float rising = 0.5f;
    float pitchVolts = -2.0f, wheel = 0.0f, clockVolts = 0.0f;
    int played = 36, gateLeft = 0, gapLeft = 0, gatesCounted = -1, untilTimes = 0;
    bool gate = false, isShort = false, wentRound = false;
};
} // namespace omega::volcamodular
