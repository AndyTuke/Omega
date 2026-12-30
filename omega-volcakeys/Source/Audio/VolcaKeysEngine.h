#pragma once

#include "Audio/VolcaKeysParams.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/DiodeRingFilter.h>
#include <Audio/Drift.h>
#include <Audio/Effects/StereoDelay.h>
#include <Audio/Oscillator.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/NoteLines.h>

namespace omega::volcakeys
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int sequence = 0;
    MotionSequencer::Settings steps;
    int voicing = poly, footage = plainFootage, lfoWave = lfoTriangle;
    bool lfoStartsWithNote = false, stepTrigger = false, delayFollowsTempo = false, metronome = false;
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// Three oscillators, a chord's three notes or all on one, through one filter and one envelope, an LFO and an echo, with the
// family's sequencer of up to three notes a step. No JUCE here: the processor feeds it settings and MIDI and calls tick()
// once per sample at twice the host rate.
class VolcaKeysEngine
{
public:
    VolcaKeysEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;

    PatchBay& patchBay() noexcept { return bay; }
    MotionSequencer& motionSequencer() noexcept { return sequence; }
    DrumSequencer& sequencer() noexcept { return sequence.patterns(); }
    StepNotes& notes() noexcept { return stepNotes; }

    void noteOn (int note, int velocity) noexcept { lines.press (*this, 0, note, velocity); }
    void noteOff (int note) noexcept { lines.release (*this, note); }
    void allNotesOff() noexcept;
    void setBend (float semitones) noexcept { bend = semitones; }

    float tick() noexcept;
    int noteSounding (int oscillator) const noexcept { return voices[(size_t) oscillator].gate ? voices[(size_t) oscillator].note : -1; }

private:
    struct Voice
    {
        Oscillator oscillator;
        Drift drift;
        SwitchFade heard;
        int note = 45;
        double glide = 45.0;     // on its way to that note
        bool gate = false;       // its key is down
        bool open = false;       // it is heard: after its key as well, unless others are still held
        int closeIn = 0;         // samples until that is looked at, so that a chord let go all at once rings on whole
        std::uint32_t age = 0;
    };

    friend class NoteLines<1>;
    void begin (int line, const StepNotePlayer::Event&, bool byHand) noexcept;
    void end (int line, int note) noexcept;
    void play (Voice&, int note) noexcept;
    bool anyGate() const noexcept;
    void readControls() noexcept;
    float echo (float in) noexcept;
    float click() noexcept;
    float knob (int which) const noexcept { return moved[(size_t) which].getCurrent(); }

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, 1, numMotionKnobs, (1u << numMotionKnobs) - 1u };
    StepNotes stepNotes { numSequences, 1, numOscillators };
    NoteLines<1> lines { sequence, stepNotes };
    SmoothedKnobs<numKnobs> knobs;
    std::array<Smoother, numMotionKnobs> moved; // the knobs as the sequence has them, without its steps' edges
    std::array<Voice, numOscillators> voices;
    HeldKeys held; // while all the oscillators play one note, the last
    std::uint32_t age = 0;
    AdsrEnvelope envelope;
    DiodeRingFilter filter;
    DcBlocker beforeFilter, coupling;
    CornerRounder lfoCorner;
    SwitchFade ring, echoes;
    StereoDelay delay;
    double lfoPhase = 0.0, lfoIncrement = 0.0, sampleRate = 96000.0;
    float bend = 0.0f, lfoNow = 0.0f, bentBy = 0.0f; // bentBy: by the envelope, in octaves
    double clickPhase = 0.0, clickHertz = 1000.0;
    float clickLevel = 0.0f, clickRise = 0.0f, clickFall = 0.99f;
    int untilControl = 0;
};
} // namespace omega::volcakeys
