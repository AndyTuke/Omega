#pragma once

#include <Audio/BassLineDrive.h>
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
// The voice of the bass line machine of 1981, worked out from the parts in its published circuit: volts, ohms and farads
// where the sound depends on them. Two things that make its accents: one capacitor behind half of the RESONANCE knob, which
// lifts the filter and has not emptied when the next accent comes, and the filter's envelope going straight into the
// amplifier as well. The two later machines are the same circuit with something added: a distortion pedal after it, or the
// modded one's sub oscillator, longer slides, three sweeps, overdrive and the rest. No JUCE.
class BassLineCircuit
{
public:
    explicit BassLineCircuit (Model m = original) noexcept : model (m) {}

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        vco.prepare (sampleRate);
        sub.prepare (sampleRate);
        drift.prepare (sampleRate, 0x303u);
        drift.setDepthCents (3.0);
        ladder.prepare (sampleRate, loopCorner);
        coupling.prepare (sampleRate);
        dirt.prepare (sampleRate);
        afterDirt.prepare (sampleRate);
        for (auto* s : { &sawOn, &squareOn, &subFade, &dirtOn, &muffled, &moreMuffled })
            s->prepare (sampleRate);
        directShare = share (1.0 / (6.283185307179586 * 72.0));  // 220k and 10 nF
        ringingShare = share (1.0 / (6.283185307179586 * 156.0)); // 100k and 10 nF
        slideShare = share (0.022);      // 100k and 0.22 uF
        volumeShare = share (1.5);       // 1.5M and 1 uF
        envelopeShare = share (0.0005);
        emptyShare = share (0.0007);
        slowShare = share (0.005);
        subGain = sweepScale = 1.0f;
        moreRing = lastOut = muffleLow = 0.0f;
        pitchVolts = raw = envelope = 0.0f;
        sweepCap = reference;
        volumeCap = supplyVolts;
        accentCap = direct = ringing = supply = 0.0f;
        waiting = startDelay();
        holding = 0;
        emptying = false;
    }

    Heard tick (const Drive& d) noexcept
    {
        const auto& k = d.knobs;

        // ---- Pitch: a slide goes through a resistor into a capacitor, any other note jumps
        if (model == modded)
            slideShare = share (0.022 * std::pow (6.0, (double) k[slideTime]));
        pitchVolts += (d.slides ? slideShare : 1.0f) * (d.wantedVolts - pitchVolts);
        const double hertz = std::min (lowHertz * std::exp2 ((double) (pitchVolts + k[tune] / 12.0f + d.bend + drift.next())), 0.45 * sampleRate);

        // ---- The filter's envelope: the DECAY knob is the resistor that empties it, and an accent takes the knob out
        if (d.struck)
        {
            raw = 1.0f;
            emptying = true;
        }
        // The modded one has a knob for either kind of note, 0.03 to 3 seconds until a tenth is left.
        const double seconds = model == modded ? 0.013 * std::pow (100.0, (double) (d.accented ? k[decayAccent] : k[decayNormal]))
                                               : 1.0e-6 * (68.0e3 + (d.accented ? 0.0 : 1.0e6 * taper (k[decay])));
        raw *= 1.0f - share (seconds);
        envelope += envelopeShare * (raw - envelope);
        const float volts = 0.5f + 9.5f * envelope;

        // ---- The volume's: a capacitor filling up until nothing is left, some three seconds after the note began
        if (model == modded)
            timeTheVolume (d);
        if (emptying)
        {
            volumeCap -= emptyShare * volumeCap;
            emptying = volumeCap > 0.02f;
        }
        else
            volumeCap += volumeShare * (12.0f - volumeCap);
        openAndClose (d.gate);
        const float ordinary = supply * std::max (0.0f, supplyVolts - volumeCap) / supplyVolts;

        // ---- The accent: into the amplifier through a small capacitor, and into the sweep through the RESONANCE knob
        const float wiper = d.accented ? k[accent] * volts : 0.0f, source = 50.0e3f * k[accent] * (1.0f - k[accent]);
        const float extra = std::max (0.0f, accentCap - 1.8f) / 22.0e3f;
        accentCap += (float) (((wiper - accentCap) / (47.0e3f + source) - extra) / (33.0e-9 * sampleRate));
        accentCap = std::clamp (accentCap, 0.0f, 12.0f);
        if (model == modded)
        {
            // Three speeds of the sweep; at its first place there is none, and at the second the resonance goes over the edge.
            constexpr float farads[] = { 2.2f, 1.0f, 0.45f };
            sweepScale = farads[(size_t) choice (d, sweepSpeed)];
            sweepAmount += slowShare * ((choice (d, accentSweep) == 0 ? 0.0f : 1.0f) - sweepAmount);
            moreRing += slowShare * ((choice (d, accentSweep) == 1 ? 0.14f : 0.0f) - moreRing);
        }
        const float lift = sweepAmount * sweep (wiper - 0.6f, source, k[resonance]);

        // ---- The filter's corner: 18 millivolts an octave at the foot of its current source
        const float depth = (10.0f + 50.0f * (float) taper (k[envelopeKnob])) / 60.0f;
        const float octaves = 0.5536f * (volts - reference) * depth + 1.198f * lift + (model == modded ? further (d) : std::clamp (d.filterFm + d.filterCv, -12.0f, 12.0f));
        const double asked = (314.0 + 2080.0 * taper (k[cutoff])) * std::exp2 ((double) octaves);
        const double cutoffHz = std::max (16.0, asked / std::sqrt (1.0 + asked * asked / (16.0e3 * 16.0e3))); // its current runs out

        float waves = wave (hertz, d.choices[waveform]);
        if (model == modded)
            waves += below (d, hertz);
        const float push = model == modded ? std::exp2 (3.7f * k[overdrive]) : 1.0f;
        const float driven = coupling.process (waves) * push + 0.62f * std::clamp (d.filterIn / 5.0f, -2.4f, 2.4f);
        const float filtered = ladder.process (driven, cutoffHz, (0.96 + (double) moreRing) * (double) k[resonance]);

        // ---- Two ways from the filter to the amplifier, the second through the RESONANCE knob: more ring, more level
        direct += directShare * (filtered - direct);
        ringing += ringingShare * (filtered - ringing);
        const float into = (filtered - direct) + 2.176f * k[resonance] * (filtered - ringing);
        return { after (d, into * (ordinary + extra / 47.7e-6f)), filtered, pitchVolts, envelope };
    }

