#include "Audio/Mc202Voice.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::mc202
{
namespace
{
constexpr double lowC = 65.40639132514966; // 0 V, MIDI note 36
constexpr int controlInterval = 8;
constexpr float two = 2.0f, diode = 0.6f;

// The mixer's levels at the filter, in volts either side of nought: each source's swing through its own resistor.
constexpr float sawVolts = 0.70f, pulseVolts = 0.465f, subVolts = 0.28f;
constexpr float feedbackLimit = 2.27f;  // the feedback's two diodes, as the first stage sees them
constexpr float loopAtFull = 10.3f;     // the resonance transistor's gain round the loop, its slider open
// Octaves the filter moves: for the envelope's whole swing, the LFO's volt and each volt of the accent.
constexpr float envOctaves = 9.15f, lfoOctaves = 3.35f, accentOctavesPerVolt = 1.25f;
constexpr float vibratoOctaves = 100.0f / 220.0f; // the LFO's volt through 220 K where the keyboard's goes through 100 K
constexpr float fullCurrent = 0.276f;   // mA into the amplifier at the top of an unaccented envelope
constexpr float outputGain = 0.8f;      // a new one's accents reach full scale with VOLUME all the way up

// A transistor or diode that starts to conduct: nothing below nought, straight above, with a soft corner.
float conducting (float x, float soft) noexcept
{
    const float n = x / soft;
    return n > 12.0f ? x : n < -20.0f ? 0.0f : soft * std::log1p (std::exp (n));
}
float share (double seconds, double rate) noexcept { return (float) (1.0 - std::exp (-1.0 / (std::max (seconds, 1.0e-5) * rate))); }
} // namespace

// What a corner at the start of a cycle needs, this far into it: two samples of a smooth step.
double Mc202Oscillator::corner (double at, double step) noexcept
{
    if (at < step)
    {
        const double t = at / step;
        return t + t - t * t - 1.0;
    }
    if (at > 1.0 - step)
    {
        const double t = (at - 1.0) / step;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

float Mc202Oscillator::square (double at, double step, double width) noexcept
{
    const double fall = at - width + (at < width ? 1.0 : 0.0);
    return (float) ((at < width ? 1.0 : -1.0) + corner (at, step) - corner (fall, step));
}

void Mc202Oscillator::next (double hz, double width) noexcept
{
    const double step = std::min (hz / sampleRate, 0.45);
    phase += step;
    if (phase >= 4.0)
        phase -= 4.0;
    const double own = phase - std::floor (phase);
    saw = (float) (2.0 * own - 1.0 - corner (own, step));
    pulse = -square (own, step, width); // it reaches the mixer upside down, through a transistor

    // The dividers count as the sawtooth passes two thirds of its height.
    double low = (phase - 2.0 / 3.0) * 0.25;
    low -= std::floor (low);
    const double middle = low >= 0.5 ? low * 2.0 - 1.0 : low * 2.0;
    subs = { square (low, step * 0.25, 0.75), square (low, step * 0.25, 0.5), square (middle, step * 0.5, 0.5) };
}

float Mc202Voice::taperA (float at) noexcept
{
    constexpr float bend = 3.469f; // so that half way is 15 %
    return (std::exp (bend * std::clamp (at, 0.0f, 1.0f)) - 1.0f) / 31.11f;
}

void Mc202Voice::prepare (double engineSampleRate) noexcept
{
    sampleRate = engineSampleRate;
    oscillator.prepare (sampleRate);
    drift.prepare (sampleRate, 0x202u);
    drift.setDepthCents (2.0);
    filter.prepare (sampleRate);
    env.prepare (sampleRate);
    beforeAmp.prepare (sampleRate);
    for (auto* group : { &widthFades, &subFades })
        for (auto& f : *group)
            f.prepare (sampleRate);
    gateFade.prepare (sampleRate);
    accentFilterFade.prepare (sampleRate);
    accentShare = share (330.0e3 * 0.022e-6, sampleRate);
    gateUp = share (0.001, sampleRate);
    gateDown = share (0.01485, sampleRate);
    outShare = (float) (1.0 - std::exp (-6.283185307179586 * 7205.0 / sampleRate)); // 47 K and 470 pF after the amplifier
    rangeShare = share (0.0005, sampleRate);
    widthShare = share (0.0003, sampleRate);
    lfoPhase = 0.0;
    delayCharge = 1.0f;
    level = loud = accentVolts = gateCharge = smoothedAmp = rounded = 0.0f;
    gateBefore = false;
    firstSample = true;
    controlCounter = 0;
}

float Mc202Voice::next (const Knobs& k, const std::array<int, numChoices>& choices, const Note& note, float bendOctaves) noexcept
{
    // ---- The LFO: a triangle. What reaches pitch and filter is rounded to a sine by diodes, and waits after each new gate
    lfoPhase += (0.124 + 26.0 * (double) taperA (k[lfoRate])) / sampleRate;
    lfoPhase -= std::floor (lfoPhase);
    lfoTriangle = (float) (1.0 - 4.0 * std::fabs (lfoPhase - 0.5));
    if (note.gate && ! gateBefore)
        delayCharge = 0.0f;
    gateBefore = note.gate;
    if (--controlCounter < 0)
    {
        controlCounter = controlInterval - 1;
        const double attackSeconds = 1.386 * 4.7e-6 * (220.0 + 250.0e3 * (double) taperA (k[attack]));
        const auto fall = [] (float at, double least) { return 4.605 * 4.7e-6 * (least + 1.0e6 * (double) taperA (at)); };
        env.setTimes (attackSeconds, fall (k[decay], 150.0), fall (k[release], 220.0));
        env.setSustain (k[sustain]);
        const double delayTau = 1.0e-6 * (2.2e3 + 5.0e5 * (double) k[lfoDelay]);
        delayCharge += (1.0f - delayCharge) * (float) (1.0 - std::exp (-controlInterval / (delayTau * sampleRate)));
    }
    const float open = std::clamp ((delayCharge - 0.75f) / 0.12f, 0.0f, 1.0f);
    const float lfoSine = std::sin (1.5707963f * lfoTriangle) * open * open * (3.0f - 2.0f * open);

    // ---- The envelope, in volts, and the accent's copy of it, which a closing gate cuts short
    env.setGate (note.gate);
    level = peakVolts * env.next();
    const float accentAim = note.accented && note.gate ? level * (100.0f / 110.0f) * k[accent] : 0.0f;
    accentVolts += accentShare * (accentAim - accentVolts);

    // ---- The oscillator
    const double rangeAim = (double) (choices[range] - 1);
    octave = firstSample ? rangeAim : octave + (double) rangeShare * (rangeAim - octave);
    hertz = lowC * std::exp2 ((double) note.volts + octave + (double) (k[tune] / 1200.0f + bendOctaves + vibratoOctaves * taperA (k[vcoMod]) * lfoSine) + (double) drift.next());
    const float byHand = widthFades[widthByHand].next (choices[widthSource] == widthByHand), byEnv = widthFades[widthByEnv].next (choices[widthSource] == widthByEnv),
                byLfo = widthFades[widthByLfo].next (choices[widthSource] == widthByLfo);
    const float widthVolts = byHand * two + byEnv * 0.5f * level + byLfo * std::max (0.0f, 0.815f + 0.897f * lfoTriangle);
    const float widthAim = std::clamp (0.5f + k[pulseWidth] * widthVolts * 0.833f / 4.0f, 0.5f, 0.95f);
    widthAt = firstSample ? widthAim : widthAt + widthShare * (widthAim - widthAt);
    oscillator.next (std::min (hertz, 0.45 * sampleRate), (double) widthAt);

    float sub = 0.0f;
    for (size_t i = 0; i < subFades.size(); ++i)
        sub += subFades[i].next (choices[subWave] == (int) i) * oscillator.getSubs()[i];
    const float mix = sawVolts * k[sawLevel] * oscillator.getSaw() + pulseVolts * k[pulseLevel] * oscillator.getPulse() + subVolts * k[subLevel] * sub;

    // ---- The filter. The resonance slider is loaded by what follows it, so most of its work is done near the top; some of its
    // ---- signal goes on to the amplifier too, which gives back part of the bass that resonance takes
    const float at = k[resonance], ring = at * 21.7f / (21.7f + 100.0f * at * (1.0f - at));
    const float accentOpens = accentOctavesPerVolt * conducting (accentVolts - 1.1f, 0.05f) * accentFilterFade.next (note.accentsFilter);
    const float octaves = envOctaves * k[envDepth] * level / peakVolts + lfoOctaves * taperA (k[modDepth]) * lfoSine + k[keyFollow] * note.volts + accentOpens;
    const double cutoffHz = std::clamp ((double) k[cutoff] * std::exp2 ((double) octaves), 5.0, std::min (20000.0, 0.42 * sampleRate));
    const float filtered = beforeAmp.process (filter.process (mix, cutoffHz, loopAtFull * ring, feedbackLimit) * (1.0f + ring));

    // ---- The amplifier is opened by a current: the envelope's through one resistor and the accent's through another, which
    // ---- takes some away when there is no accent. So a note is silent before its envelope is down
    gateCharge += (note.gate ? gateUp : gateDown) * ((note.gate ? 1.0f : 0.0f) - gateCharge);
    const float byEnvelope = conducting ((0.973f * level + 0.321f - diode) / 7.91f + (accentVolts - diode) / 3.3f, 0.012f);
    const float byGate = conducting ((11.6f * gateCharge - diode) / 27.0f, 0.0022f);
    const float fromEnv = gateFade.next (choices[ampSource] == ampByEnv);
    const float aim = (fromEnv * byEnvelope + (1.0f - fromEnv) * byGate) / fullCurrent;
    rounded += widthShare * (aim - rounded);
    loud = rounded;
    smoothedAmp += outShare * (filtered * loud - smoothedAmp);
    firstSample = false;
    return softClip (outputGain * smoothedAmp * taperA (k[volume]));
}
} // namespace omega::mc202
