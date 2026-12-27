#include "Audio/Rd8Engine.h"

#include <algorithm>
#include <cmath>

namespace omega::rd8
{
namespace
{
constexpr float plainVolts = 4.0f, softestVolts = 1.2f;

// The trigger's height. The accent's knob is a variable resistor from the 15 V supply, 4 to 14 V.
float triggerVolts (float strength, float accentKnob) noexcept
{
    return strength <= 1.0f ? softestVolts + (plainVolts - softestVolts) * strength : plainVolts + 10.0f * accentKnob * (strength - 1.0f);
}

// How much of an accent each voice makes, as an exponent, and what brings its output to the level on the makers' chart. The
// circuits as computed give the metal voices theirs by themselves; the others came out a little too strong.
struct Balance { float accent, level; };
constexpr Balance balance[numVoices] = {
    { 1.0f, 0.0f }, { 1.0f, 0.45f }, { 0.8f, 0.83f }, { 0.7f, 1.28f }, { 0.7f, 1.04f }, { 0.7f, 1.06f }, { 0.75f, 0.83f }, { 0.9f, 2.4f },
    { 1.0f, 0.59f }, { 1.0f, 0.5f }, { 1.0f, 0.56f }, { 1.0f, 0.7f } };
constexpr Balance switchedBalance[numSwitches] = { { 0.7f, 1.24f }, { 0.7f, 1.38f }, { 0.7f, 0.9f }, { 1.0f, 0.245f }, { 0.35f, 1.5f } };

constexpr DesignerSpec<numVoices> parts {
    .accent = accent,
    .level = { firstLevel, firstLevel + 1, firstLevel + 2, firstLevel + 3, firstLevel + 4, firstLevel + 5, firstLevel + 6, firstLevel + 7, firstLevel + 8, firstLevel + 9, firstLevel + 10, firstLevel + 11 },
    .squaredLevels = true,
    .volume = volume, .tempo = tempo, .swing = swing, .chance = chance, .flam = flam, .attack = attack, .sustain = sustain, .cutoff = cutoff, .resonance = resonance,
    .fullScale = 0.28f };
} // namespace

Rd8Engine::Rd8Engine() : DesignerEngine (parts)
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
}

void Rd8Engine::prepare (double engineSampleRate)
{
    prepareShared (engineSampleRate);
    bass.prepare (sampleRate);
    snareDrum.prepare (sampleRate);
    toms[0].prepare (sampleRate, lowTomParts);
    toms[1].prepare (sampleRate, midTomParts);
    toms[2].prepare (sampleRate, hiTomParts);
    rim.prepare (sampleRate);
    hands.prepare (sampleRate);
    bell.prepare (sampleRate);
    crash.prepare (sampleRate);
    hats.prepare (sampleRate);
    metal.prepare (sampleRate, { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 }, 5.0f / 126.0f); // 5 V through 120k each into 1k
    for (int i = 0; i < 3; ++i)
        toms[(size_t) i].setConga (panel.switches[(size_t) i]);
    rim.setClaves (panel.switches[claves]);
    hands.setMaracas (panel.switches[maracas]);
    for (auto& q : quiet)
    {
        q.prepare (sampleRate);
        q.snapTo (1.0f);
    }

    // 130 mV of noise as the makers adjust it, however far the rate spreads it.
    noise.setSeed (0x1980808u);
    noiseTop.prepare (sampleRate, 7200.0);
    noiseVolts = 0.130f / (0.577f * std::sqrt (noiseTop.step));
    darkNoise.tune (sampleRate, 273.0, 0.74);

    // The metal and the noise hang the transistors at their thresholds before anything is heard.
    for (int i = (int) (0.25 * sampleRate); i > 0; --i)
    {
        metal.next();
        const float hiss = noiseTop.low (noise.next() * noiseVolts);
        snareDrum.next (hiss, 0.5f, 0.5f);
        hands.next (hiss, 1.0f);
        crash.next (metal, 0.5f, 0.5f);
        hats.next (metal, 0.5f, 1.0f, 1.0f);
    }
}

int Rd8Engine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bassDrum;
        case 38: case 40: return snare;
        case 41: case 43: case 45: case 64: return lowTom;
        case 47: case 63: return midTom;
        case 48: case 50: case 62: return hiTom;
        case 37: case 75: return rimShot;
        case 39: case 70: return handClap;
        case 56: return cowbell;
        case 49: case 51: case 57: return cymbal;
        case 46: return openHat;
        case 42: case 44: return closedHat;
        default: return -1;
    }
}

