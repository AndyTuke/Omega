#include "Audio/VolcaDrumEngine.h"

#include <Audio/Saturation.h>

namespace omega::volcadrum
{
namespace
{
constexpr std::size_t volumeKnob = numParts * numPartKnobs;
constexpr float plain = 0.62f;                            // how hard a step without an accent is struck
constexpr std::uint32_t chanceOfStep = 1;                 // what the luck is for

std::array<float, numParts * numPartKnobs + 1> glidingKnobs (const Settings& s) noexcept
{
    std::array<float, numParts * numPartKnobs + 1> all {};
    for (int p = 0; p < numParts; ++p)
        std::copy (s.parts[(size_t) p].begin(), s.parts[(size_t) p].end(), all.begin() + p * numPartKnobs);
    all[volumeKnob] = s.volume;
    return all;
}

template <std::size_t... I>
std::array<Layer, sizeof...(I)> makeLayers (std::index_sequence<I...>) { return { Layer { 0x51A3u + 7919u * (std::uint32_t) I }... }; }
} // namespace

void Settings::setKit (const Kit& kit) noexcept
{
    for (int i = 0; i < numLayers; ++i)
    {
        const auto from = kit.begin() + layerPlace (i);
        sounds[(size_t) i] = std::clamp ((int) std::lround (*from), 0, numSounds - 1);
        std::copy_n (from + 1, numLayerKnobs, layers[(size_t) i].begin());
    }
    inSemitones = choked = 0;
    for (int p = 0; p < numParts; ++p)
    {
        std::copy_n (kit.begin() + partPlace (p, 0), numPartKnobs, parts[(size_t) p].begin());
        sends[(size_t) p] = kit[(size_t) (p * partSize + sendPlace)];
        inSemitones |= kit[(size_t) semitonesPlace (p)] > 0.5f ? 1u << p : 0u;
        choked |= kit[(size_t) chokePlace (p)] > 0.5f ? 1u << p : 0u;
    }
    std::copy_n (kit.begin() + wavePlace (0), numWaveKnobs, wave.begin());
    isString = kit[(size_t) modelPlace] > 0.5f;
}

PatchBay VolcaDrumEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaDrumEngine::VolcaDrumEngine() : bay (makePatchBay()), layers (makeLayers (std::make_index_sequence<numLayers>()))
{

    // The layers are voices of the sequencer that go with the steps of their part.
    std::vector<int> parts;
    for (int i = 0; i < numLayers; ++i)
        parts.push_back (i % numParts);
    sequence.setPartsOfVoices (std::move (parts));
    prepare (sampleRate);
}

void VolcaDrumEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    readEvery = std::max (1, (int) std::lround (sampleRate / 12000.0));
    untilRead = 0;
    for (auto& l : layers)
        l.prepare (sampleRate);
    for (auto& h : heard)
        h.prepare (sampleRate);
    for (size_t i = 0; i < sends.size(); ++i)
    {
        sends[i].prepare (sampleRate);
        sends[i].snapTo (settings.sends[i]);
    }
    knobs.prepare (sampleRate, glidingKnobs (settings));
    apart.prepare (sampleRate);
    guide.prepare (sampleRate);
    bay.clear();
    sequence.prepare (sampleRate);
    rolls = {};
    struck = 0;
}

void VolcaDrumEngine::setSettings (const Settings& s) noexcept
{
    settings = s;
    knobs.setTargets (glidingKnobs (s));
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (s.steps);
}

// The knobs the sequence may hold, and what comes of them.
void VolcaDrumEngine::readKnobs() noexcept
{
    untilRead = readEvery;
    for (int i = 0; i < numLayers; ++i)
    {
        const auto l = (size_t) i;
        for (int k = 0; k < numLayerKnobs; ++k)
            layerNow[l][(size_t) k] = sequence.knob (i, k, settings.layers[l][(size_t) k]);
        const float semitone = semitoneOf (layerNow[l][pitch]);
        semitones[l] = (settings.inSemitones >> i % numParts & 1u) != 0 ? std::round (semitone) : semitone;
    }
    for (int p = 0; p < numParts; ++p)
        sends[(size_t) p].setTarget (sequence.knob (p, send, settings.sends[(size_t) p]));
    const auto wave = [this] (int k) { return sequence.knob (waveVoice, k, settings.wave[(size_t) k]); };
    guide.set (settings.isString, wave (waveDecay), wave (waveBody), wave (waveTune));
}

// Of the parts that choke one another only the first plays, and it silences the others.
void VolcaDrumEngine::strike (std::uint32_t parts, const std::array<float, numParts>& strengths) noexcept
{
    if (const auto choking = parts & settings.choked; choking != 0)
    {
        const auto first = choking & (~choking + 1);
        const auto silenced = settings.choked & ~first;
        parts &= ~silenced;
        for (int i = 0; i < numLayers; ++i)
            if ((silenced >> i % numParts & 1u) != 0)
                layers[(size_t) i].cut();
        for (int p = 0; p < numParts; ++p)
            if ((silenced >> p & 1u) != 0)
                rolls[(size_t) p] = {};
    }
    for (int p = 0; p < numParts; ++p)
        if ((parts >> p & 1u) != 0)
            for (const int l : { layerOf (p, 0), layerOf (p, 1) })
                layers[(size_t) l].hit (strengths[(size_t) p], settings.sounds[(size_t) l]);
    struck |= parts;
}

