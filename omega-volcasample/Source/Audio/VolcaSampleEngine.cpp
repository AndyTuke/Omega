#include "Audio/VolcaSampleEngine.h"

#include <Audio/Saturation.h>

namespace omega::volcasample
{
namespace
{
constexpr int voiceA = 8, voiceB = 9; // of these two parts only one sounds at a time

// The converter: 16 bits, and a ceiling that ten loud parts can reach.
float converted (float v) noexcept { return std::round (softClip (0.5f * v, 0.8f) * 32767.0f) * (1.0f / 32767.0f); }
} // namespace

PatchBay VolcaSampleEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaSampleEngine::VolcaSampleEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    prepare (sampleRate);
}

void VolcaSampleEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    converter.prepare (machineRate, sampleRate);
    apart.prepare (sampleRate);
    inside.prepare (machineRate);
    partConverter.prepare (machineRate, sampleRate);
    isolator.prepare (sampleRate);
    tank.prepare();
    glide = (float) (1.0 - std::exp (-1.0 / (0.004 * machineRate)));
    for (auto& p : parts)
    {
        p.voice.prepare();
        p.heard.prepare (machineRate);
        p.sent.prepare (machineRate);
    }
    bay.clear();
    sequence.prepare (sampleRate);
    takeKnobs();
    for (auto& p : parts)
        p.now = p.from;
}

void VolcaSampleEngine::setSample (int place, std::span<const std::int16_t> data) noexcept
{
    for (auto& p : parts)
        if (p.place == place)
            p.voice.letGo();
    samples[(size_t) place] = data;
}

void VolcaSampleEngine::setSettings (const Settings& s)
{
    settings = s;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);

    // The song without the places left out of it.
    std::array<int, numSongPlaces> order {};
    size_t count = 0;
    if (s.song >= 0)
        for (const int which : sounds.song (s.song))
            if (which >= 0)
                order[count++] = which;
    sequencer().setSong ({ order.data(), count });

    sequence.setSettings ({ s.run, s.hostSync, s.recording && s.song < 0, s.syncEverySecondStep, 0.5f * s.knobs[swing] });
    if (! sequence.isRunning())
        sequenceNow = currentSequence();
    takeKnobs();
}

// Every knob the sequence does not hold on this step is where the panel has it.
void VolcaSampleEngine::takeKnobs() noexcept
{
    const auto& moves = sequence.motions();
    for (int i = 0; i < numParts; ++i)
        for (int k = 0; k < numPartKnobs; ++k)
        {
            auto& p = parts[(size_t) i];
            const bool isHeld = moves.holds (i, k);
            p.from[(size_t) k] = isHeld ? partKnobs[k].fromShare (moves.from (i, k)) : sounds.knob (sequenceNow, i, k);
            p.to[(size_t) k] = isHeld ? partKnobs[k].fromShare (moves.to (i, k)) : p.from[(size_t) k];
        }
}

void VolcaSampleEngine::turn (int part, int knob, float value) noexcept
{
    const int now = currentSequence();
    sounds.setKnob (now, part, knob, value);
    sequence.turn (part, knob, partKnobs[knob].toShare (value));
    auto& p = parts[(size_t) part];
    p.from[(size_t) knob] = p.to[(size_t) knob] = sounds.knob (now, part, knob);
}

void VolcaSampleEngine::strike (int part) noexcept
{
    auto& p = parts[(size_t) part];
    if (part == voiceA) parts[voiceB].voice.stop();
    if (part == voiceB) parts[voiceA].voice.stop();
    p.now = p.from;
    p.place = sounds.sample (sequenceNow, part);
    p.voice.strike (samples[(size_t) p.place], p.now, sounds.isOn (sequenceNow, part, reverse), sounds.isOn (sequenceNow, part, loop));

    // Eight can sound; the one that has lasted longest gives way.
    int sounding = 0, oldest = -1;
    for (int i = 0; i < numParts; ++i)
        if (const auto& v = parts[(size_t) i].voice; v.isSounding())
        {
            ++sounding;
            if (i != part && (oldest < 0 || v.samplesPlayed() > parts[(size_t) oldest].voice.samplesPlayed()))
                oldest = i;
        }
    if (sounding > polyphony)
        parts[(size_t) oldest].voice.stop();
}

