#include "Audio/MiniPopsEngine.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::minipops7
{
namespace
{
enum Burst { longCymbal, shortCymbal, hat, shortSnare, longSnare, jingles };

// How loud each instrument is in the mix. The diagram gives the mixing resistors but not how hard each coil is
// struck, so these are set by ear and by meter.
constexpr float bassLevel = 0.62f, congaLevel = 0.34f, lowBongoLevel = 0.34f, highBongoLevel = 0.30f, clavesLevel = 0.26f, rimshotLevel = 0.36f,
                cowbellLowLevel = 0.20f, cowbellHighLevel = 0.10f, quijadaMix = 0.55f, guiroMix = 0.55f,
                cymbalLevel = 1.0f, hiHatLevel = 1.0f, snareLevel = 1.0f, tambourineMix = 1.4f;

float resonanceForQ (float q) noexcept { return (1.41f - 1.0f / q) / 1.39f; }
} // namespace

PatchBay MiniPopsEngine::makePatchBay()
{
    using K = JackKind;
    std::vector<JackDef> outs, ins;
    for (const auto& i : instruments)
    {
        outs.push_back ({ i.id, i.shortName, K::audio });
        ins.push_back ({ i.id, i.shortName, K::gate });
    }
    outs.push_back ({ "mix", "MIX", K::audio });
    outs.push_back ({ "clock", "CLOCK", K::clock });
    ins.push_back ({ "sync", "SYNC IN", K::clock });
    return PatchBay (std::move (outs), std::move (ins));
}

MiniPopsEngine::MiniPopsEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
}

void MiniPopsEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);

    // Frequencies from the diagram. How long each rings depends on its coil's own resistance, which it does not
    // give, so the second figures are judged by ear.
    bass.prepare (sampleRate, 65.0, 0.075);
    congaRing.prepare (sampleRate, 195.0, 0.070);
    lowBongoRing.prepare (sampleRate, 400.0, 0.030);
    highBongoRing.prepare (sampleRate, 600.0, 0.024);
    rimshotRing.prepare (sampleRate, 860.0, 0.005);
    clavesRing.prepare (sampleRate, 2200.0, 0.012);
    cowbellLow.prepare (sampleRate, 860.0, 0.030);
    cowbellHigh.prepare (sampleRate, 4600.0, 0.012);
    quijadaRattle.prepare (sampleRate, 2700.0, 0.0022, 0.22);
    guiroRattle.prepare (sampleRate, 4100.0, 0.0006, 0.0);

    bursts[longCymbal].prepare (sampleRate, 0.16);
    bursts[shortCymbal].prepare (sampleRate, 0.06);
    bursts[hat].prepare (sampleRate, 0.018);
    bursts[shortSnare].prepare (sampleRate, 0.030);
    bursts[longSnare].prepare (sampleRate, 0.065);
    bursts[jingles].prepare (sampleRate, 0.035);
    const auto tune = [this] (StateVariableFilter& f, double hz, float q)
    {
        f.prepare (sampleRate);
        f.setResonance (resonanceForQ (q));
        f.setCutoff (hz);
    };
    tune (cymbalCoil, 5600.0, 2.2f);
    tune (hiHatCoil, 5600.0, 2.2f);
    tune (snareCoil, 5500.0, 1.5f);
    tune (tambourineCoil, 4600.0, 5.0f);
    noise.setSeed (0x1966cafeu);
    noiseGain = (float) std::sqrt (sampleRate / 96000.0); // white noise spreads over the whole band, so a coil hears less of it at higher rates

    pedal.prepare (sampleRate);
    pedalOn.prepare (sampleRate);
    centre.prepare (sampleRate);
    pending.fill (0.0f);
    voiceNow.fill (0.0f);
    for (auto& t : triggers)
        t.reset();
    guiroNote = -1;
    bay.clear();

    player.prepare (sampleRate);
    tapped = false;
}

