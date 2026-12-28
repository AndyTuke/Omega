#include "Audio/Effects/Reverb.h"

#if defined (_MSC_VER)
 #pragma warning(push, 0)
 #pragma warning(disable : 4244 4305 4459 4702)
#endif
#include <signalsmith-basics/reverb.h>
#if defined (_MSC_VER)
 #pragma warning(pop)
#endif

namespace omega
{
struct Reverb::Network
{
    signalsmith::basics::ReverbFloat reverb;
};

Reverb::Settings Reverb::startingSettings (int type) noexcept
{
    switch (type)
    {
        case room: return { room, 0.25f, 0.6f, 5.0f, 0.6f, 0.6f, 0.10f, 0.0f };
        case plate: return { plate, 0.45f, 1.8f, 10.0f, 0.9f, 0.5f, 0.30f, 0.0f };
        case spring: return { spring, 0.5f, 2.0f, 0.0f, 0.6f, 0.4f, 0.0f, 0.0f };
        default: return { hall, 0.75f, 2.5f, 25.0f, 0.8f, 0.3f, 0.15f, 0.0f };
    }
}

Reverb::Reverb() : network (std::make_unique<Network>()) {}
Reverb::~Reverb() = default;

void Reverb::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;
    maxBlock = std::max (1, maxBlockSize);
    network->reverb.configure (sampleRate, (size_t) maxBlock, 2);
    theSpring.prepare (sampleRate);
    for (auto& e : early)
        e.assign ((size_t) (0.1 * sampleRate) + 4, 0.0f);
    preDelay.prepare (sampleRate, 0.05);
    dirt.prepare (sampleRate, 0.02);
    fade.prepare (sampleRate, 0.01);
    entry.prepare (sampleRate, 0.01);
    reset();
}

void Reverb::reset() noexcept
{
    clearNetwork();
    theSpring.reset();
    for (auto& e : early)
        std::fill (e.begin(), e.end(), 0.0f);
    write = 0;
    started = false;
    snapNext = true;
}

void Reverb::clearNetwork() noexcept
{
    network->reverb.reset();
    snapNext = true;
}

void Reverb::set (const Settings& s) noexcept
{
    settings = s;
    wanted = std::clamp (s.type, 0, numTypes - 1);
    const float inSamples = std::clamp (s.preDelayMs, 0.0f, 100.0f) * 0.001f * (float) sampleRate;
    preDelay.setTarget (inSamples);
    dirt.setTarget (s.dirt);
    if (! std::exchange (started, true))
    {
        active = wanted;
        fade.prepare (sampleRate, 0.01);
        preDelay.snapTo (inSamples);
        dirt.snapTo (s.dirt);
    }
    theSpring.set ({ s.decay, 1.0f - s.damp, s.diffusion, 1.0f - s.size });
}

void Reverb::process (float* left, float* right, int numSamples) noexcept
{
    for (int at = 0; at < numSamples;)
    {
        // Short pieces while one type gives way to another, so the change comes within the fade.
        const int n = std::min (numSamples - at, active != wanted ? std::min (32, maxBlock) : maxBlock);
        processPiece (left + at, right + at, n);
        at += n;
        if (active != wanted && fade.isOff())
        {
            if (wanted == spring)
                theSpring.reset();
            else
                clearNetwork();
            active = wanted;
            entry.startFromOff();
            set (settings);
        }
    }
}

void Reverb::processPiece (float* left, float* right, int numSamples) noexcept
{
    // Pre-delay, then dirt.
    const int size = (int) early[0].size();
    for (int i = 0; i < numSamples; ++i)
    {
        early[0][(size_t) write] = left[i];
        early[1][(size_t) write] = right[i];
        const float d = std::clamp (preDelay.next(), 0.0f, (float) (size - 2));
        const int whole = (int) d;
        const float part = d - (float) whole;
        const auto at = [&] (const std::vector<float>& e, int age) { const int k = write - age; return e[(size_t) (k < 0 ? k + size : k)]; };
        const float drive = dirt.next(), gain = 1.0f + drive * 4.0f, in = entry.next (true);
        int side = 0;
        for (float* out : { left, right })
        {
            const auto& e = early[side++];
            const float x = at (e, whole) + part * (at (e, whole + 1) - at (e, whole));
            out[i] = in * (drive < 1.0e-4f ? x : x + (std::tanh (x * gain) / gain - x) * drive);
        }
        if (++write >= size)
            write = 0;
    }

    if (active == spring)
        for (int i = 0; i < numSamples; ++i)
            theSpring.tick (0.5f * (left[i] + right[i]), left[i], right[i]);
    else
    {
        // The network takes new values once a piece and glides over it. Size and decay move the echoes, so they come a
        // little at a time, or a short piece would jump.
        const float roomMs = 10.0f + settings.size * 190.0f;
        const float share = snapNext ? 1.0f : 1.0f - std::exp (-(float) numSamples / (0.1f * (float) sampleRate));
        snapNext = false;
        roomNow += (std::abs (roomMs - roomNow) < 0.05f ? 1.0f : share) * (roomMs - roomNow);
        decayNow += share * (settings.decay - decayNow);
        auto& r = network->reverb;
        r.dry = 0.0;
        r.wet = 1.0;
        r.roomMs = roomNow;
        r.rt20 = decayNow / 3.0f;
        r.early = settings.diffusion * 2.5f;
        r.highDampRate = 1.0f + settings.damp * 8.0f;
        r.lowDampRate = 1.0f + settings.damp * 1.5f;
        r.detune = settings.mod * 30.0f;
        static constexpr double cuts[][2] = { { 100.0, 8000.0 }, { 60.0, 12000.0 }, { 150.0, 10000.0 } };
        r.lowCutHz = cuts[active][0];
        r.highCutHz = cuts[active][1];
        float* sides[] = { left, right };
        r.process (sides, sides, (size_t) numSamples);
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const float level = fade.next (active == wanted);
        left[i] *= level;
        right[i] *= level;
    }
}
} // namespace omega
