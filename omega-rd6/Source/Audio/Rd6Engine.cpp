#include "Audio/Rd6Engine.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::rd6
{
namespace
{
constexpr float plainVolts = 3.8f; // the trigger of a hit without an accent
constexpr float clapVolts = 0.62f; // the clap's place in the mix, by ear: no circuit is known for it
constexpr float pedalVolts = 0.30f; // the mixer's volts to what the pedal is played at
constexpr float fullScale = 1.6f, pedalScale = 0.7f; // and to the family's loudness, clean or not (docs/design-plugin-family.md)

// The accent's knob is a variable resistor over a fixed one, from the 15 V supply.
float accentVolts (float knob) noexcept { return 14.8f * 4.7f / (4.7f + 10.0f * (1.0f - knob)) - diode; }
} // namespace

PatchBay Rd6Engine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "lowTom", "LT TRIGGER OUT", K::gate }, { "highTom", "HT TRIGGER OUT", K::gate }, { "mix", "PHONES", K::audio } },
                     { { "sync", "SYNC IN", K::clock } });
}

Rd6Engine::Rd6Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
}

void Rd6Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);
    kick.prepare (sampleRate);
    snareDrum.prepare (sampleRate);
    toms.prepare (sampleRate);
    metal.prepare (sampleRate, { 245.0, 306.0, 365.0, 415.0, 437.0, 619.0 }, 5.0f / 156.0f); // 5 V through 150k each into 1k
    crash.prepare (sampleRate);
    hats.prepare (sampleRate);
    hands.prepare (sampleRate);

    // 130 mV of noise as the makers adjust it, however far the rate spreads it.
    noise.setSeed (0x1981cafeu);
    noiseTop.prepare (sampleRate, 7200.0);
    noiseVolts = 0.130f / (0.577f * std::sqrt (noiseTop.step));
    clapNoise = (float) std::sqrt (sampleRate / 96000.0);
    mixerTop.prepare (sampleRate, 15400.0);
    pedal.prepare (sampleRate);
    pedalOn.prepare (sampleRate);
    centre.prepare (sampleRate);
    pending.fill (0.0f);
    voiceNow.fill (0.0f);
    bay.clear();

    player.prepare (sampleRate);
    syncEdge.reset();
    syncSteps.prepare (sampleRate);
    gates.fill (0);
    tapped = false;

    // The metal and the noise hang the transistors at their thresholds before anything is heard.
    for (int i = (int) (0.25 * sampleRate); i > 0; --i)
    {
        metal.next();
        const float hiss = noiseTop.low (noise.next() * noiseVolts);
        snareDrum.next (hiss);
        crash.next (metal);
        hats.next (metal, 1.0f);
    }
}

void Rd6Engine::setSettings (const Settings& s)
{
    if (s.run && ! settings.run)
        syncSteps.reset(); // the next pulse is step 1
    settings = s;
    knobs.setTargets (settings.knobs);
    sequencer().selectPattern (settings.pattern);
    player.setSettings ({ settings.run, settings.hostSync });
}

int Rd6Engine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bassDrum;
        case 38: case 40: return snare;
        case 39: return clap;
        case 41: case 43: case 45: return lowTom;
        case 47: case 48: case 50: return highTom;
        case 42: case 44: return closedHat;
        case 46: return openHat;
        case 49: case 51: case 57: return cymbal;
        default: return -1;
    }
}

// Up to 100 a hit goes from soft to plain, over it from plain to accented.
float Rd6Engine::strengthOf (float velocity01) noexcept
{
    const float v = 127.0f * std::clamp (velocity01, 0.0f, 1.0f);
    return v <= 100.0f ? v / 100.0f : 1.0f + (v - 100.0f) / 27.0f;
}

void Rd6Engine::hit (int voice, float strength) noexcept { pending[(size_t) voice] = std::clamp (strength, 0.0f, 2.0f); }

void Rd6Engine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int voice = voiceOfNote (midiNote); voice >= 0)
        hit (voice, strengthOf (velocity01));
}