void MiniPopsEngine::setSettings (const Settings& s)
{
    settings = s;
    knobs.setTargets (settings.knobs);
    player.setSettings ({ settings.run, settings.hostSync });
}

void MiniPopsEngine::setHostTransport (double ppq, double bpm, bool playing) noexcept
{
    player.setHostTransport (ppq, bpm, playing);
}

int MiniPopsEngine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bassDrum;
        case 37: return rimshot;
        case 38: return snare1;
        case 40: return snare2;
        case 42: case 44: case 46: return hiHat;
        case 49: case 57: return cymbal1;
        case 51: case 59: return cymbal2;
        case 54: return tambourine;
        case 56: return cowbell;
        case 58: return quijada;     // the vibraslap, its modern relation
        case 60: return highBongo;
        case 61: return lowBongo;
        case 62: case 63: case 64: return conga;
        case 73: case 74: return guiro;
        case 75: return claves;
        default: return -1;
    }
}

void MiniPopsEngine::hit (int voice, float velocity01) noexcept
{
    pending[(size_t) voice] = std::clamp (velocity01, 0.0f, 1.0f);
}

void MiniPopsEngine::noteOn (int midiNote, float velocity01) noexcept
{
    const int voice = voiceOfNote (midiNote);
    if (voice < 0)
        return;
    hit (voice, velocity01);
    if (voice == guiro)
        guiroNote = midiNote;
}

void MiniPopsEngine::noteOff (int midiNote) noexcept
{
    if (midiNote == guiroNote)
        guiroNote = -1;
}

void MiniPopsEngine::allNotesOff() noexcept
{
    guiroNote = -1;
    guiroRattle.stop();
}

void MiniPopsEngine::strike (int voice, float velocity) noexcept
{
    switch (voice)
    {
        case bassDrum:   bass.hit (velocity); break;
        case snare1:     bursts[shortSnare].level.hit (velocity); break;
        case snare2:     bursts[longSnare].level.hit (velocity); break;
        case cymbal1:    bursts[longCymbal].level.hit (velocity); break;
        case cymbal2:    bursts[shortCymbal].level.hit (velocity); break;
        case hiHat:      bursts[hat].level.hit (velocity); break;
        case tambourine: bursts[jingles].level.hit (velocity); break;
        case lowBongo:   lowBongoRing.hit (velocity); break;
        case highBongo:  highBongoRing.hit (velocity); break;
        case conga:      congaRing.hit (velocity); break;
        case claves:     clavesRing.hit (velocity); break;
        case rimshot:    rimshotRing.hit (velocity); break;
        case cowbell:    cowbellLow.hit (velocity); cowbellHigh.hit (velocity); break;
        case quijada:    quijadaRattle.strike (velocity); break;
        // As long as most of a step, as the original's gate makes it.
        case guiro:      guiroRattle.scrape (velocity, (int) std::clamp (0.9 * player.currentStepSamples(), 0.06 * sampleRate, 0.4 * sampleRate)); break;
        default: break;
    }
}

void MiniPopsEngine::playStep (const DrumSequencer::Hits& hits) noexcept
{
    for (int v = 0; v < numVoices; ++v)
        if (hits.has (v)) // DRUM VARIANT swaps the two snares, so a rhythm that uses both still does
            hit (settings.otherSnare && (v == snare1 || v == snare2) ? snare1 + snare2 - v : v, 1.0f);
}

void MiniPopsEngine::recordTap() noexcept
{
    const auto& i = instruments[(size_t) settings.instrument];
    hit (settings.otherSnare && i.voice == snare1 ? (int) snare2 : (int) i.voice, 1.0f);
    if (! settings.writing)
        return;
    if (const int step = player.stepForHit (i.voice); step >= 0)
        setStep (sequencer(), sequencer().playingPattern(), settings.instrument, step, true);
}

