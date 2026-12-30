#pragma once

#include "Audio/GrindParams.h"
#include "Sequencer/GrindSequencer.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/LadderFilter.h>
#include <Audio/Noise.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/Arpeggiator.h>
#include <Sequencer/AssignableOutput.h>
#include <Sequencer/HeldKeys.h>
#include <Sequencer/NoteSequencer.h>
#include <Sequencer/Random.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::grind
{
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, numChoices> choices {};
    int pattern = 0;       // 0 to 63
    bool shift = false;
    bool holdKey = false;  // HOLD: repeat the current step
    std::uint32_t keys = 0; // the panel's keys that are down, a bit each
    bool hostSync = true;
    int hostPulsesPerQuarter = 4;
};

enum Input
{
    inTimbre, inHarmonics, inFm, inMorph, inFilter, inCutoff, inResonance, inMix1, inMix2, inMixControl,
    inModel, inVOct, inLevel, inTrig, inTempo, inPlay, inReset, inHold, inEnvGate, inVca, inLfoRate, numInputs
};
enum Output
{
    outMix, outLfoTri, outOsc1, outOsc2, outEnv, outVca, outPhones,
    outLfoSquare, outNoise, outAssign, outKb, outGate, outFilter, numOutputs
};

// A semi-modular mono synth: a digital oscillator with many sounds, a ladder filter, an envelope, an LFO, an amplifier that can
// be a low-pass gate, a 32-step sequencer with an arpeggiator, and a patch bay over every connection. No JUCE here: the
// processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate. Patch bay signals are volts;
// 0 V on the pitch sockets is MIDI note 36.
class GrindEngine
{
public:
    GrindEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }
    const PatchBay& patchBay() const noexcept { return bay; }

    void press (PanelButton);
    void noteOn (int midiNote, int velocity) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void setMidiControl (MidiValue which, float value) noexcept { midiValues[(size_t) which] = value; }
    void setHostTransport (double ppq, double bpm, bool hostPlaying) noexcept { clock.setHostTransport (ppq, bpm, hostPlaying); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); start(); resetSequence(); }
    void midiContinue() noexcept { clock.midiContinue(); start(); }
    void midiStop() noexcept { clock.midiStop(); running = false; }

    float tick() noexcept;

    // The patterns, saved with the project. editCounter() changes whenever they do.
    const NotePatternMemory& memory() const noexcept { return patterns; }
    void setMemory (const NotePatternMemory&) noexcept;
    unsigned editCounter() const noexcept { return edits; }

    bool isRunning() const noexcept { return running && transportPlays; }
    bool isSwitchedOn() const noexcept { return running; }
    void setRunning (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    // For the panel's lights and the tests.
    const SequencerPanel& panel() const noexcept { return sequencerPanel; }
    int playStep() const noexcept { return head.place(); }
    int modelPlaying() const noexcept { return modelNow; }
    bool lfoIsHigh() const noexcept { return lfoPhase < 0.5; }

private:
    int choice (Choice c) const noexcept { return settings.choices[(size_t) c]; }
    const NotePattern& pattern() const noexcept { return patterns.pattern(); }
    void start() noexcept;
    void resetSequence() noexcept;
    bool arpeggiates() const noexcept { return choice (arpMode) != arpOff && arpKeys.size() > 0; }
    void clockPulse() noexcept;
    void beginStep() noexcept;
    void beginArpeggio() noexcept;
    void playNote (int note, bool glided) noexcept;
    bool tempoPulse (float volts) noexcept;
    int pickModel() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;

    NotePatternMemory patterns;
    SequencerPanel sequencerPanel { patterns };
    unsigned edits = 0;

    MacroOscillator oscillator;
    WhiteNoise noise;
    LadderFilter filter;
    DcBlocker vcaInput;
    AdsrEnvelope envelope;
    SwitchFade highPass, squareLfo, filterFromEnvelope, filterUpwards, gateMode, alwaysOn;
    TransportClock clock;
    EdgeDetector clockEdge, tempoEdge, playEdge, resetEdge, trigEdge;
    Random random { 0xC0FFEEu };

    // The sequencer, and the arpeggiator, which steps to the same clock over a pattern of its own.
    NoteSequencer head, arpHead;
    NotePattern arpPattern;
    Arpeggiator arpeggiator;
    HeldKeys keys, arpKeys;
    bool running = true, transportPlays = true, liveGate = false;
    int transposed = 0, tempoCount = 0, sinceTempo = 0, secondPulseIn = -1;
    std::uint32_t keysWere = 0;
    std::array<int, numKeys> keyNotes {}; // what each panel key started, so that a change of octave does not lose it
    float randomVolts = 0.0f;

    float pitch = 0.0f, pitchTarget = 0.0f, glideShare = 1.0f;
    float rangeRoot = 36.0f, accent = 0.0f, accentRise = 0.01f, accentFall = 0.001f, vactrolFall = 0.001f, bend = 0.0f, slowShare = 0.01f;
    float vactrol = 0.0f, vactrolRise = 0.003f, gateOpens = 0.1f, gateLow1 = 0.0f, gateLow2 = 0.0f;
    bool glides = false, gateWas = false;
    int modelNow = 0, controlCounter = 0;
    double lfoPhase = 0.0;
    MidiValues midiValues {};
};
} // namespace omega::grind