private:
    static constexpr double lowHertz = 65.40639133, loopCorner = 30.0;
    static constexpr float reference = 3.3f, supplyVolts = 10.6f;
    static constexpr Knob envelopeKnob = Knob::envelope;
    static constexpr float pedalLevel = 0.4f; // what the pedal and the muffler are made for, against the amplifier's own

    static int choice (const Drive& d, Choice c) noexcept { return d.choices[(size_t) c]; }
    int startDelay() const noexcept { return model == modded ? 0 : (int) (0.004 * sampleRate); }

    float share (double seconds) const noexcept { return (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); }

    // An audio knob: little in its first half, as CUT OFF FREQ, ENV MOD and DECAY have.
    static double taper (float turned) noexcept { return (std::exp2 (5.0 * (double) turned) - 1.0) / 31.0; }

    // The gate switches the amplifier's supply through a capacitor: a short wait and a soft start, and at the end the note
    // goes on for 8 ms before it falls away in as many.
    void openAndClose (bool gate) noexcept
    {
        if (gate)
        {
            holding = (int) (0.008 * sampleRate);
            if (supply > 0.0f || waiting <= 0)
                supply = std::min (1.0f, supply + (float) (1.0 / (riseSeconds * sampleRate)));
            else
                --waiting;
        }
        else if (holding > 0)
            --holding;
        else if (supply > 0.0f)
            supply = std::max (0.0f, supply - (float) (1.0 / (0.008 * sampleRate)));
        if (! gate && supply <= 0.0f)
            waiting = startDelay();
    }

    // The modded one's DECAY is the volume's, SOFT ATTACK slows an ordinary note's start, and none of them wait.
    void timeTheVolume (const Drive& d) noexcept
    {
        volumeShare = share (0.02 * std::pow (75.0, (double) d.knobs[decay]));
        const double attack = d.accented ? 0.0005 : 0.0008 * std::pow (40.0, (double) d.knobs[softAttack]);
        riseSeconds = 2.0 * attack;
        if (d.struck) // from silence the supply makes the start; over a sounding note the capacitor does
            emptyShare = share (supply > 0.0f ? std::max (0.0007, attack) : 0.0007);
    }

    // What else moves the modded one's filter: the note played, its own sound, and the two sockets.
    float further (const Drive& d) const noexcept
    {
        const auto& k = d.knobs;
        const float shaken = k[filterFm] * k[filterFm] * 9.0f * pedalLevel * lastOut + 0.5f * std::clamp (d.filterFm, -6.0f, 6.0f);
        return shaken + k[tracking] * (pitchVolts - 1.0f) + std::clamp (d.filterCv, -12.0f, 12.0f);
    }

    // The square an octave below, always in step with the note.
    float below (const Drive& d, double hertz) noexcept
    {
        constexpr float levels[] = { 0.35f, 0.65f, 1.0f };
        subGain += slowShare * (levels[(size_t) choice (d, subLevel)] - subGain);
        sub.next (hertz * 0.5, 0.5);
        return subFade.next (choice (d, subOn) == 1) * 0.5f * subGain * sub.getPulse();
    }

    // After the amplifier: the plain one's pedal, or the modded one's two soft ceilings, the second duller still.
    float after (const Drive& d, float sound) noexcept
    {
        const auto& k = d.knobs;
        if (model == plain)
        {
            const float dirty = dirtOn.next (choice (d, distortionOn) == 1), toneHertz = 500.0f * std::exp2 (4.2f * k[tone]);
            const float pedal = afterDirt.process (dirt.process (pedalLevel * sound, 0.15f + 0.85f * k[distortion], toneHertz)) * 1.4f * k[level] * k[level];
            return sound + dirty * (pedal / pedalLevel - sound);
        }
        if (model == modded)
        {
            const float one = muffled.next (choice (d, muffler) >= 1), two = moreMuffled.next (choice (d, muffler) == 2);
            const float squashed = 0.62f * std::tanh (1.9f * pedalLevel * sound), corner = share (1.0 / (6.2831853 * (double) (5200.0f - 3000.0f * two)));
            muffleLow += corner * (squashed - muffleLow);
            sound += one * (muffleLow / pedalLevel - sound);
            lastOut = std::clamp (sound, -1.0f / pedalLevel, 1.0f / pedalLevel);
        }
        return sound;
    }

    // The accent sweep: a diode and 47k into one end of a 50k knob, the capacitor at its other end, and what the slider
    // between them has is mixed into the filter's corner. Returns the slider's volts above the corner's resting place.
    float sweep (float from, float source, float turned) noexcept
    {
        const float in = 1.0f / (47.0e3f + source + 50.0e3f * turned), cap = 1.0f / (100.0f + 50.0e3f * (1.0f - turned)), out = 1.0f / 102.2e3f;
        float slider = (in * from + cap * sweepCap + out * reference) / (in + cap + out);
        if (from < slider) // the diode shuts
            slider = (cap * sweepCap + out * reference) / (cap + out);
        sweepCap += (float) ((double) ((slider - sweepCap) * cap) / (1.0e-6 * (double) sweepScale * sampleRate));
        return slider - reference;
    }

    // The saw falls, and the square is made from it by one transistor: wide on low notes and narrower going up, its top
    // sagging as a capacitor behind it empties, and about half as tall.
    float wave (double hertz, int which) noexcept
    {
        const double width = std::clamp (0.45 + 8.5 / hertz, 0.45, 0.71);
        vco.next (hertz, 1.0 - width);
        const double phase = 0.5 + 0.5 * (double) vco.getSaw(), high = std::max (0.0, phase - (1.0 - width)) / hertz;
        const float top = 0.5f - 0.5f * vco.getPulse();
        const float square = 0.65f * top * (float) std::exp (-high / 0.030);
        return sawOn.next (which == waveSaw) * -0.62f * vco.getSaw() + squareOn.next (which == waveSquare) * square;
    }

    Model model;
    double sampleRate = 96000.0, riseSeconds = 0.003;
    SyncOscillator vco, sub;
    Drift drift;
    DiodeLadder ladder;
    DcBlocker coupling, afterDirt;
    PedalDistortion dirt;
    SwitchFade sawOn, squareOn, subFade, dirtOn, muffled, moreMuffled;
    float directShare = 0.0f, ringingShare = 0.0f, slideShare = 0.0f, volumeShare = 0.0f, envelopeShare = 0.0f, emptyShare = 0.0f, slowShare = 0.0f;
    float pitchVolts = 0.0f, raw = 0.0f, envelope = 0.0f, volumeCap = supplyVolts, accentCap = 0.0f, sweepCap = reference;
    float direct = 0.0f, ringing = 0.0f, supply = 0.0f;
    float subGain = 1.0f, sweepScale = 1.0f, sweepAmount = 1.0f, moreRing = 0.0f, lastOut = 0.0f, muffleLow = 0.0f;
    int waiting = 0, holding = 0;
    bool emptying = false;
};
} // namespace omega::bassline