float MiniPopsEngine::tick() noexcept
{
    const auto& k = knobs.next();
    if (player.next ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
        playStep (player.hits());
    bay.write (outClock, player.isClockHigh() ? clockHighVolts : 0.0f);
    if (tapped)
        recordTap();
    tapped = false;

    // ---- What is struck
    for (int i = 0; i < numInstruments; ++i)
        if (triggers[(size_t) i].process (bay.read (inTrigger1 + i)))
        {
            const int voice = instruments[(size_t) i].voice;
            hit (voice == snare1 && settings.otherSnare ? (int) snare2 : voice, 1.0f);
        }
    for (int v = 0; v < numVoices; ++v)
        if (pending[(size_t) v] > 0.0f)
        {
            strike (v, pending[(size_t) v]);
            pending[(size_t) v] = 0.0f;
        }

    // ---- The coils
    const float hiss = noise.next() * noiseGain;
    const auto burst = [this] (Burst b) { return bursts[(size_t) b].level.next(); };
    auto& out = voiceNow;
    out[bassDrum] = bass.next() * bassLevel;
    out[conga] = congaRing.next() * congaLevel;
    out[lowBongo] = lowBongoRing.next() * lowBongoLevel;
    out[highBongo] = highBongoRing.next() * highBongoLevel;
    out[claves] = clavesRing.next() * clavesLevel;
    out[rimshot] = rimshotRing.next() * rimshotLevel;
    out[cowbell] = cowbellLow.next() * cowbellLowLevel + cowbellHigh.next() * cowbellHighLevel;
    // PITCH is how fast the teeth go by: 25 and 65 a second at the middle, an octave and a half either way.
    out[quijada] = quijadaRattle.next (25.0 * std::exp2 (3.0 * ((double) k[quijadaPitch] - 0.5))) * quijadaMix * k[quijadaLevel];
    guiroRattle.hold (guiroNote >= 0 || triggers[numInstruments - 1].isHigh());
    out[guiro] = guiroRattle.next (65.0 * std::exp2 (3.0 * ((double) k[guiroPitch] - 0.5))) * guiroMix * k[guiroLevel];
    out[cymbal1] = cymbalCoil.process (hiss * (burst (longCymbal) + burst (shortCymbal))).band * cymbalLevel; // both cymbals share a coil
    out[hiHat] = hiHatCoil.process (hiss * burst (hat)).band * hiHatLevel;
    out[snare1] = snareCoil.process (hiss * (burst (shortSnare) + burst (longSnare))).band * snareLevel;
    out[tambourine] = tambourineCoil.process (hiss * burst (jingles)).band * tambourineMix * k[tambourineLevel];

    float rest = 0.0f;
    for (int i = 0; i < numInstruments; ++i)
    {
        const int voice = instruments[(size_t) i].voice;
        const float v = out[(size_t) voice];
        bay.write (outVoice1 + i, 5.0f * softClip (1.5f * v));
        if (voice != bassDrum && voice != cymbal1 && voice != hiHat)
            rest += v;
    }

    // ---- BALANCE: the bass drum at one end, the cymbals and hi-hat at the other, all of both in the middle
    const float bassShare = std::min (1.0f, 2.0f * (1.0f - k[balance])), metalShare = std::min (1.0f, 2.0f * k[balance]);
    const float mixed = rest + out[bassDrum] * bassShare + (out[cymbal1] + out[hiHat]) * metalShare;

    // ---- The preamp's two transistors round loud peaks a little; then the pedal
    float sound = std::tanh (1.1f * mixed);
    const float wet = pedalOn.next (settings.distortionOn);
    if (wet > 0.0f)
        sound += wet * (0.9f * k[distortionLevel] * pedal.process (sound, k[distortion], k[tone]) - sound);

    const float mix = softClip (centre.process (sound) * k[volume] * 1.6f);
    bay.write (outMix, 5.0f * mix);
    return mix;
}
} // namespace omega::minipops7
