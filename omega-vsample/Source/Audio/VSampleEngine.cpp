#include "Audio/VSampleEngine.h"

#include <Audio/Saturation.h>

namespace omega::vsample
{
namespace
{
constexpr int voiceA = 8, voiceB = 9; // of these two parts only one sounds at a time

// The converter: 16 bits, and a ceiling that ten loud parts can reach.
float converted (float v) noexcept { return std::round (softClip (0.5f * v, 0.8f) * 32767.0f) * (1.0f / 32767.0f); }
} // namespace

PatchBay VSampleEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VSampleEngine::VSampleEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    prepare (sampleRate);
}

void VSampleEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    converter.prepare (machineRate, sampleRate);
    isolator.prepare (sampleRate);
    tank.prepare();
    glide = (float) (1.0 - std::exp (-1.0 / (0.004 * machineRate)));
    for (auto& p : parts)
    {
        p.voice.prepare();
        p.heard.prepare (machineRate);
        p.sent.prepare (machineRate);
        p.moved = 0;
        p.toWrite = {};
    }
    bay.clear();
    player.prepare (sampleRate);
    syncEdge.reset();
    stepEdge.reset();
    syncSteps.prepare (sampleRate);
    stepNow = -1;
    syncOut = sinceStep = 0;
    stepLength = (int) (0.12 * sampleRate);
    stepsCounted = 0;
    takeKnobs();
    for (auto& p : parts)
        p.now = p.from;
}

void VSampleEngine::setSample (int place, std::span<const std::int16_t> data) noexcept
{
    for (auto& p : parts)
        if (p.place == place)
            p.voice.letGo();
    samples[(size_t) place] = data;
}

void VSampleEngine::setSettings (const Settings& s)
{
    settings = s;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);

    // The song without the places left out of it.
    std::array<int, numSongPlaces> order {};
    size_t count = 0;
    if (s.song >= 0)
        for (const int sequence : sounds.song (s.song))
            if (sequence >= 0)
                order[count++] = sequence;
    sequencer().setSong ({ order.data(), count });

    player.setSettings ({ s.run, s.hostSync, 0.5f * s.knobs[swing], 0 });
    if (! s.recording)
        for (auto& p : parts)
            p.toWrite = {};
    takeKnobs();
}

// Every knob the sequence does not hold on this step is where the panel has it.
void VSampleEngine::takeKnobs() noexcept
{
    if (! player.isRunning())
    {
        const int now = currentSequence();
        sequenceNow = now;
        for (auto& p : parts)
            p.moved = 0;
    }
    for (int i = 0; i < numParts; ++i)
        for (int k = 0; k < numPartKnobs; ++k)
            if ((parts[(size_t) i].moved >> k & 1u) == 0)
                parts[(size_t) i].from[(size_t) k] = parts[(size_t) i].to[(size_t) k] = sounds.knob (sequenceNow, i, k);
}

void VSampleEngine::takeStep (int step) noexcept
{
    sequenceNow = sequencer().playingPattern();
    stepNow = step % stepCount;
    for (int i = 0; i < numParts; ++i)
    {
        auto& p = parts[(size_t) i];
        p.moved = 0;
        if (! sounds.isOn (sequenceNow, i, motion))
            continue;
        for (int k = 0; k < numPartKnobs; ++k)
        {
            const auto held = sounds.move (sequenceNow, i, k, stepNow);
            if (held == 0 || p.toWrite[(size_t) k] > 0)
                continue;
            p.moved |= 1u << k;
            const auto& spec = partKnobs[k];
            p.from[(size_t) k] = p.to[(size_t) k] = spec.fromShare (PartSound::shareOf (held));
            if (const int end = endLaneOf (k); end >= 0)
                if (const auto until = sounds.move (sequenceNow, i, end, stepNow); until != 0)
                    p.to[(size_t) k] = spec.fromShare (PartSound::shareOf (until));
        }
    }
    takeKnobs();
}

// Knobs turned while recording: where they are at the start of a step and, for those that can move within it, at its end.
void VSampleEngine::writeMotion (int step) noexcept
{
    const bool isAnother = sequencer().playingPattern() != sequenceNow; // the next sequence has begun: this one's writing ends
    for (int i = 0; i < numParts; ++i)
        for (int k = 0; k < numPartKnobs; ++k)
        {
            auto& left = parts[(size_t) i].toWrite[(size_t) k];
            if (left == 0)
                continue;
            const auto value = PartSound::stored (partKnobs[k].toShare (sounds.knob (sequenceNow, i, k)));
            if (const int end = endLaneOf (k); end >= 0)
                sounds.setMove (sequenceNow, i, end, stepNow, value);
            if (left = isAnother ? 0 : left - 1; left > 0)
                sounds.setMove (sequenceNow, i, k, step % stepCount, value);
        }
}

