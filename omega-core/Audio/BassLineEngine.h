#pragma once

#include <Audio/BassLineCircuit.h>
#include <Audio/BassLineParams.h>
#include <Audio/BassLineVoice.h>
#include <Audio/Saturation.h>
#include <Audio/SmoothedKnobs.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/BassLineSequencer.h>
#include <Sequencer/HeldKeys.h>
#include <Sequencer/StepClock.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace omega::bassline
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, numChoices> choices {}; // waveform: a Wave
    bool hasHost = true;                    // the song is there to follow
};

enum Input { inFilter, inFilterFm, inFilterCv, inAccent, inSlide, inGate, inCv, inSync, inMix, numInputs };
enum Output { outAccent, outGate, outCv, outFilter, outPhones, outMain, numOutputs };

// The voice and the sequencer of the three bass line machines. One oscillator, a diode ladder, two envelopes and the circuit
// that makes the sound: an accented note shortens the filter's envelope, sends it to the loudness as well, and charges a
// capacitor that opens the filter further with every accent that follows soon enough. A slid note keeps the gate open and
// its pitch charges through a resistor. Volts and seconds from the published figures of the original's circuit; no JUCE.
class BassLineEngine
{
public:
    explicit BassLineEngine (Model m) : model (m), bay (makePatchBay (m)), voice (m)
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].spec.defaultValue;
        for (size_t i = 0; i < settings.choices.size(); ++i)
            settings.choices[i] = choiceSpecs[i].initially;
    }

    // The two later ones have the same sockets inside; the plain one's panel shows five of them. The original's are at its back.
    static PatchBay makePatchBay (Model m)
    {
        using K = JackKind;
        if (m == plain)
            return PatchBay ({ { "cv", "CV OUT", K::cv }, { "gate", "GATE OUT", K::gate }, { "phones", "PHONES", K::audio } },
                             { { "filterIn", "FILTER IN", K::audio }, { "sync", "SYNC IN", K::gate } });
        if (m == original)
            return PatchBay ({ { "cv", "CV", K::cv }, { "gate", "GATE", K::gate }, { "phones", "HEADPHONE", K::audio }, { "output", "OUTPUT", K::audio } },
                             { { "mixIn", "MIX IN", K::audio }, { "sync", "SYNC IN", K::gate } });
        return PatchBay ({ { "accentOut", "ACCENT OUT", K::gate }, { "gate", "GATE OUT", K::gate }, { "cv", "CV OUT", K::cv }, { "filterOut", "FILTER OUT", K::audio }, { "phones", "PHONES", K::audio } },
                         { { "filterIn", "FILTER IN", K::audio }, { "filterFm", "FILTER FM IN", K::audio }, { "filterCv", "FILTER CV IN", K::cv }, { "accentIn", "ACCENT IN", K::gate },
                           { "slideIn", "SLIDE IN", K::gate }, { "gateIn", "GATE IN", K::gate }, { "cvIn", "CV IN", K::cv }, { "sync", "SYNC IN", K::gate } });
    }

    PatchBay& patchBay() noexcept { return bay; }
    BassLineSequencer& sequencer() noexcept { return player; }
    const BassLineSequencer& sequencer() const noexcept { return player; }

    void prepare (double engineSampleRate)
    {
        sampleRate = engineSampleRate;
        smoothedKnobs.prepare (sampleRate, settings.knobs);
        clock.prepare (sampleRate);
        voice.prepare (sampleRate);
        circuit.prepare (sampleRate);
        bay.clear();
        target = 0.0f;
        heard = {};
        struck = false;
        clickLevel = 0.0f;
        heardFor = 0;
        gate = going = false;
        slowShare = share (0.005);
        keys.clear();
        player.toFirst();
    }

    void setSettings (const Settings& s)
    {
        settings = s;
        smoothedKnobs.setTargets (settings.knobs);
        // The original has no switch for it: a cable in SYNC IN is what it follows, 24 pulses to a beat.
        const bool synced = model == original && cabled (inSync);
        clock.setSource (synced ? (int) StepClock::fromTrigger : choice (clockSource), choice (clockRate), s.hasHost);
        player.setPanel ({ choice (mode), choice (group), choice (pattern), choice (patternLast) });
    }

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midi().midiClockPulse(); }
    void midiStart() noexcept { clock.midi().midiStart(); player.toFirst(); }
    void midiContinue() noexcept { clock.midi().midiContinue(); }
    void midiStop() noexcept { clock.midi().midiStop(); }
    bool isMidiClockActive() const noexcept { return clock.midi().isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    bool isSwitchedOn() const noexcept { return clock.isSwitchedOn(); }
    void pressStart() noexcept { setRunning (! clock.isSwitchedOn(), clock.mayPlay()); }
    void setRunning (bool on, bool transport) noexcept
    {
        if (clock.setRunning (on, transport))
            player.toFirst();
    }

    void press (int key) noexcept { key == keyStart ? pressStart() : player.press (key, clock.phase()); }
    void release (int key) noexcept { player.release (key); }

    // A keyboard plays the sound while the pattern stands still, a hard note accented and joined notes slid; while it runs,
    // a key moves the pattern, the C below middle C back to where it was.
    void noteOn (int midiNote, int velocity) noexcept
    {
        midiNote = std::clamp (midiNote, 0, 127);
        if (going)
        {
            player.transposeTo (midiNote - 48);
            return;
        }
        const bool joined = keys.size() > 0;
        keys.press (midiNote);
        startNote (midiNote - lowC, joined, velocity >= 100);
    }
    void noteOff (int midiNote) noexcept
    {
        const int before = keys.last();
        keys.release (std::clamp (midiNote, 0, 127));
        if (! going && keys.size() > 0 && keys.last() != before)
            startNote (keys.last() - lowC, true, accented);
    }
    void allNotesOff() noexcept { keys.clear(); }
    void setPitchBend (float to) noexcept { bendTarget = to; } // -1 to +1

    float tick() noexcept
    {
        const auto& k = smoothedKnobs.next();

        // ---- The clock and the pattern
        const bool was = going;
        going = clock.run();
        if (going != was)
        {
            player.setMoving (going);
            keys.clear();
            if (! going)
                step = {};
        }
        clock.setTriplets (player.hasTriplets());
        const bool begins = clock.next (volts (inSync), (double) k[tempo] / 60.0 * clock.stepsPerBeat(), going);
        std::int64_t lastPulse = 0;
        if (clock.takePlace (lastPulse))
            player.placeAt (lastPulse);
        if (begins && going)
        {
            step = player.advance();
            if (step.starts || step.slides)
                startNote (step.semitones, step.slides, step.accented);
            if (step.click > 0)
            {
                clickLevel = step.click == 2 ? 0.35f : 0.2f;
                clickPhase = 0.0;
                clickHertz = step.click == 2 ? 1760.0 : 1320.0;
            }
        }
        if (Note n; player.takeHeard (n) && ! going) // writing: a short note, to hear what was entered
        {
            startNote (n.semitones(), false, n.accent != 0);
            heardFor = (int) (0.2 * sampleRate);
        }

        // ---- The gate: half a step, or up to the next one if it is tied or slid
        const bool played = going ? step.sounds && (step.holds || clock.phase() < 0.5) : keys.size() > 0 || heardFor > 0;
        heardFor = std::max (0, heardFor - 1);
        const bool outside = cabled (inGate) && volts (inGate) > threshold;
        if (outside && ! outsideWas)
            strike (cabled (inAccent) && volts (inAccent) > threshold);
        outsideWas = outside;
        gate = played || outside;
        const bool nowAccented = accented || choice (accentAll) == 1 || (cabled (inAccent) && volts (inAccent) > threshold);

        // ---- The voice
        bend += slowShare * (bendTarget - bend);
        const Drive drive { k, settings.choices, gate, std::exchange (struck, false), nowAccented, sliding || (cabled (inSlide) && volts (inSlide) > threshold),
                            cabled (inCv) ? volts (inCv) : target, bend * bendOctaves, volts (inFilter), cabled (inFilterFm) ? volts (inFilterFm) : 0.0f, volts (inFilterCv) };
        heard = model == original ? circuit.tick (drive) : voice.tick (drive);
        float sound = heard.sound;

        clickPhase += clickHertz / sampleRate;
        clickLevel *= 1.0f - share (0.012);
        sound += clickLevel * (float) std::sin (6.283185307179586 * clickPhase);

        const float out = softClip (5.4f * sound * k[volume] * k[volume] + (cabled (inMix) ? volts (inMix) / 5.0f : 0.0f));
        write (outAccent, nowAccented && gate ? 5.0f : 0.0f);
        write (outGate, gate ? 5.0f : 0.0f);
        write (outCv, heard.pitchVolts);
        write (outFilter, 5.0f * heard.filtered);
        write (outPhones, 5.0f * out);
        write (outMain, 5.0f * out);
        return out;
    }

    // For the panel and the tests.
    bool gateIsOn() const noexcept { return gate; }
    bool isRunning() const noexcept { return going; }
    float filterEnvelope() const noexcept { return heard.envelope; }
    bool isAccented() const noexcept { return accented; }
    double hertzNow() const noexcept { return lowHertz * std::exp2 ((double) heard.pitchVolts); }

private:
    static constexpr int lowC = 36;                  // the keyboard's low C, untransposed
    static constexpr double lowHertz = 65.40639133;
    static constexpr float bendOctaves = 2.0f / 12.0f, threshold = 1.5f;

    int choice (Choice c) const noexcept { return settings.choices[(size_t) c]; }
    float share (double seconds) const noexcept { return (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); }

    // The sockets this model has; the others carry nothing.
    static constexpr int inputOf[numModels][numInputs] = { { 0, -1, -1, -1, -1, -1, -1, 1, -1 }, { 0, 1, 2, 3, 4, 5, 6, 7, -1 }, { -1, -1, -1, -1, -1, -1, -1, 1, 0 } };
    static constexpr int outputOf[numModels][numOutputs] = { { -1, 1, 0, -1, 2, -1 }, { 0, 1, 2, 3, 4, -1 }, { -1, 1, 0, -1, 2, 3 } };
    bool cabled (Input i) const noexcept { return inputOf[model][i] >= 0 && bay.isCabled (inputOf[model][i]); }
    float volts (Input i) const noexcept { return inputOf[model][i] >= 0 ? bay.read (inputOf[model][i]) : 0.0f; }
    void write (Output o, float v) noexcept { if (outputOf[model][o] >= 0) bay.write (outputOf[model][o], v); }

    void startNote (int semitones, bool slid, bool withAccent) noexcept
    {
        target = (float) semitones / 12.0f;
        sliding = slid;
        accented = withAccent;
        if (! slid)
            strike (withAccent);
    }
    void strike (bool withAccent) noexcept
    {
        accented = withAccent;
        struck = true;
    }

    Model model;
    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;
    BassLineSequencer player;
    BassLineSequencer::Step step;
    StepClock clock;
    HeldKeys keys;

    BassLineVoice voice; // the later machines'
    BassLineCircuit circuit; // the original's
    Heard heard;

    bool going = false, gate = false, outsideWas = false, accented = false, sliding = false, struck = false;
    int heardFor = 0;
    float target = 0.0f, bend = 0.0f, bendTarget = 0.0f, slowShare = 0.01f;
    float clickLevel = 0.0f;
    double clickPhase = 0.0, clickHertz = 1320.0;
};
} // namespace omega::bassline