void Rd8Engine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int voice = voiceOfNote (midiNote); voice >= 0)
        play (voice, strengthOf (velocity01));
}

void Rd8Engine::strike (int voice, float strength) noexcept
{
    auto b = balance[voice];
    for (int i = 0; i < numSwitches; ++i)
        if (switchedVoice[i] == voice && panel.switches[(size_t) i])
            b = switchedBalance[i];
    float volts = triggerVolts (strength, accentKnob());
    if (volts > plainVolts)
        volts = plainVolts * std::pow (volts / plainVolts, b.accent);
    // The metal voices' triggers are raised by a circuit of their own: 7 to 14 V, the cowbell's a little less.
    const float over = std::max (0.0f, volts - plainVolts), under = std::min (1.0f, volts / plainVolts);
    const float metalVolts = 7.0f * under + 0.7f * over, bellVolts = 5.2f * under + 0.88f * over;
    switch (voice)
    {
        case bassDrum:  bass.hit (volts); break;
        case snare:     snareDrum.hit (volts); break;
        case lowTom:    case midTom: case hiTom: toms[(size_t) (voice - lowTom)].hit (volts); break;
        case rimShot:   rim.hit (volts); break;
        case handClap:  hands.hit (volts); break;
        case cowbell:   bell.hit (bellVolts); break;
        case cymbal:    crash.hit (metalVolts); break;
        case openHat:   hats.hitOpen (metalVolts); break;
        case closedHat: hats.hitClosed (metalVolts); break;
        default: break;
    }
}

float Rd8Engine::tick() noexcept
{
    const auto& k = beginTick();
    const auto& switches = panel.switches;

    // ---- A strip whose switch was moved goes quiet for a moment and comes back as the other instrument.
    for (int i = 0; i < numSwitches; ++i)
    {
        const bool wanted = switches[(size_t) i];
        const bool now = i < 3 ? toms[(size_t) i].isConga() : i == claves ? rim.isClaves() : hands.isMaracas();
        quiet[(size_t) i].setTarget (wanted == now ? 1.0f : 0.0f);
        if (const float level = quiet[(size_t) i].next(); wanted != now && level < 0.001f)
        {
            if (i < 3)            toms[(size_t) i].setConga (wanted);
            else if (i == claves) rim.setClaves (wanted);
            else                  hands.setMaracas (wanted);
        }
    }

    // ---- The voices, in volts at their outputs
    metal.next();
    const float hiss = noiseTop.low (noise.next() * noiseVolts), dark = darkNoise.process (hiss).low;
    const auto toneOf = [] (float knob) { return std::exp2 (2.0f * (knob - middleDot)); };
    auto& out = voiceNow;
    out[bassDrum] = bass.next (std::exp2 (1.5f * (k[bassTuning] - asTheOriginal)), k[bassTone], k[bassDecay]);
    out[snare] = snareDrum.next (hiss, k[snareTone], k[snareSnappy]);
    for (int i = 0; i < 3; ++i)
        out[(size_t) (lowTom + i)] = quiet[(size_t) i].getCurrent() * toms[(size_t) i].next (dark, k[(size_t) (lowTuning + i)]);
    out[rimShot] = quiet[claves].getCurrent() * rim.next();
    out[handClap] = quiet[maracas].getCurrent() * hands.next (hiss, std::exp2 (2.6f * (k[clapOffset] - middleDot)));
    out[cowbell] = bell.next (metal.square[4], metal.square[5]);
    out[cymbal] = crash.next (metal, k[cymbalTone], k[cymbalDecay]);
    const auto plates = hats.next (metal, k[openDecay], toneOf (k[openTone]), toneOf (k[closedTone]));
    out[openHat] = plates.open;
    out[closedHat] = plates.closed;

    // To the makers' levels
    for (int v = accent + 1; v < numVoices; ++v)
    {
        float level = balance[v].level;
        for (int i = 0; i < numSwitches; ++i)
            if (switchedVoice[i] == v && (i < 3 ? toms[(size_t) i].isConga() : i == claves ? rim.isClaves() : hands.isMaracas()))
                level = switchedBalance[i].level;
        out[(size_t) v] *= level;
    }
    return endTick();
}
} // namespace omega::rd8