void VSampleEngine::turn (int part, int knob, float value) noexcept
{
    const int sequence = currentSequence();
    sounds.setKnob (sequence, part, knob, value);
    auto& p = parts[(size_t) part];
    p.moved &= ~(1u << knob);
    p.from[(size_t) knob] = p.to[(size_t) knob] = sounds.knob (sequence, part, knob);
    if (settings.recording && player.isRunning() && stepNow >= 0 && settings.song < 0)
    {
        if (auto& left = p.toWrite[(size_t) knob]; left == 0)
            left = sequencer().stepsPlayed (sequence); // once round
        const auto now = PartSound::stored (partKnobs[knob].toShare (value));
        sounds.setMove (sequence, part, knob, stepNow, now);
        if (const int end = endLaneOf (knob); end >= 0)
            sounds.setMove (sequence, part, end, stepNow, now);
        sounds.setSwitch (sequence, part, motion, true);
    }
}

void VSampleEngine::strike (int part) noexcept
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

void VSampleEngine::play (int part) noexcept
{
    if (part < 0 || part >= numParts)
        return;
    strike (part);
    if (settings.recording && settings.song < 0)
        if (const int step = player.stepForHit (part); step >= 0)
            sequencer().setHit (sequencer().playingPattern(), part, step, true);
}

void VSampleEngine::stopLoops() noexcept
{
    for (auto& p : parts)
        if (p.voice.isEndless())
            p.voice.stop();
}

// One sample at the machine's own rate.
std::array<float, 2> VSampleEngine::machineTick() noexcept
{
    const float through = std::min (1.0f, (float) std::max (0, sinceStep) / (float) stepLength);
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
        const auto s = p.voice.next (p.now) * heard;
        dry = { dry.left + (1.0f - sent) * s.left, dry.right + (1.0f - sent) * s.right };
        wet = { wet.left + sent * s.left, wet.right + sent * s.right };
        toTank += sent * (s.left + s.right);
    }
    // REVERB MIX: the parts sent there alone, then both, then the tank alone.
    const float mix = knobs[reverbMix], direct = std::min (1.0f, 2.0f - 2.0f * mix), tanks = std::min (1.0f, 2.0f * mix);
    const auto ringing = tank.next (toTank);
    return { converted (dry.left + direct * wet.left + tanks * ringing.left), converted (dry.right + direct * wet.right + tanks * ringing.right) };
}

StereoSample VSampleEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- Time
    const bool cabled = bay.isCabled (inSync), wasRunning = player.isRunning();
    const float steps = syncSteps.next (syncEdge.process (bay.read (inSync)), settings.syncEverySecondStep ? 2.0 : 1.0, clockHighVolts);
    sinceStep = std::min (sinceStep + 1, 1 << 28);
    if (player.next ((double) k[tempo], cabled, steps))
    {
        const auto& hits = player.hits();
        writeMotion (hits.step);
        takeStep (hits.step);
        sinceStep = 0;
        stepLength = std::max (1, player.currentStepSamples());
        for (int i = 0; i < numParts; ++i)
            if (hits.has (i))
                strike (i);
    }
    if (wasRunning && ! player.isRunning())
    {
        stopLoops();
        stepNow = -1;
        for (auto& p : parts)
            p.toWrite = {};
    }

    // SYNC OUT is straight, without the swing.
    if (! player.isRunning())
        stepsCounted = 0;
    if (stepEdge.process (player.isClockHigh() ? clockHighVolts : 0.0f))
        if (! settings.syncEverySecondStep || stepsCounted++ % 2 == 0)
            syncOut = (int) (0.015 * sampleRate);
    syncOut = std::max (0, syncOut - 1);
    bay.write (outSync, syncOut > 0 ? clockHighVolts : 0.0f);

    // ---- Sound
    while (converter.needsInput())
        converter.push (machineTick());
    const auto made = converter.next();
    const auto apart = isolator.next ({ made[0], made[1] }, k[bass], k[treble]);
    const float loud = 2.4f * k[volume] * k[volume];
    const StereoSample out { softClip (loud * apart.left), softClip (loud * apart.right) };
    bay.write (outMix, 5.0f * out.mono());
    return out;
}
} // namespace omega::vsample
