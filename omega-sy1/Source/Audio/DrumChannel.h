#pragma once

#include "Audio/Sy1Params.h"

#include <Audio/ControlMaps.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/Saturation.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/StruckCapacitor.h>
#include <Audio/SwitchFade.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace omega::sy1
{
// One half of the instrument: two triangle oscillators and noise, wired six ways, through a low-pass filter (WIDTH) and an
// amplifier that a hit opens. A second capacitor, drained at SWEEP SPEED, bends the pitch; an LFO and a sample and hold
// that runs at the LFO's rate bend it too. The figures marked "measured" are from recordings of the original.
class DrumChannel
{
public:
    // What the panel asks of it this sample.
    struct Controls
    {
        int mode = modeSingle, sweep = sweepOff, lfo = lfoOff;
        bool sampleHold = false;
        float hertz = 100, octaves = 0, width = 10000, sweepRange = 0, lfoDepth = 0;
    };

    void prepare (double newSampleRate, std::uint32_t seed) noexcept
    {
        sampleRate = newSampleRate;
        noise.setSeed (seed);
        hissGain = (float) std::sqrt (sampleRate / 96000.0); // as loud at every rate, however far the rate spreads it
        first.prepare (sampleRate);
        second.prepare (sampleRate);
        lfo.prepare (sampleRate);
        filter.prepare (sampleRate);
        filter.setResonance (0.25f);
        amplifier.prepare (sampleRate, 0.0020);
        for (auto* fade : { &lfoOnFade, &lfoTriangleFade, &holdFade })
            fade->prepare (sampleRate);
        glide = (float) (1.0 - std::exp (-1.0 / (0.0004 * sampleRate)));
        modeStep = (float) (1.0 / (0.005 * sampleRate));
        sweep = held = heldNow = 0.0f;
        modeGain = 1.0f;
        mode = -1;
        choked = false;
        sounding = false;
    }

    // DECAY: how long until it is 26 dB down, three time constants.
    void setDecaySeconds (double seconds) noexcept { amplifier.setTimeConstant ((choked ? std::min (seconds, 0.03) : seconds) / 3.0); }
    void setSweepSpeed (double travel) noexcept { sweepKeep = (float) std::exp (-1.0 / (mapExponential (travel, 1.5, 0.008) * sampleRate)); }
    void setLfoHertz (double hz) noexcept { lfo.setFrequency (hz); }

    void trigger (float velocity01) noexcept
    {
        if (velocity01 <= 0.0f)
            return;
        choked = false;
        strength = velocity01;
        amplifier.hit (velocity01);
        sweep = 1.0f;
    }

    // Ends what is sounding; the next hit plays as normal.
    void choke() noexcept
    {
        choked = true;
        setDecaySeconds (0.03);
    }

    float next (const Controls& c) noexcept
    {
        runLfo (c);
        const float charge = amplifier.next();
        sweep *= sweepKeep;
        level = std::max (0.0f, charge - threshold) / (1.0f - threshold);
        if (level <= 0.0f && ! amplifier.isRising())
        {
            if (sounding)
                filter.reset();
            sounding = false;
            mode = c.mode;       // a change of mode in silence needs no fade
            modeGain = 1.0f;
            return 0.0f;
        }
        sounding = true;

        // The mode switch rewires the oscillators, so there is nothing to cross between: dip, change, come back.
        if (mode != c.mode && (modeGain -= modeStep) <= 0.0f)
            mode = c.mode;
        else if (mode == c.mode)
            modeGain = std::min (1.0f, modeGain + modeStep);

        // The sweep's voltage goes through a diode, so it reaches the drum's own pitch and stops there (measured).
        const float bend = std::max (0.0f, (1.0f + diode) * sweep - diode);
        const float way = c.sweep == sweepDown ? 1.0f : c.sweep == sweepUp ? -1.0f : 0.0f;
        const float shared = c.octaves + wobble, panelSweep = sweepOctaves * way * c.sweepRange * bend;
        // The fourth mode: a harder hit throws the first oscillator higher, whatever the sweep's controls say.
        const float ofFirst = mode == modeHitSweep ? hitSweepOctaves * strength * bend : panelSweep;

        const double hertz2 = pitch (c.hertz, shared + panelSweep);
        const double hertz1 = mode == modeSingle ? hertz2 : pitch (c.hertz * (mode == modeFmNoise ? noiseRatio : ratio), shared + ofFirst);
        first.setFrequency (hertz1);
        const float one = first.next (Waveform::triangle);

        float sound = 0.0f;
        switch (mode)
        {
            case modeSingle:
                second.setFrequency (hertz2);
                second.next (Waveform::triangle);
                sound = one;
                break;
            case modeMix:
            case modeHitSweep:
                second.setFrequency (hertz2);
                sound = 0.68f * second.next (Waveform::triangle) + 0.38f * one;
                break;
            case modeFm:
            case modeFmNoise:
                second.setFrequency (std::max (0.0, hertz2 * (1.0 + (double) (fmDepth * one))));
                sound = mode == modeFm ? second.next (Waveform::triangle) : 0.42f * second.next (Waveform::saw) + noiseWithTone * hissGain * noise.next();
                break;
            default:
                sound = 0.8f * hissGain * noise.next();
                break;
        }

        if (c.width != cutoff)
        {
            cutoff = c.width;
            filter.setCutoff ((double) cutoff);
        }
        return filter.process (sound * modeGain).low * level;
    }

    float loudness() const noexcept { return level; }   // how far open the amplifier is, 0 to 1
    bool lfoIsHigh() const noexcept { return lfo.getPhase() < 0.5; }

private:
    static constexpr float sweepOctaves = 3.0f, hitSweepOctaves = 2.0f, diode = 0.19f; // measured: kicks start 2.7 octaves up
    static constexpr float ratio = 1.187f, noiseRatio = 1.57f, fmDepth = 1.0f;         // measured
    static constexpr float noiseWithTone = 0.5f, wobbleOctaves = 2.0f, threshold = 0.0015f;

    double pitch (float hertz, float octaves) const noexcept { return std::clamp ((double) hertz * std::exp2 ((double) octaves), 4.0, 0.2 * sampleRate); }

    // The LFO runs all the time; a hit does not start it over. DEPTH turns slowly at first, so a small vibrato is easy to set.
    void runLfo (const Controls& c) noexcept
    {
        const double before = lfo.getPhase();
        const float triangle = lfoTriangleFade.next (c.lfo != lfoSquare);
        const float wave = lfo.nextBlend (Waveform::pulse, Waveform::triangle, triangle) * lfoOnFade.next (c.lfo != lfoOff);
        if (lfo.getPhase() < before)
            held = noise.next();
        heldNow += glide * (held - heldNow);
        wobble = wobbleOctaves * c.lfoDepth * c.lfoDepth * (wave + holdFade.next (c.sampleHold) * heldNow);
    }

    double sampleRate = 96000.0;
    WhiteNoise noise;
    Oscillator first, second, lfo;
    StateVariableFilter filter;
    StruckCapacitor amplifier;
    SwitchFade lfoOnFade, lfoTriangleFade, holdFade;
    float sweep = 0.0f, sweepKeep = 0.999f, strength = 1.0f, level = 0.0f, wobble = 0.0f, held = 0.0f, heldNow = 0.0f, glide = 0.1f;
    float hissGain = 1.0f, cutoff = 0.0f, modeGain = 1.0f, modeStep = 0.01f;
    int mode = -1;
    bool choked = false, sounding = false;
};
} // namespace omega::sy1
