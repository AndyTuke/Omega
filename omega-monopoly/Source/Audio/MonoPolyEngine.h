#pragma once

#include "Audio/MonoPolyParams.h"
#include "Sequencer/KeyAssigner.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/Drift.h>
#include <Audio/Noise.h>
#include <Audio/RingingLadder.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Audio/SyncOscillator.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::monopoly
{
// The sockets, which the original has at its back. 0 V is the low C, MIDI note 36, as in the 1601 and the Pro-1.
enum Input { inCv, inTrig, inVco, inVcf, inArpeggio, numInputs };
enum Output { outCv, outTrig, outAudio, numOutputs };

// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, numChoices> choices {};
    bool hostSync = true;
    int hostPulsesPerQuarter = 4;
};

// A synthesizer wired as the original: four oscillators, each with its own wave, octave and level, shared out among the keys
// in four ways, into one low-pass filter and one amplifier with an envelope each. EFFECTS makes some oscillators the slaves
// of others: started over by them, bent by them, or both. An arpeggiator steps with the second modulation generator, or with
// the song; in POLY each of its notes takes the next oscillator, so four different sounds go round.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class MonoPolyEngine
{
public:
    MonoPolyEngine();

    static PatchBay makePatchBay();
    PatchBay& patchBay() noexcept { return bay; }

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);

    void noteOn (int midiNote, int velocity) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void setPitchBend (float to) noexcept { bendTarget = to; } // -1 to +1
    void setModWheel (float to) noexcept { midiWheel = to; }   // 0 to 1
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { songPlays = playing; clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); }
    void midiContinue() noexcept { clock.midiContinue(); }
    void midiStop() noexcept { clock.midiStop(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    float tick() noexcept;

    const Chord& chord() const noexcept { return assigner.getChord(); }
    void setChord (const Chord& c) noexcept { assigner.setChord (c); }

    // For the panel and the tests.
    bool vcoIsOn (int vco) const noexcept { return gateNow && (outsideOn || assigner.isOn (vco)); }
    int noteOf (int vco) const noexcept { return assigner.noteOf (vco); }
    double hertzOf (int vco) const noexcept { return hertz[(size_t) vco]; }
    bool gateIsOn() const noexcept { return gateNow; }
    bool mg1IsHigh() const noexcept { return mg1Phase < 0.5; }
    bool mg2IsHigh() const noexcept { return mg2Phase < 0.5; }

private:
    int choice (Choice c) const noexcept { return settings.choices[(size_t) c]; }
    bool arpeggiates() const noexcept { return choice (arpMode) != arpOff; }
    void setUpAssigner() noexcept;
    void startNote (int note) noexcept;
    void stepArpeggio() noexcept;
    void dropLetGo() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;
    bool firstSettings = true;

    std::array<SyncOscillator, numVcos> vcos;
    std::array<Drift, numVcos> drifts;
    std::array<std::array<SwitchFade, 3>, numVcos> shapes; // triangle, saw, pulse
    std::array<SwitchFade, numVcos> pwms, sounding;
    std::array<SwitchFade, 4> mg1Shapes;
    std::array<SwitchFade, 3> pwmSources;
    std::array<std::array<SwitchFade, numWheelPlaces>, 2> wheelPlaces; // the bend wheel's, the MG1 wheel's
    SwitchFade effectsOn, freqModFromEnv, crossOn, singlePair;
    WhiteNoise noise;
    RingingLadder filter;
    DcBlocker beforeAmp;
    AdsrEnvelope filterEnv, ampEnv;
    TransportClock clock;
    EdgeDetector clockEdge;

    KeyAssigner assigner;
    HeldKeys fingers, arpKeys; // what is really down; what the arpeggiator goes through
    int arpAt = -1;            // which of its notes
    bool arpUpwards = true, stepGate = false, gateNow = false, triggerNow = false, songPlays = false;

    // A cable in TRIG IN sounds all four until a key takes them back; TRIG OUT drops for a moment when a held gate starts again.
    EdgeDetector outsideEdge;
    bool outsideOn = false, trigWasHigh = false;
    int trigGap = 0;

    double mg1Phase = 0.0, mg2Phase = 0.0;
    float mg1Smoothed = 0.0f, mgShare = 0.1f, slowShare = 0.01f, midiWheel = 0.0f, wheel = 0.0f, bendTarget = 0.0f, bend = 0.0f;
    float outputGain = 1.0f, glideShare = 1.0f, trackedPitch = 0.0f, trackedTarget = 0.0f, octaveShift = 0.0f;
    std::array<float, numVcos> pitch {};
    std::array<double, numVcos> hertz {};
    int controlCounter = 0;
};
} // namespace omega::monopoly
