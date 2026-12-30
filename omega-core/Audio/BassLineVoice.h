#pragma once

#include <Audio/BassLineDrive.h>
#include <Audio/CornerRounder.h>
#include <Audio/DcBlocker.h>
#include <Audio/DiodeLadder.h>
#include <Audio/Drift.h>
#include <Audio/PedalDistortion.h>
#include <Audio/SwitchFade.h>
#include <Audio/SyncOscillator.h>

#include <algorithm>
#include <cmath>

namespace omega::bassline
{
// The voice of the two later bass line machines, with all their extra knobs: one oscillator and a square below it, a diode
// ladder, two envelopes and the accent's. BassLineCircuit is the original's.
class BassLineVoice
{
public:
    explicit BassLineVoice (Model m) noexcept : model (m) {}

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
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
        pitchVolts = amp = mainEnv = mainRaw = sweep = lastOut = accentLoud = muffleLow = 0.0f;
        slowShare = share (0.005);
    }

    Heard tick (const Drive& d) noexcept
    {
        const auto& k = d.knobs;

        // ---- Pitch: volts through a resistor into a capacitor while a slide lasts
        const double slideSeconds = 0.022 * std::pow (6.0, (double) k[slideTime]); // the capacitor's own time; the ear hears about three of them
        pitchVolts += (d.slides ? share (slideSeconds) : 1.0f) * (d.wantedVolts - pitchVolts);
        const double hertz = std::min (lowHertz * std::exp2 ((double) (pitchVolts + k[tune] / 12.0f + d.bend + drift.next())), 0.45 * sampleRate);
        sub.next (hertz * 0.5, 0.5); // begun together, so always in step
        vco.next (hertz, squareWidth);

        // ---- The envelopes
        if (d.struck)
        {
            attacking = true;
            mainRaw = 1.0f;
        }
        const double filterSeconds = model == plain ? (d.accented ? shortest : shortest * std::pow (10.0, (double) k[decay]))
                                                    : 0.03 * std::pow (100.0, (double) (d.accented ? k[decayAccent] : k[decayNormal]));
        mainRaw *= 1.0f - share (filterSeconds);
        mainEnv += share (0.0015) * (mainRaw - mainEnv);
        const double ampSeconds = model == plain ? 1.23 : 0.016 * std::pow (190.0, (double) k[decay]);
        const double attackSeconds = d.accented ? 0.0005 : 0.0008 * std::pow (40.0, (double) k[softAttack]);
        if (d.gate && attacking)
        {
            amp += share (attackSeconds) * (1.05f - amp);
            attacking = amp < 0.999f;
        }
        else
            amp *= 1.0f - share (d.gate ? ampSeconds : 0.0025);

        // ---- The accent: the filter's envelope again, to the loudness and into the capacitor of the sweep
        const float given = d.accented && d.gate ? mainEnv * k[accent] : 0.0f;
        const int sweeps = choice (d, accentSweep);
        const double sweepScale = choice (d, sweepSpeed) == 0 ? 2.2 : choice (d, sweepSpeed) == 2 ? 0.45 : 1.0;
        const double sweepSeconds = sweepScale * (given > sweep ? 0.040 + 0.055 * (double) k[resonance] : 0.110);
        sweep += share (sweepSeconds) * (given - sweep);
        accentLoud += share (0.0008) * (given - accentLoud);

        // ---- The filter
        const float knob = k[cutoff], depth = k[envelope];
        const float reach = (1.0f - knob) * (3.774f * depth + 0.737f) + knob * (4.195f * depth + 0.864f), below = 0.048f * knob + 0.294f;
        const float widened = sweeps == 0 ? 0.0f : 2.6f * sweep;
        const float fm = k[filterFm] * k[filterFm] * 9.0f * lastOut + 0.5f * std::clamp (d.filterFm, -6.0f, 6.0f);
        const float octaves = reach * (mainEnv - below) + widened + fm + k[tracking] * (pitchVolts - 1.0f) + std::clamp (d.filterCv, -12.0f, 12.0f);
        const double cutoffHz = std::clamp (314.0 * std::pow (7.63, (double) knob) * std::exp2 ((double) octaves), 16.0, 0.42 * sampleRate);

        const float sawNow = sawOn.next (choice (d, waveform) == waveSaw), squareNow = squareOn.next (choice (d, waveform) == waveSquare);
        constexpr float subLevels[] = { 0.35f, 0.65f, 1.0f };
        subGain += slowShare * (subLevels[(size_t) choice (d, subLevel)] - subGain);
        const float wave = sawNow * -vco.getSaw() + squareNow * 0.8f * vco.getPulse() + subFade.next (choice (d, subOn) == 1) * subGain * sub.getPulse();
        const float driven = coupling.process (wave) * 0.34f * std::exp2 (4.5f * k[overdrive]) + 0.34f * std::clamp (d.filterIn / 5.0f, -2.4f, 2.4f);
        // RESONANCE stops short of whistling; the high sweep position, and an accent through the sweep, take it over the edge.
        const float ring = 0.98f * std::pow (k[resonance], 0.4f) + (sweeps == 1 ? 0.14f * k[resonance] : 0.0f);
        const float filtered = ladder.process (driven, cutoffHz, (double) ring) * (1.0f + 1.1f * k[resonance]);

        // ---- The amplifier, and what comes after it
        const float level0 = loudness.process (amp * (0.62f + 0.95f * accentLoud));
        float sound = beforeAmp.process (filtered) * level0 * 1.9f;
        sound = muffle (d, sound);
        lastOut = std::clamp (sound, -1.0f, 1.0f);

        const float dirty = dirtOn.next (model == plain && choice (d, distortionOn) == 1);
        const float toneHertz = 500.0f * std::exp2 (4.2f * k[tone]), pedal = afterDirt.process (dirt.process (sound, 0.15f + 0.85f * k[distortion], toneHertz)) * 1.4f * k[level] * k[level];
        sound += dirty * (pedal - sound);
        return { sound, filtered, pitchVolts, mainEnv };
    }

private:
    static constexpr double lowHertz = 65.40639133, shortest = 0.2, squareWidth = 0.47;

    static int choice (const Drive& d, Choice c) noexcept { return d.choices[(size_t) c]; }
    float share (double seconds) const noexcept { return (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); }

    // Two soft ceilings, the second duller still.
    float muffle (const Drive& d, float in) noexcept
    {
        const float one = muffled.next (choice (d, muffler) >= 1), two = moreMuffled.next (choice (d, muffler) == 2);
        const float squashed = 0.62f * std::tanh (1.9f * in), corner = share (1.0 / (6.2831853 * (double) (5200.0f - 3000.0f * two)));
        muffleLow += corner * (squashed - muffleLow);
        return in + one * (muffleLow - in);
    }

    Model model;
    double sampleRate = 96000.0;
    SyncOscillator vco, sub;
    Drift drift;
    DiodeLadder ladder;
    DcBlocker coupling, beforeAmp, afterDirt;
    PedalDistortion dirt;
    CornerRounder loudness;
    SwitchFade sawOn, squareOn, subFade, dirtOn, muffled, moreMuffled;
    bool attacking = false;
    float pitchVolts = 0.0f, slowShare = 0.01f, amp = 0.0f, mainRaw = 0.0f, mainEnv = 0.0f, sweep = 0.0f, accentLoud = 0.0f, lastOut = 0.0f, muffleLow = 0.0f, subGain = 0.65f;
};
} // namespace omega::bassline
