#pragma once

#include "Audio/Mother32Params.h"
#include "Sequencer/Mother32Sequencer.h"

#include <Audio/AdEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/LadderFilter.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/Random.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::mother32
{
// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    bool vcoPulse = false;          // VCO WAVE: saw or pulse
    bool vcoModEg = false;          // VCO MOD SOURCE: LFO or EG / external
    bool vcoModPulseWidth = false;  // VCO MOD DEST: frequency or pulse width
    bool highPass = false;          // VCF MODE
    bool vcfModEg = true;           // VCF MOD SOURCE: LFO or EG
    bool vcfModNegative = false;    // VCF MOD polarity
    bool lfoSquare = false;
    bool sustain = false;           // the EG holds at its peak while the gate does
    bool vcaOn = false;             // VCA MODE: EG or always on
    bool clockInput = false;        // the TEMPO jack takes a clock rather than a CV
    int assignMode = 0;
    bool holdButton = false;        // HOLD: repeat the current step
    bool hostSync = true;
    bool smooth = true;             // envelopes with rounded corners (CornerRounder)
    int hostPulsesPerQuarter = 4;
};

enum Input
{
    inExtAudio, inMixCv, inVcaCv, inVcfCutoff, inVcfRes, inVco1VOct, inVcoLinFm, inVcoMod, inLfoRate,
    inMix1, inMix2, inVcMixCtrl, inMult, inGate, inTempo, inRunStop, inReset, inHold, numInputs
};
enum Output
{
    outVca, outNoise, outVcf, outVcoSaw, outVcoPulse, outLfoTri, outLfoSq, outVcMix, outMult1, outMult2,
    outAssign, outEg, outKb, outGate, numOutputs
};

// A semi-modular mono synth built the way the original is wired: one oscillator (saw and pulse), a
// mixer with noise or an external input, a 24 dB ladder filter with low-pass and high-pass modes, an
// envelope, an LFO, a voltage-controlled mixer and splitter, a 32-step sequencer and a patch bay over
// every connection. No JUCE here: the processor feeds it settings and MIDI and calls tick() once per
// sample at twice the host rate. Patch bay signals are volts, as on the real jacks.
class Mother32Engine
{
public:
    Mother32Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }
    const PatchBay& patchBay() const noexcept { return bay; }

    // The panel's buttons, and keys played from MIDI.
    void press (PanelButton, bool shift);
    void noteOn (int midiNote, int velocity) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void setMidiControl (MidiValue which, float value) noexcept { midiValues[(size_t) which] = value; }
    void setHostTransport (double ppq, double bpm, bool hostPlaying) noexcept { clock.setHostTransport (ppq, bpm, hostPlaying); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); running = true; resetSequence(); }
    void midiContinue() noexcept { clock.midiContinue(); running = true; }
    void midiStop() noexcept { clock.midiStop(); running = false; }

    float tick() noexcept;

    // The patterns, saved with the project. editCounter() changes whenever they do.
    const SequencerState& sequencerState() const noexcept { return state; }
    void setSequencerState (const SequencerState&) noexcept;
    unsigned editCounter() const noexcept { return edits; }

    // For the panel's lights and the tests.
    bool isRunning() const noexcept { return running && transportPlays; }
    bool isSwitchedOn() const noexcept { return running; }
    // RUN's own state, and whether the transport lets it play now.
    void setRunning (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }
    bool lfoIsPositive() const noexcept { return lfoPositive; }
    int playStep() const noexcept { return stepIndex; }
    std::uint32_t viewWord0() const noexcept;   // step lights for the shown page, play head, edit step, modes
    std::uint32_t viewWord1() const noexcept;   // pattern, the edit step's note, gate, ratchet and flags
    const SequencerPanel& panel() const noexcept { return sequencerPanel; }

private:
    void resetSequence() noexcept;
    void onClockPulse() noexcept;
    void beginStep() noexcept;
    bool sequencerGate() noexcept;
    void setTargetPitch (int note, bool glided) noexcept;
    float assignOutput (bool clockHigh) noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs; // what tick() plays from
    double sampleRate = 96000.0;

    SequencerState state;
    SequencerPanel sequencerPanel { state };
    unsigned edits = 0;

    Oscillator sawOsc, pulseOsc;
    WhiteNoise noise;
    LadderFilter filter;
    DcBlocker vcaInput;
    SwitchFade vcoPulse, highPass, vcaOn;
    AdEnvelope eg;
    TransportClock clock;
    EdgeDetector clockEdge, runEdge, resetEdge, gateEdge;
    Random random { 0xBEEF1234u };

    // Running sequencer: the step playing, how far into it, and the period between clock pulses.
    bool running = true, transportPlays = true;
    int stepIndex = 0, pendingIndex = 0, pendingDelay = -1;
    bool armed = true;                    // after a reset the next pulse plays step 1
    double samplesIntoStep = 0.0, period = 12000.0;
    int samplesSinceClock = 0, dividerCount = 0;
    Step current;
    bool stepActive = false, wasSequencerGate = false, clockWasHigh = false;
    float randomHold = 0.0f;

    // Keyboard.
    std::array<bool, 128> keysHeld {};
    int heldCount = 0, lastKey = 60, transposeSemitones = 0;
    bool liveGate = false;

    // Pitch (volts, 1 per octave) and its glide; accent smoothing.
    float pitchVolts = 0.0f, pitchTarget = 0.0f;
    bool glideNext = false;
    float accentLevel = 0.0f;
    bool lfoPositive = false;
    double lfoPhase = 0.0;
    bool egGateWasHigh = false;
    std::array<float, numMidiValues> midiValues {};
    int controlCounter = 0;
};
} // namespace omega::mother32
