#include "Audio/Rd9Engine.h"

#include <algorithm>
#include <cmath>

namespace omega::rd9
{
namespace
{
constexpr float plainVolts = 6.0f, softestVolts = 1.6f;

// The accent line's volts. The ACCENT knob is how much higher an accented step is than a plain one.
float lineVolts (float strength, float hardness) noexcept
{
    return softestVolts + (plainVolts - softestVolts) * strength + 8.0f * hardness;
}

// What brings each voice to the volts the original's circuit gives.
constexpr float output[numVoices] = { 0.0f, 6.491f, 2.330f, 1.500f, 1.540f, 1.510f, 1.835f, 0.494f, 0.394f, 0.486f, 0.467f, 0.446f };

constexpr DesignerSpec<numVoices> parts {
    .accent = accent,
    .level = { accentLevel, bassLevel, snareLevel, lowLevel, midLevel, hiLevel, rimLevel, clapLevel, hatLevel, hatLevel, crashLevel, rideLevel },
    .squaredLevels = false,
    .volume = volume, .tempo = tempo, .swing = swing, .chance = chance, .flam = flam, .attack = attack, .sustain = sustain, .cutoff = cutoff, .resonance = resonance,
    .stepAccent = 0.6f,
    .fullScale = 1.5f };
} // namespace

Rd9Engine::Rd9Engine() : DesignerEngine (parts), chips (recordings())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
}

void Rd9Engine::prepare (double engineSampleRate)
{
    prepareShared (engineSampleRate);
    bass.prepare (sampleRate);
    snareDrum.prepare (sampleRate);
    toms[0].prepare (sampleRate, lowTomParts);
    toms[1].prepare (sampleRate, midTomParts);
    toms[2].prepare (sampleRate, hiTomParts);
    rim.prepare (sampleRate);
    hands.prepare (sampleRate);
    for (auto& m : metal)
        m.prepare (sampleRate);

    // As much noise at every rate, however far the rate spreads it.
    noise.setSeed (0x1990909u);
    noiseTop.prepare (sampleRate, 12000.0);
    noiseVolts = 0.35f / (0.577f * std::sqrt (noiseTop.step));
}

int Rd9Engine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bassDrum;
        case 38: case 40: return snare;
        case 41: case 43: case 45: return lowTom;
        case 47: return midTom;
        case 48: case 50: return hiTom;
        case 37: return rimShot;
        case 39: return handClap;
        case 42: case 44: return closedHat;
        case 46: return openHat;
        case 49: case 55: case 57: return crash;
        case 51: case 53: case 59: return ride;
        default: return -1;
    }
}

void Rd9Engine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int voice = voiceOfNote (midiNote); voice >= 0)
        play (voice, strengthOf (velocity01));
}

void Rd9Engine::strike (int voice, float strength, float hardness) noexcept
{
    const float volts = lineVolts (strength, hardness);
    const float loud = volts / plainVolts; // the cymbals' amplifiers
    switch (voice)
    {
        case bassDrum: bass.strike (volts); break;
        case snare:    snareDrum.strike (volts); break;
        case lowTom:   case midTom: case hiTom: toms[(size_t) (voice - lowTom)].strike (volts); break;
        case rimShot:  rim.strike (volts); break;
        case handClap: hands.strike (volts); break;
        case closedHat: metal[1].stop(); metal[0].strike (chips.closedHat, closedHatFade, std::pow (loud, 0.55f)); break; // one counter reads both, so one ends the other
        case openHat:   metal[0].stop(); metal[1].strike (chips.openHat, openHatFade, std::pow (loud, 0.55f)); break;
        case crash:     metal[2].strike (chips.crash, crashFade, loud); break;
        case ride:      metal[3].strike (chips.ride, rideFade, loud); break;
        default: break;
    }
}

float Rd9Engine::tick() noexcept
{
    const auto& k = beginTick();
    const float hiss = noiseTop.low (noise.next() * noiseVolts);
    const auto across = [] (float knob, double low, double high) { return low * std::exp2 (std::log2 (high / low) * (double) knob); };
    auto& out = voiceNow;
    out[bassDrum] = bass.next (hiss, k[bassTune], k[bassAttack], k[bassDecay], k[bassDepth], k[bassPitch]);
    out[snare] = snareDrum.next (hiss, k[snareTune], k[snareTone], k[snareSnappy]);
    for (int i = 0; i < 3; ++i)
        out[(size_t) (lowTom + i)] = toms[(size_t) i].next (hiss, k[(size_t) (lowTune + 3 * i)], k[(size_t) (lowDecay + 3 * i)]);
    out[rimShot] = rim.next();
    out[handClap] = hands.next (hiss);
    const double hats = across (k[hatTune], hatClock / 1.6, hatClock * 1.6);
    // At the top of its travel a DECAY knob adds nothing to the hat's own fade; the curves are measured ones.
    const auto faster = [] (float knob, float most, float bend) { return most * (std::exp (-bend * knob) - std::exp (-bend)) / (1.0f - std::exp (-bend)); };
    const auto cymbal = [] (float knob) { const double turn = 2.0 * knob - 1.0; return cymbalClock * std::exp2 (0.49 * turn + 0.1 * turn * turn); };
    out[closedHat] = metal[0].next (hats, faster (k[closedDecay], 600.0f, 4.6f));
    out[openHat] = metal[1].next (hats, faster (k[openDecay], 80.0f, 3.2f));
    out[crash] = metal[2].next (cymbal (k[crashTune]), 0.0f);
    out[ride] = metal[3].next (cymbal (k[rideTune]), 0.0f);
    for (int v = bassDrum; v < numVoices; ++v)
        out[(size_t) v] *= output[v];
    return endTick();
}
} // namespace omega::rd9
