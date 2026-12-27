#pragma once

#include <Audio/BassLineParams.h>
#include <Audio/CornerRounder.h>
#include <Audio/DcBlocker.h>
#include <Audio/DiodeLadder.h>
#include <Audio/Drift.h>
#include <Audio/PedalDistortion.h>
#include <Audio/Saturation.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Audio/SyncOscillator.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/BassLineSequencer.h>
#include <Sequencer/HeldKeys.h>
#include <Sequencer/StepClock.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::bassline
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, numChoices> choices {}; // waveform: a Wave
    bool hasHost = true;                    // the song is there to follow
};

enum Input { inFilter, inFilterFm, inFilterCv, inAccent, inSlide, inGate, inCv, inSync, numInputs };
enum Output { outAccent, outGate, outCv, outFilter, outPhones, numOutputs };

// The voice and the sequencer of the two bass line machines. One oscillator, a diode ladder, two envelopes and the circuit
// that makes the sound: an accented note shortens the filter's envelope, sends it to the loudness as well, and charges a
// capacitor that opens the filter further with every accent that follows soon enough. A slid note keeps the gate open and
// its pitch charges through a resistor. Volts and seconds from the published figures of the original's circuit; no JUCE.
class BassLineEngine
{
public:
    explicit BassLineEngine (Model m) : model (m), bay (makePatchBay (m))
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].spec.defaultValue;
        for (size_t i = 0; i < settings.choices.size(); ++i)
            settings.choices[i] = choiceSpecs[i].initially;
    }

    // Both have the same sockets inside; the plain one's panel shows five of them.
    static PatchBay makePatchBay (Model m)
    {
        using K = JackKind;
        if (m == plain)
            return PatchBay ({ { "cv", "CV OUT", K::cv }, { "gate", "GATE OUT", K::gate }, { "phones", "PHONES", K::audio } },
                             { { "filterIn", "FILTER IN", K::audio }, { "sync", "SYNC IN", K::gate } });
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
        vco.prepare (sampleRate);
        sub.prepare (sampleRate);
        drift.prepare (sampleRate, 0x303u);
        drift.setDepthCents (3.0);
        ladder.prepare (sampleRate);
        coupling.prepare (sampleRate);
        beforeAmp.prepare (sampleRate);
        afterDirt.prepare (sampleRate);
        dirt.prepare (sampleRate);
        loudness.prepare (sampleRate);
        for (auto* s : { &sawOn, &squareOn, &subFade, &dirtOn, &muffled, &moreMuffled })
            s->prepare (sampleRate);
        bay.clear();
        pitchVolts = target = 0.0f;
        amp = mainEnv = mainRaw = sweep = lastOut = accentLoud = muffleLow = 0.0f;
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
        clock.setSource (choice (clockSource), choice (clockRate), s.hasHost);
        player.setPanel ({ choice (mode), choice (group), choice (pattern), choice (patternLast) });
    }

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midi().midiClockPulse(); }
    void midiStart() noexcept { clock.midi().midiStart(); player.toFirst(); }
    void midiContinue() noexcept { clock.midi().midiContinue(); }
    void midiStop() noexcept { clock.midi().midiStop(); }
    bool isMidiClockActive() const noexcept { return clock.midi().isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    bool isSwitchedOn() const noexcept { return switchedOn; }
    void pressStart() noexcept { setRunning (! switchedOn, transportPlays); }
    void setRunning (bool on, bool transport) noexcept
    {
        const bool started = transport && ! transportPlays, was = switchedOn && transportPlays;
        switchedOn = on;
        transportPlays = transport;
        if (! (switchedOn && transportPlays) || was)
            return;
        clock.relock(); // following the song, it joins on the song's step
        joining = true;
        if (started && ! clock.followsSong())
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
        going = switchedOn && transportPlays && ! clock.midi().isMidiStopped();
        if (going != was)
        {
            player.setMoving (going);
            keys.clear();
            if (! going)
                step = {};
        }
        if (going && ! was && ! std::exchange (joining, false) && clock.followsSong())
            clock.relock();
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

        // ---- Pitch: volts through a resistor into a capacitor while a slide lasts
        bend += slowShare * (bendTarget - bend);
        const bool slides = sliding || (cabled (inSlide) && volts (inSlide) > threshold);
        const float wanted = cabled (inCv) ? volts (inCv) : target;
        const double slideSeconds = 0.022 * std::pow (6.0, (double) k[slideTime]); // the capacitor's own time; the ear hears about three of them
        pitchVolts += (slides ? share (slideSeconds) : 1.0f) * (wanted - pitchVolts);
        const double hertz = std::min (lowHertz * std::exp2 ((double) (pitchVolts + k[tune] / 12.0f + bend * bendOctaves + drift.next())), 0.45 * sampleRate);
        sub.next (hertz * 0.5, 0.5); // begun together, so always in step
        vco.next (hertz, squareWidth);

        // ---- The envelopes
        const bool accentDecays = nowAccented;
        const double filterSeconds = model == plain ? (accentDecays ? shortest : shortest * std::pow (10.0, (double) k[decay]))
                                                    : 0.03 * std::pow (100.0, (double) (accentDecays ? k[decayAccent] : k[decayNormal]));
        mainRaw *= 1.0f - share (filterSeconds);
        mainEnv += share (0.0015) * (mainRaw - mainEnv);
        const double ampSeconds = model == plain ? 1.23 : 0.016 * std::pow (190.0, (double) k[decay]);
        const double attackSeconds = nowAccented ? 0.0005 : 0.0008 * std::pow (40.0, (double) k[softAttack]);
        if (gate && attacking)
        {
            amp += share (attackSeconds) * (1.05f - amp);
            attacking = amp < 0.999f;
        }
        else
            amp *= 1.0f - share (gate ? ampSeconds : 0.0025);

        // ---- The accent: the filter's envelope again, to the loudness and into the capacitor of the sweep
        const float given = nowAccented && gate ? mainEnv * k[accent] : 0.0f;
        const int sweeps = choice (accentSweep);
        const double sweepScale = choice (sweepSpeed) == 0 ? 2.2 : choice (sweepSpeed) == 2 ? 0.45 : 1.0;
        const double sweepSeconds = sweepScale * (given > sweep ? 0.040 + 0.055 * (double) k[resonance] : 0.110);
        sweep += share (sweepSeconds) * (given - sweep);
        accentLoud += share (0.0008) * (given - accentLoud);

        // ---- The filter
        const float knob = k[cutoff], depth = k[envelope];
        const float reach = (1.0f - knob) * (3.774f * depth + 0.737f) + knob * (4.195f * depth + 0.864f), below = 0.048f * knob + 0.294f;
        const float widened = sweeps == 0 ? 0.0f : 2.6f * sweep;
        const float fm = k[filterFm] * k[filterFm] * 9.0f * lastOut + (cabled (inFilterFm) ? 0.5f * std::clamp (volts (inFilterFm), -6.0f, 6.0f) : 0.0f);
        const float octaves = reach * (mainEnv - below) + widened + fm + k[tracking] * (pitchVolts - 1.0f) + std::clamp (volts (inFilterCv), -12.0f, 12.0f);
        const double cutoffHz = std::clamp (314.0 * std::pow (7.63, (double) knob) * std::exp2 ((double) octaves), 16.0, 0.42 * sampleRate);

        const float sawNow = sawOn.next (choice (waveform) == waveSaw), squareNow = squareOn.next (choice (waveform) == waveSquare);
        constexpr float subLevels[] = { 0.35f, 0.65f, 1.0f };
        subGain += slowShare * (subLevels[(size_t) choice (subLevel)] - subGain);
        const float wave = sawNow * -vco.getSaw() + squareNow * 0.8f * vco.getPulse() + subFade.next (choice (subOn) == 1) * subGain * sub.getPulse();
        const float driven = coupling.process (wave) * 0.34f * std::exp2 (4.5f * k[overdrive]) + 0.34f * std::clamp (volts (inFilter) / 5.0f, -2.4f, 2.4f);
        // RESONANCE stops short of whistling; the high sweep position, and an accent through the sweep, take it over the edge.
        const float ring = 0.98f * std::pow (k[resonance], 0.4f) + (sweeps == 1 ? 0.14f * k[resonance] : 0.0f);
        const float filtered = ladder.process (driven, cutoffHz, (double) ring) * (1.0f + 1.1f * k[resonance]);

        // ---- The amplifier, and what comes after it
        const float level0 = loudness.process (amp * (0.62f + 0.95f * accentLoud));
        float sound = beforeAmp.process (filtered) * level0 * 1.9f;
        sound = muffle (sound);
        lastOut = std::clamp (sound, -1.0f, 1.0f);

        const float dirty = dirtOn.next (model == plain && choice (distortionOn) == 1);
        const float toneHertz = 500.0f * std::exp2 (4.2f * k[tone]), pedal = afterDirt.process (dirt.process (sound, 0.15f + 0.85f * k[distortion], toneHertz)) * 1.4f * k[level] * k[level];
        sound += dirty * (pedal - sound);

        clickPhase += clickHertz / sampleRate;
        clickLevel *= 1.0f - share (0.012);
        sound += clickLevel * (float) std::sin (6.283185307179586 * clickPhase);

        const float out = softClip (1.8f * sound * k[volume] * k[volume]);
        write (outAccent, nowAccented && gate ? 5.0f : 0.0f);
        write (outGate, gate ? 5.0f : 0.0f);
        write (outCv, pitchVolts);
        write (outFilter, 5.0f * filtered);
        write (outPhones, 5.0f * out);
        return out;
    }

    // For the panel and the tests.
    bool gateIsOn() const noexcept { return gate; }
    bool isRunning() const noexcept { return going; }
    float filterEnvelope() const noexcept { return mainEnv; }
    bool isAccented() const noexcept { return accented; }
    double hertzNow() const noexcept { return lowHertz * std::exp2 ((double) pitchVolts); }

private:
    static constexpr int lowC = 36;                  // the keyboard's low C, untransposed
    static constexpr double lowHertz = 65.40639133, shortest = 0.2, squareWidth = 0.47;
    static constexpr float bendOctaves = 2.0f / 12.0f, threshold = 1.5f;

    int choice (Choice c) const noexcept { return settings.choices[(size_t) c]; }
    float share (double seconds) const noexcept { return (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); }

    // The sockets this model has; the others carry nothing.
    static constexpr int inputOf[numModels][numInputs] = { { 0, -1, -1, -1, -1, -1, -1, 1 }, { 0, 1, 2, 3, 4, 5, 6, 7 } };
    static constexpr int outputOf[numModels][numOutputs] = { { -1, 1, 0, -1, 2 }, { 0, 1, 2, 3, 4 } };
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
        attacking = true;
        mainRaw = 1.0f;
    }

    // Two soft ceilings, the second duller still.
    float muffle (float in) noexcept
    {
        const float one = muffled.next (choice (muffler) >= 1), two = moreMuffled.next (choice (muffler) == 2);
        const float squashed = 0.62f * std::tanh (1.9f * in), corner = share (1.0 / (6.2831853 * (double) (5200.0f - 3000.0f * two)));
        muffleLow += corner * (squashed - muffleLow);
        return in + one * (muffleLow - in);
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

    SyncOscillator vco, sub;
    Drift drift;
    DiodeLadder ladder;
    DcBlocker coupling, beforeAmp, afterDirt;
    PedalDistortion dirt;
    CornerRounder loudness;
    SwitchFade sawOn, squareOn, subFade, dirtOn, muffled, moreMuffled;

    bool switchedOn = false, transportPlays = true, joining = false, going = false, gate = false, outsideWas = false, accented = false, sliding = false, attacking = false;
    int heardFor = 0;
    float target = 0.0f, pitchVolts = 0.0f, bend = 0.0f, bendTarget = 0.0f, slowShare = 0.01f;
    float amp = 0.0f, mainRaw = 0.0f, mainEnv = 0.0f, sweep = 0.0f, accentLoud = 0.0f, lastOut = 0.0f, muffleLow = 0.0f, subGain = 0.65f;
    float clickLevel = 0.0f;
    double clickPhase = 0.0, clickHertz = 1320.0;
};
} // namespace omega::bassline