void VolcaSampleEngine::play (int part) noexcept
{
    if (part < 0 || part >= numParts)
        return;
    strike (part);
    sequence.record (part);
}

void VolcaSampleEngine::stopLoops() noexcept
{
    for (auto& p : parts)
        if (p.voice.isEndless())
            p.voice.stop();
}

// One sample at the machine's own rate.
std::array<float, 2> VolcaSampleEngine::machineTick() noexcept
{
    const float through = sequence.throughStep();
    StereoSample dry, wet;
    float toTank = 0.0f;
    for (int i = 0; i < numParts; ++i)
    {
        auto& p = parts[(size_t) i];
        for (const int k : glided)
        {
            const auto at = (size_t) k;
            p.now[at] += glide * (p.from[at] + through * (p.to[at] - p.from[at]) - p.now[at]);
        }
        for (const int k : { (int) start, (int) length, (int) pitchAmount, (int) pitchAttack, (int) pitchDecay, (int) ampAttack, (int) ampDecay })
            p.now[(size_t) k] = p.from[(size_t) k];
        const float heard = p.heard.next ((settings.muted >> i & 1u) == 0), sent = p.sent.next (sounds.isOn (sequenceNow, i, reverb));
        const auto s = inside.split (i, p.voice.next (p.now) * heard);
        dry = { dry.left + (1.0f - sent) * s.left, dry.right + (1.0f - sent) * s.right };
        wet = { wet.left + sent * s.left, wet.right + sent * s.right };
        toTank += sent * (s.left + s.right);
    }
    // REVERB MIX: the parts sent there alone, then both, then the tank alone.
    const float mix = knobs[reverbMix], direct = std::min (1.0f, 2.0f - 2.0f * mix), tanks = std::min (1.0f, 2.0f * mix);
    const auto ringing = tank.next (toTank);
    return { converted (dry.left + direct * wet.left + tanks * ringing.left), converted (dry.right + direct * wet.right + tanks * ringing.right) };
}

StereoSample VolcaSampleEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- Time
    if (sequence.tick ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
    {
        sequenceNow = sequencer().playingPattern();
        takeKnobs();
        for (int i = 0; i < numParts; ++i)
            if (sequence.hits().has (i))
                strike (i);
    }
    if (sequence.hasStopped())
        stopLoops();
    bay.write (outSync, sequence.syncOutVolts());

    // ---- Sound
    inside.setTaken (apart.getTaken());
    while (converter.needsInput())
    {
        converter.push (machineTick());
        inside.finish (1.0f);
        for (int i = 0; i < numParts; ++i)
        {
            const auto s = inside.sound (i);
            partsNow[(size_t) (2 * i)] = converted (s.left);
            partsNow[(size_t) (2 * i + 1)] = converted (s.right);
        }
        partConverter.push (partsNow);
    }
    const auto made = converter.next();
    const auto toned = isolator.next ({ made[0], made[1] }, k[bass], k[treble]);
    const float loud = 2.4f * k[volume] * k[volume];
    if (inside.isActive())
    {
        const auto all = partConverter.next();
        for (int i = 0; i < numParts; ++i)
            apart.set (i, StereoSample { all[(size_t) (2 * i)], all[(size_t) (2 * i + 1)] } * loud);
    }
    else
        partConverter.skip();
    const StereoSample out { softClip (loud * toned.left), softClip (loud * toned.right) };
    bay.write (outMix, 5.0f * out.mono());
    return out;
}
} // namespace omega::volcasample
