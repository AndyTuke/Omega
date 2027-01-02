#include "Audio/VolcaBeatsEngine.h"

#include "Audio/VolcaBeatsRecordings.h"

#include <Audio/Saturation.h>

namespace omega::volcabeats
{
namespace
{
constexpr float softest = 0.02f; // a stutter ends below this

// What brings each part to the same loudness with its level knob at the same place.
constexpr std::array<float, numParts> balance { 1.25f, 1.15f, 1.05f, 1.05f, 0.42f, 0.38f, 1.0f, 0.75f, 0.8f, 0.75f };
} // namespace

PatchBay VolcaBeatsEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaBeatsEngine::VolcaBeatsEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    settings.speeds.fill (0.5f);
    settings.times.fill (0.5f);
    for (int i = 0; i < numRecorded; ++i)
        recordings[(size_t) i] = recording (i);
    prepare (sampleRate);
}

void VolcaBeatsEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);
    kickDrum.prepare (sampleRate);
    snareDrum.prepare (sampleRate);
    for (auto& t : toms)
        t.prepare (sampleRate);
    hats.prepare (sampleRate);
    for (auto& r : recorded)
        r.prepare (sampleRate);
    for (auto& h : heard)
        h.prepare (sampleRate);
    noise.prepare (sampleRate);
    bay.clear();
    sequence.prepare (sampleRate);
    stopStutter();
    struck = 0;
}

void VolcaBeatsEngine::setSettings (const Settings& s) noexcept
{
    settings = s;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (s.steps);
}

float VolcaBeatsEngine::knobOf (int part, int which) const noexcept
{
    const int whose = settings.stutterAll ? allParts : part;
    return sequence.knob (whose, which, (which == stutterTime ? settings.times : settings.depths)[(size_t) whose]);
}

void VolcaBeatsEngine::hit (int part, float strength) noexcept
{
    const auto& k = settings.knobs;
    switch (part)
    {
        case kick:      kickDrum.hit (strength, k[kickPitch]); break;
        case snare:     snareDrum.hit (strength, k[snarePitch]); break;
        case loTom:     toms[0].hit (strength, k[loPitch]); break;
        case hiTom:     toms[1].hit (strength, k[hiPitch]); break;
        case closedHat: hats.hitClosed (strength); break;
        case openHat:   hats.hitOpen (strength); break;
        default:        recorded[(size_t) (part - clap)].hit (recordings[(size_t) (part - clap)], strength); break;
    }
}

void VolcaBeatsEngine::strike (int part, float strength) noexcept
{
    hit (part, strength);
    struck |= 1u << part;
    const float next = strength * stutterKeeps (knobOf (part, stutterDepth));
    echoes[(size_t) part] = next < softest ? Echo {} : Echo { next, std::max (1, (int) (stutterSeconds (knobOf (part, stutterTime)) * sampleRate)) };
}

// The hits that follow one another by themselves. Its two knobs are heard at the next of them.
void VolcaBeatsEngine::stutter() noexcept
{
    for (int i = 0; i < numParts; ++i)
        if (auto& e = echoes[(size_t) i]; e.left > 0 && --e.left == 0)
            strike (i, e.level);
}

void VolcaBeatsEngine::play (int part, float strength) noexcept
{
    if (part < 0 || part >= numParts)
        return;
    strike (part, strength);
    sequence.record (part);
}

float VolcaBeatsEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- Time
    if (sequence.tick ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
        for (int i = 0; i < numParts; ++i)
            if (sequence.hits().has (i))
                strike (i, 1.0f);
    if (sequence.hasStopped())
        stopStutter();
    stutter();
    bay.write (outSync, sequence.syncOutVolts());

    // ---- Sound
    const float hiss = noise.next();
    std::array<float, numParts> voices {};
    voices[kick] = kickDrum.next (k[click], k[kickPitch], k[kickDecay]);
    voices[snare] = snareDrum.next (hiss, k[snappy], k[snarePitch], k[snareDecay]);
    voices[loTom] = toms[0].next (k[loPitch], k[tomDecay]);
    voices[hiTom] = toms[1].next (k[hiPitch], k[tomDecay]);
    const auto plates = hats.next (k[closedDecay], k[openDecay], k[grain]);
    voices[closedHat] = plates.closed;
    voices[openHat] = plates.open;
    for (int i = 0; i < numRecorded; ++i)
        voices[(size_t) (clap + i)] = recorded[(size_t) i].next (speedOf (sequence.knob (clap + i, speed, settings.speeds[(size_t) i])));

    float sum = 0.0f;
    for (size_t i = 0; i < voices.size(); ++i)
    {
        const float level = k[(size_t) firstLevel + i];
        sum += apart.split ((int) i, voices[i] * balance[i] * level * level * heard[i].next ((settings.muted >> i & 1u) == 0));
    }
    apart.finish (2.4f * k[volume] * k[volume]);
    const float out = softClip (2.4f * k[volume] * k[volume] * softClip (sum, 0.8f));
    bay.write (outMix, 5.0f * out);
    return out;
}
} // namespace omega::volcabeats