void Rd6Engine::strike (int voice, float volts) noexcept
{
    const int gate = (int) (0.020 * sampleRate);
    switch (voice)
    {
        case bassDrum:  kick.hit (volts); break;
        case snare:     snareDrum.hit (volts); break;
        case lowTom:    toms.hitLow (volts); gates[0] = gate; break;
        case highTom:   toms.hitHigh (volts); gates[1] = gate; break;
        case cymbal:    crash.hit (volts); break;
        case clap:      hands.hit (volts / 15.0f); break;
        case openHat:   hats.hitOpen (volts); break;
        case closedHat: hats.hitClosed (volts); break;
        default: break;
    }
}

void Rd6Engine::useTap() noexcept
{
    if (! settings.writing && player.isRunning())
        return sequencer().rewind(); // STEP RESET: the next step is the first
    if (settings.voice >= 0)
        hit (settings.voice, 1.0f);
    if (! settings.writing)
        return;
    if (const int step = player.stepForHit (std::max (0, settings.voice)); step >= 0)
        setStep (sequencer(), sequencer().playingPattern(), settings.voice, step, true);
}

float Rd6Engine::tick() noexcept
{
    const auto& k = knobs.next();
    const int rate = syncRates[(size_t) settings.syncRate], stepsPerQuarter = sequencer().stepsPerQuarter();
    const float steps = syncSteps.next (syncEdge.process (bay.read (inSync)), rate == 0 ? 1.0 : (double) stepsPerQuarter / rate, clockHighVolts);
    if (player.next ((double) k[tempo], settings.waitForSync || bay.isCabled (inSync), steps))
        for (int v = 0; v < numVoices; ++v)
            if (player.hits().has (v))
                hit (v, player.hits().accent ? 2.0f : 1.0f);
    if (tapped)
        useTap();
    tapped = false;

    for (int v = 0; v < numVoices; ++v)
        if (const float strength = pending[(size_t) v]; strength > 0.0f)
        {
            // Accents at 0 are still a little harder than none, as on the original.
            strike (v, strength <= 1.0f ? 1.2f + (plainVolts - 1.2f) * strength : plainVolts + (accentVolts (k[accent]) - plainVolts) * (strength - 1.0f));
            pending[(size_t) v] = 0.0f;
        }
    bay.write (outSync, player.isClockHigh() ? 5.0f : 0.0f);
    for (int i = 0; i < 2; ++i)
    {
        bay.write (outLowTom + i, gates[(size_t) i] > 0 ? 5.0f : 0.0f);
        gates[(size_t) i] = std::max (0, gates[(size_t) i] - 1);
    }

    // ---- The voices, in volts at the mixer
    metal.next();
    const float white = noise.next(), hiss = noiseTop.low (white * noiseVolts);
    const auto drums = toms.next (hiss);
    const auto plates = hats.next (metal, 0.5f * (float) (player.currentStepSamples() * stepsPerQuarter));
    const float tomGain = mixerGain (k[tomLevel], Toms::sources, Toms::into), crashGain = mixerGain (k[cymbalLevel], Cymbal::sources, Cymbal::into), hatGain = Hats::gain (k[hatLevel]);
    auto& out = voiceNow;
    out[bassDrum] = kick.next() * mixerGain (k[bassLevel], BassDrum::sources, BassDrum::into);
    out[snare] = snareDrum.next (hiss) * mixerGain (k[snareLevel], SnareDrum::sources, SnareDrum::into);
    out[lowTom] = drums.low * tomGain;
    out[highTom] = drums.high * tomGain;
    out[cymbal] = crash.next (metal) * crashGain;
    out[clap] = hands.next (white * clapNoise) * clapVolts * 15.0f * crashGain / 5.6e3f;
    out[openHat] = plates.open * hatGain;
    out[closedHat] = plates.closed * hatGain;
    float mixed = 0.0f;
    for (int v = 0; v < numVoices; ++v)
        mixed += apart.split (v, out[(size_t) v]);
    apart.finish (fullScale * pedalVolts * k[volume]);

    // ---- The pedal, then the output
    const float dry = pedalVolts * mixerTop.low (mixed);
    float sound = fullScale * dry;
    if (const float wet = pedalOn.next (settings.distortionOn); wet > 0.0f)
        sound += wet * (pedalScale * k[distortionLevel] * pedal.process (dry, k[distortion], k[tone]) - sound);
    const float mix = softClip (centre.process (sound) * k[volume]);
    bay.write (outMix, 5.0f * mix);
    return mix;
}
} // namespace omega::rd6