void VolcaDrumEngine::play (int part, float strength) noexcept
{
    if (part < 0 || part >= numParts)
        return;
    std::array<float, numParts> strengths {};
    strengths[(size_t) part] = strength;
    rolls[(size_t) part] = {};
    strike (1u << part, strengths);
    sequence.record (part);
}

void VolcaDrumEngine::silence() noexcept
{
    rolls = {};
    for (auto& l : layers)
        l.cut();
}

// What the sequence has on the step that begins.
void VolcaDrumEngine::playStep() noexcept
{
    const auto& steps = std::as_const (sequence).patterns();
    const int pattern = steps.playingPattern();
    std::array<float, numParts> strengths {};
    std::uint32_t parts = 0;
    for (int p = 0; p < numParts; ++p)
    {
        const int place = steps.placeNow (p);
        rolls[(size_t) p] = {};
        if (! sequence.hits().has (p))
            continue;
        const auto written = [&] (int what) { return sequence.motion().move (pattern, p, what, place); };
        if (const auto odds = written (chance); odds != 0 && luck (steps.timesRound() * stepCount + place, p, chanceOfStep) >= shareOfMotion (odds))
            continue;
        const auto stressed = written (stress);
        strengths[(size_t) p] = plain + (stressed != 0 ? (1.0f - plain) * (0.2f + 0.8f * shareOfMotion (stressed)) : 0.0f);
        parts |= 1u << p;
        if (const auto cut = written (slices); cut != 0)
        {
            const int count = slicesOf (shareOfMotion (cut)), every = std::max (1, sequence.stepSamples() / count);
            rolls[(size_t) p] = { count - 1, every, every + 1, strengths[(size_t) p] };
        }
    }
    strike (parts, strengths);
}

float VolcaDrumEngine::shaped (float x, const float* k) noexcept
{
    if (const float b = k[bit]; b > 0.0005f)
    {
        const float steps = std::exp2 (15.0f * std::pow (1.0f - b, 1.4f));
        x = std::round (x * steps) / steps;
    }
    if (const float f = k[fold]; f > 0.0005f) // past its top the wave turns back on itself
    {
        const float folded = std::sin (1.5707963f * (1.0f + 7.0f * f * f) * x);
        x += std::min (1.0f, 10.0f * f) * (folded - x);
    }
    if (const float d = k[drive]; d > 0.0005f)
    {
        const float push = 1.0f + 30.0f * d * d;
        x += std::min (1.0f, 10.0f * d) * (std::tanh (push * x) * (1.0f - 0.35f * d) - x);
    }
    return 2.0f * k[gain] * k[gain] * x;
}

StereoSample VolcaDrumEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- Time
    const bool begins = sequence.tick ((double) settings.tempo, bay.isCabled (inSync), bay.read (inSync));
    if (begins || --untilRead <= 0)
        readKnobs();
    if (begins)
        playStep();
    if (sequence.hasStopped())
        rolls = {};
    for (int p = 0; p < numParts; ++p)
        if (auto& r = rolls[(size_t) p]; r.left > 0 && --r.until <= 0)
        {
            r.until = r.every;
            --r.left;
            std::array<float, numParts> strengths {};
            strengths[(size_t) p] = r.strength;
            strike (1u << p, strengths);
        }
    bay.write (outSync, sequence.syncOutVolts());

    // ---- Sound
    StereoSample sum;
    float toGuide = 0.0f;
    for (int p = 0; p < numParts; ++p)
    {
        const auto i = (size_t) p;
        const float open = heard[i].next ((settings.muted >> p & 1u) == 0), away = sends[i].next();
        auto &first = layers[(size_t) layerOf (p, 0)], &second = layers[(size_t) layerOf (p, 1)];
        if (first.isIdle() && second.isIdle())
            continue;
        const auto* mine = k.data() + p * numPartKnobs;
        const auto l1 = (size_t) layerOf (p, 0), l2 = (size_t) layerOf (p, 1);
        const float both = first.next (layerNow[l1], semitones[l1], settings.sounds[l1]) * mine[firstLevel] * mine[firstLevel]
                         + second.next (layerNow[l2], semitones[l2], settings.sounds[l2]) * mine[secondLevel] * mine[secondLevel];
        const float s = open * shaped (both, mine);
        const float side = 1.5707963f * mine[pan]; // as loud wherever it is, and in the middle as it came
        const float left = 1.4142136f * std::cos (side), right = 1.4142136f * std::sin (side);
        const auto mixed = apart.split (p, { left * s, right * s });
        toGuide += apart.shareInMix (p) * s * away * away; // one with an output of its own goes there dry
        sum.left += mixed.left;
        sum.right += mixed.right;
    }
    const float rung = 1.4f * guide.next (toGuide), v = 2.4f * k[volumeKnob] * k[volumeKnob];
    apart.finish (0.7f * v);
    const StereoSample out { softClip (v * softClip (0.7f * (sum.left + rung), 0.8f)), softClip (v * softClip (0.7f * (sum.right + rung), 0.8f)) };
    bay.write (outMix, 5.0f * out.mono());
    return out;
}
} // namespace omega::volcadrum
