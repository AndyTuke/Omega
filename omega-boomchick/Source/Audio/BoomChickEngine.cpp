#include "Audio/BoomChickEngine.h"

#include <Audio/Saturation.h>

namespace omega::boomchick
{
PatchBay BoomChickEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "kick", "KICK OUT", K::audio }, { "snare", "SNARE OUT", K::audio }, { "drum1", "DRUM 1 OUT", K::audio }, { "drum2", "DRUM 2 OUT", K::audio }, { "hats", "HATS OUT", K::audio },
                       { "clockOut", "CLOCK OUT", K::clock }, { "resetOut", "RESET OUT", K::gate }, { "mix", "OUTPUT", K::audio }, { "phones", "PHONES", K::audio } },
                     { { "trigKick", "KICK IN", K::gate }, { "trigSnare", "SNARE IN", K::gate }, { "trigDrum1", "DRUM 1 IN", K::gate }, { "trigDrum2", "DRUM 2 IN", K::gate }, { "trigHats", "HATS IN", K::gate },
                       { "clock", "CLOCK IN", K::clock }, { "reset", "RESET IN", K::gate } });
}

BoomChickEngine::BoomChickEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    prepare (sampleRate);
}

void BoomChickEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);
    kick.prepare (sampleRate);
    snare.prepare (sampleRate);
    for (auto& d : drums)
        d.prepare (sampleRate);
    hats.prepare (sampleRate);
    bay.clear();
    player.prepare (sampleRate);
    gates = {};
    struck = 0;
    clockOut = resetOut = 0;
}

void BoomChickEngine::setSettings (const Settings& s) noexcept
{
    settings = s;
    knobs.setTargets (s.knobs);

    std::array<std::int8_t, songLength> order {};
    const int parts = s.song >= 0 ? kept.songParts (s.song) : 0;
    for (int i = 0; i < parts; ++i)
        order[(size_t) i] = (std::int8_t) kept.part (s.song, i);
    player.setSong ({ order.data(), (size_t) parts }, s.song >= 0 && kept.loops (s.song));

    player.setSettings ({ .run = s.run, .hostSync = s.hostSync, .droppedOut = s.droppedOut,
                          .rolled = s.rollHeld ? kept.rolledTracks.load() : 0u, .liveRolls = kept.rolls.load(),
                          .doubted = s.chanceHeld ? kept.doubtedTracks.load() : 0u, .liveChance = kept.chance.load() });
}

void BoomChickEngine::strike (int track) noexcept
{
    switch (track)
    {
        case kickTrack:   kick.strike(); break;
        case snareTrack:  snare.strike(); break;
        case drum1Track:  drums[0].strike(); break;
        case drum2Track:  drums[1].strike(); break;
        case closedTrack: hats.strike (false, 0.0f); break;
        case openTrack:   hats.strike (true, settings.knobs[openLength]); break;
        default: break;
    }
}

void BoomChickEngine::play (int track) noexcept
{
    if (track < 0 || track >= numTracks)
        return;
    strike (track);
    struck |= 1u << track;
    int step = 0;
    float shift = 0.0f;
    if (settings.recording && player.stepForHit (track, step, shift))
    {
        auto now = sequences().step (Tracks::working, track, step);
        now.on = true;
        now.shift = shift;
        sequences().setStep (Tracks::working, track, step, now);
    }
}

// ROLL and CHANCE held down while recording: the steps that go by keep what is done to them.
void BoomChickEngine::recordHeld() noexcept
{
    if (! settings.recording || player.hasSong() || ! (settings.rollHeld || settings.chanceHeld))
        return;
    for (int t = 0; t < numTracks; ++t)
    {
        const int at = player.playingStep (t);
        if (at < 0 || ! player.startsStep (t))
            continue;
        auto s = sequences().step (Tracks::working, t, at);
        if (settings.rollHeld && (kept.rolledTracks.load() >> t & 1u) != 0)
            s = { true, 0.0f, kept.rolls.load(), s.chance };
        if (settings.chanceHeld && s.on && (kept.doubtedTracks.load() >> t & 1u) != 0)
            s.chance = kept.chance.load();
        sequences().setStep (Tracks::working, t, at, s);
    }
}

float BoomChickEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- Time
    if (gates[inReset].process (bay.read (inReset)))
        player.restart();
    const auto now = player.next ((double) k[tempo], bay.isCabled (inClock), bay.read (inClock)) & ~settings.muted;
    if (player.startsClock())
    {
        clockOut = (int) (0.005 * sampleRate);
        recordHeld();
    }
    if (player.startsRound())
        resetOut = (int) (0.005 * sampleRate);
    for (int t = 0; now >> t != 0; ++t)
        if ((now >> t & 1u) != 0)
            strike (t);
    struck |= now;
    for (int i = inKick; i <= inHats; ++i)
        if (gates[(size_t) i].process (bay.read (i)))
            strike (i); // HATS plays the closed one

    clockOut = std::max (0, clockOut - 1);
    resetOut = std::max (0, resetOut - 1);
    bay.write (outClock, clockOut > 0 ? clockHighVolts : 0.0f);
    bay.write (outReset, resetOut > 0 ? clockHighVolts : 0.0f);

    // ---- Sound
    const auto level = [&k] (int knob) { return k[(size_t) knob] * k[(size_t) knob]; };
    const std::array<float, 5> voices {
        1.1f * level (kickLevel) * kick.next (k[kickPitch], k[kickDrive], k[kickDecay]),
        level (snareLevel) * snare.next (k[snareTone], k[snareNoise], k[snareNoiseDecay]),
        1.2f * level (drum1Level) * drums[0].next (k.data() + drum1FmPitch, settings.waves[0]),
        1.2f * level (drum2Level) * drums[1].next (k.data() + drum2FmPitch, settings.waves[1]),
        level (hatsLevel) * hats.next (k[hatsPitch], k[hatsFilter], k[hatsDecay]) };
    float sum = 0.0f;
    for (size_t i = 0; i < voices.size(); ++i)
    {
        bay.write (outKick + (int) i, 5.0f * softClip (voices[i]));
        sum += apart.split ((int) i, voices[i]);
    }
    apart.finish (0.6f * 3.2f * level (volume));
    const float out = softClip (softClip (0.6f * sum, 0.6f) * 3.2f * level (volume));
    bay.write (outMix, 5.0f * out);
    bay.write (outPhones, 5.0f * out);
    return out;
}
} // namespace omega::boomchick
