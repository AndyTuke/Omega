#include "Audio/Sp12Engine.h"
#include "Audio/Sp12Recordings.h"
#include "Sequencer/Sp12Patterns.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::sp12
{
namespace
{
constexpr float outputGain = 1.3f; // for the family's loudness
constexpr float squared (float v) noexcept { return v * v; }
} // namespace

// ---- Setting up

Sp12Engine::Sp12Engine() : bay (makePatchBay()), notes (startingMemory())
{
    for (int s = 0; s < numSounds; ++s) // makes them all now, off the audio thread
        setSound (s, sp12::recording (s), false);
    kitEdits = 0;
}

void Sp12Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);
    clock.prepare (sampleRate);
    played = -1;
    bay.clear();
    for (int i = 0; i < circuit::numChannels; ++i)
        channels[(std::size_t) i].prepare (sampleRate, i);
    input.prepare (sampleRate);
    centre.prepare (sampleRate);
    click.prepare (sampleRate, 0.0015);
    fullLeft = blinkLeft = beepLeft = 0;
    erasing = held = rolling = 0;
    recordHeld = tapHeld = false;
    freely = Free::no;
    recorder.reset();
    player.start (notes, recording);
}

void Sp12Engine::setSettings (const Settings& s) noexcept
{
    const auto was = std::exchange (settings, s);
    smoothedKnobs.setTargets (settings.knobs);
    clock.setSource (s.hostSync ? StepClock::fromSong : kit.followsMidi != 0 ? StepClock::fromMidi : StepClock::fromClock, 24, true);
    if (const int t = (int) std::lround (10.0f * s.knobs[tempo]); t != tempoSeen)
        segmentTempo = tempoSeen = t;
    if (s.isLoaded)
        return;
    for (int i = 0; i < numSliders; ++i)
        if (const float v = s.knobs[(std::size_t) i]; std::fabs (v - was.knobs[(std::size_t) i]) > 1.0e-5f)
        {
            auto d = desk();
            take (composer.slide (i, v, d));
        }
}

void Sp12Engine::setMemory (const Memory& m) noexcept
{
    notes = m;
    recording = false;
    composer.showFor (desk());
    recorder.reset();
    restart();
    ++edits;
}

void Sp12Engine::setKit (const Kit& k) noexcept
{
    kit = k;
    ++kitEdits;
}

void Sp12Engine::setSound (int place, std::span<const std::int16_t> values, bool isOwn) noexcept
{
    const auto p = (std::size_t) place;
    for (auto& c : channels)
        c.letGo (sounds[p]);
    sounds[p] = values;
    library.lengths[p] = (int) values.size();
    library.own = (library.own & ~(1u << place)) | (isOwn ? 1u << place : 0u);
    if (std::exchange (trimmed[p], false))
    {
        kit.cuts[p] = { 0, (std::uint32_t) values.size(), std::min (kit.cuts[p].loop, (std::uint32_t) values.size()) };
        ++kitEdits;
    }
}

int Sp12Engine::tempoNow() const noexcept
{
    if (settings.hostSync)
        return (int) std::lround (10.0 * hostBpm);
    if (isPlaying() && player.isSong() && player.tempo() > 0.0)
        return (int) std::lround (player.tempo());
    return notes.playsSong != 0 ? notes.currentSong().tempo : segmentTempo;
}

void Sp12Engine::setTempo (int tenths) noexcept
{
    tenths = std::clamp (tenths, slowest, fastest);
    if (notes.playsSong == 0)
    {
        segmentTempo = tenths;
        ++tempoKeys;
    }
    else if (isPlaying() && player.isSong())
        player.useTempo (tenths); // a song's is kept only when it stands still
    else
    {
        notes.currentSong().tempo = (std::uint16_t) tenths;
        ++edits;
    }
}

// ---- Running

void Sp12Engine::restart() noexcept
{
    player.start (notes, recording);
    recorder.reset();
    erasing = 0;
    clock.toStart();
    played = -1;
    clock.source().rejoin(); // following the song, it joins at the song's place
}

void Sp12Engine::stop() noexcept
{
    clock.source().stop();
    recording = false;
    erasing = 0;
    composer.stopped();
    for (auto& c : channels)
        if (c.isEndless())
            c.stop();
}

void Sp12Engine::setRunning (bool on, bool transport) noexcept
{
    const bool was = clock.source().isSwitchedOn() && clock.source().mayPlay();
    const bool fromStart = clock.source().setRunning (on, transport), is = on && transport;
    if (was && ! is)
    {
        recording = false;
        erasing = 0;
        composer.stopped();
    }
    if (fromStart || (is && ! was))
        restart();
}

void Sp12Engine::pressRun (bool together) noexcept
{
    if (composer.isStepping()) // for as long as it is held
    {
        freely = Free::step;
        freePart = 1.0;
        freeTicks = composer.stepTick();
        return;
    }
    if (composer.isMeasuring())
        return measured();
    if (isPlaying())
        return stop();
    if ((together || recordHeld) && notes.playsSong == 0)
        recording = true;
    if (recording)
    {
        notes.current().recorded = 1;
        ++edits;
    }
    composer.started();
    clock.source().stop();
    clock.source().setRunning (true, clock.source().mayPlay());
    restart(); // it always begins at the beginning
}

// SEGMENT LENGTH and RUN/STOP: once to count, once more to say that it is long enough.
void Sp12Engine::measured() noexcept
{
    auto& s = notes.current();
    if (freely != Free::measure)
    {
        freely = Free::measure;
        freePart = 1.0;
        freeTicks = 0;
        composer.count (0);
        return;
    }
    freely = Free::no;
    composer.countOver();
    const auto grid = (std::uint32_t) corrections[notes.correction];
    s.ticks = std::clamp<std::uint32_t> ((freeTicks + grid / 2) / grid * grid, grid, (std::uint32_t) (99 * s.ticksPerBar()));
    s.bars = (std::uint8_t) ((int) s.ticks / s.ticksPerBar());
    s.extraBeats = (std::uint8_t) ((int) s.ticks % s.ticksPerBar() / s.ticksPerMark());
    ++edits;
}

void Sp12Engine::playHits (int segment, std::uint32_t now, bool straight) noexcept
{
    const auto& s = notes.segments[(std::size_t) segment];
    const auto swing = s.swung();
    for (int i = 0, first = notes.firstHit (segment); i < s.count; ++i)
    {
        const auto& h = notes.hits[(std::size_t) (first + i)];
        if ((straight ? h.tick : swing.at (h.tick)) != now || (! straight && recording && recorder.hasSounded (h)))
            continue;
        strike (h.sound, (float) h.velocity / 127.0f, h.tune == middleTune ? -1 : h.tune);
    }
}

void Sp12Engine::playTick() noexcept
{
    player.setRecording (recording);
    if (! player.advance (notes))
    {
        if (player.hasEnded() && clock.source().isSwitchedOn() && ! settings.hostSync && ! isMidiClockActive())
        {
            if (notes.playsSong == 0 || player.tick() == 0)
                beep();
            stop();
        }
        return;
    }
    if (player.isAtStart())
        blinkLeft = (int) (0.07 * sampleRate);
    if (const int mix = player.takeMix(); mix >= 0)
    {
        kit.now = kit.mixes[(std::size_t) mix];
        ++kitEdits;
    }

    const auto& s = notes.segments[(std::size_t) player.segment()];
    const auto now = player.tick();
    if (const int every = clicks[player.isSong() ? player.trigger() : notes.metronome]; every > 0 && (int) now % every == 0)
        click.start ((int) now % s.ticksPerBar() == 0 ? 1.0f : 0.45f);
    if (auto& r = notes.segments[(std::size_t) player.segment()].recorded; recording && r == 0) // another one was chosen meanwhile
    {
        r = 1;
        ++edits;
    }
    if (recording && erasing != 0 && Sp12Recorder::erase (notes, player.segment(), now, erasing))
        ++edits;
    if (rolling != 0)
        roll (now);
    playHits (player.segment(), now, false);
}

// The keys that are held with TAP/REPEAT, at the rate of auto correct.
void Sp12Engine::roll (std::uint32_t tick) noexcept
{
    const int every = notes.correction == hiRes ? 4 : corrections[notes.correction];
    if ((int) tick % every != 0)
        return;
    for (int k = 0; k < keysInBank; ++k)
        if ((rolling >> k & 1u) != 0)
            playKey (k, keyVelocity[(std::size_t) k]);
}

void Sp12Engine::freeTick() noexcept
{
    switch (freely)
    {
        case Free::roll:
            if (rolling == 0 || isPlaying())
                freely = Free::no;
            else
                roll (freeTicks++);
            break;
        case Free::measure:
            if (! composer.isMeasuring())
            {
                freely = Free::no;
                break;
            }
            if (const auto& s = notes.current(); (int) freeTicks % s.ticksPerMark() == 0)
                click.start ((int) freeTicks % s.ticksPerBar() == 0 ? 1.0f : 0.45f);
            composer.count (++freeTicks);
            break;
        case Free::step:
            if (! composer.isStepping())
            {
                freely = Free::no;
                break;
            }
            composer.setStepTick (freeTicks);
            playHits (notes.segment, freeTicks, true);
            freeTicks = (freeTicks + 1) % notes.current().ticks;
            break;
        default: break;
    }
}

// ---- Keys, and notes from outside

// What the composer could not do itself.
void Sp12Engine::take (const Sp12Composer::Answer& a) noexcept
{
    edits += a.memory ? 1u : 0u;
    kitEdits += a.kit ? 1u : 0u;
    if (a.beep)
        beep();
    if (a.tempo > 0)
        setTempo (a.tempo);
    if (a.again && notes.playsSong == 0 && a.memory)
    {
        segmentTempo = notes.currentSong().tempo; // the song's stays
        ++tempoKeys;
    }
    if (a.order.kind != Order::none)
    {
        if (a.order.kind == Order::trim)
            trimmed[a.order.sound] = true;
        orders.push (a.order);
    }
    const int values = composer.sampleValues (library);
    switch (a.sampling)
    {
        case Sp12Composer::Sampling::arm:
            sampleSound = composer.sampleInto();
            input.arm (values, kit.threshold == 0 ? 0.004f : std::pow (10.0f, -48.0f * (1.0f - (float) (kit.threshold + 1) / 16.0f) / 20.0f));
            break;
        case Sp12Composer::Sampling::force:
            sampleSound = composer.sampleInto();
            input.force (values);
            break;
        case Sp12Composer::Sampling::stop: input.stop(); break;
        default: break;
    }
    // Another song, the other mode, or something at last to play while the host runs.
    if (isSwitchedOn() && (a.again || (a.memory && player.hasEnded())))
        restart();
}

void Sp12Engine::pressKey (Key key, bool together, float velocity) noexcept
{
    auto d = desk();
    if (key >= keyPlay)
    {
        if (key >= numKeys)
            return;
        const int k = key - keyPlay;
        held |= 1u << k;
        keyVelocity[(std::size_t) k] = kit.dynamicKeys != 0 ? velocity : 1.0f;
        if (together || tapHeld)
        {
            rolling |= 1u << k;
            if (isPlaying())
                return; // at the next place
            if (freely == Free::no)
            {
                freely = Free::roll;
                freePart = 1.0;
                freeTicks = 0;
            }
            return;
        }
        playKey (k, keyVelocity[(std::size_t) k]);
        return;
    }
    switch (key)
    {
        case keyTap:
            tapHeld = true;
            if (composer.takesTap())
                tapped();
            break;
        case keyRun: pressRun (together); break;
        case keyRecord:
            recordHeld = true;
            if (composer.record (d))
                break;
            recording = ! recording;
            composer.stopped();
            erasing = 0;
            recorder.reset();
            if (recording && isPlaying())
            {
                notes.segments[(std::size_t) std::max (0, player.segment())].recorded = 1;
                ++edits;
            }
            else if (recording && isSwitchedOn()) // the host runs, and there was nothing to play
            {
                notes.current().recorded = 1;
                ++edits;
                restart();
            }
            break;
        default: take (composer.press (key, d)); break;
    }
}

void Sp12Engine::releaseKey (Key key) noexcept
{
    if (key >= keyPlay && key < numKeys)
    {
        const int k = key - keyPlay;
        held &= ~(1u << k);
        rolling &= ~(1u << k);
        erasing = held == 0 ? 0 : erasing;
    }
    else if (key == keyTap)
    {
        tapHeld = false;
        rolling = 0;
    }
    else if (key == keyRecord)
        recordHeld = false;
    else if (key == keyRun && freely == Free::step)
    {
        freely = Free::no;
        const auto grid = (std::uint32_t) (notes.correction == hiRes ? 4 : corrections[notes.correction]);
        composer.setStepTick (composer.stepTick() / grid * grid);
    }
}

// TEMPO, and TAP in time: the last two blows count.
void Sp12Engine::tapped() noexcept
{
    const double seconds = sinceTap / sampleRate;
    sinceTap = 0;
    if (seconds >= 0.25 && seconds <= 1.5)
        setTempo ((int) std::lround (600.0 / seconds));
}

int Sp12Engine::soundOfNote (int midiNote) noexcept
{
    constexpr int first = 36; // where its manual's C1 is, and up by semitones
    constexpr std::uint8_t order[] = { bass1, cowbell, bass2, rim, snare1, snare2, hihat1, elSnare1, hihat2, elSnare2, hihat3, tom1, tom2, claps1, tom3, claps2, tom4, elTom1, ride1, elTom2, ride2, elTom3, crash, elTom4,
                                       user1, user2, user3, user4, user5, user6, user7, user8 };
    return midiNote >= first && midiNote < first + (int) std::size (order) ? order[midiNote - first] : -1;
}

void Sp12Engine::noteOn (int midiNote, float velocity01) noexcept
{
    constexpr int firstPitch = 68;
    if (const int s = soundOfNote (midiNote); s >= 0)
        playHere (s, velocity01, -1);
    else if (kit.pitchKeys != 0 && midiNote >= firstPitch && midiNote <= firstPitch + topTune)
        playHere (composer.lastSound(), velocity01, midiNote - firstPitch);
}

void Sp12Engine::allNotesOff() noexcept
{
    erasing = held = rolling = 0;
    tapHeld = recordHeld = false;
    for (auto& c : channels)
        c.stop();
}

// A play key: its own sound, or one of the eight of a multi bank.
void Sp12Engine::playKey (int key, float velocity01) noexcept
{
    const auto& multi = kit.multis[(std::size_t) composer.bank()];
    if (multi.kind == Multi::off)
        playHere (composer.bank() * keysInBank + key, velocity01, -1);
    else
        playHere (multi.sound, velocity01 * (float) multi.levels[(std::size_t) key] / (float) topLevel, multi.tunes[(std::size_t) key]);
}

// A sound played by hand: heard, and recorded or erased as the panel stands. tune: -1 as the mix has it.
void Sp12Engine::playHere (int sound, float velocity01, int tune) noexcept
{
    {
        auto d = desk();
        take (composer.pick (sound, d));
    }
    const auto sounds1 = 1u << sound;
    const bool live = recording && isPlaying() && player.segment() >= 0;
    if (composer.isErasing())
    {
        if (composer.isStepping())
            edits += notes.remove (notes.segment, [&] (const Hit& h) { return h.sound == sound && h.tick == composer.stepTick(); }) ? 1u : 0u;
        else if (live)
        {
            erasing |= sounds1;
            edits += Sp12Recorder::erase (notes, player.segment(), player.tick(), sounds1) ? 1u : 0u;
        }
        return;
    }
    strike (sound, velocity01, tune);

    Hit h;
    h.sound = (std::uint8_t) sound;
    h.velocity = (std::uint8_t) std::clamp ((int) std::lround (127.0f * velocity01), 1, 127);
    h.tune = (std::uint8_t) (tune >= 0 ? tune : live ? kit.now[(std::size_t) sound].slider() : (int) middleTune);
    bool fits = true;
    if (composer.isStepping())
    {
        h.tick = composer.stepTick();
        fits = notes.write (notes.segment, h);
    }
    else if (live)
        fits = recorder.write (notes, player.segment(), player.tick(), h);
    else
        return;
    if (fits)
        ++edits;
    else
    {
        fullLeft = (int) (1.5 * sampleRate);
        beep();
    }
}

// ---- What the panel shows

std::uint32_t Sp12Engine::lamps() const noexcept
{
    const auto bit = [] (bool on, int lamp) { return on ? 1u << lamp : 0u; };
    const auto m = composer.activeModule();
    return bit (m == Sp12Composer::setUp && ! recording, setUpLamp) | bit (m == Sp12Composer::disk, diskLamp) | bit (m == Sp12Composer::sync, syncLamp) | bit (m == Sp12Composer::sample, sampleLamp)
         | bit (notes.playsSong != 0, songLamp) | bit (notes.playsSong == 0, segmentLamp) | bit (composer.slidersTune(), tuneLamp) | bit (! composer.slidersTune(), mixLamp)
         | bit (kit.multis[(std::size_t) composer.bank()].kind != Multi::off, multiLamp) | 1u << (bankLamp + composer.bank())
         | bit (isPlaying() && blinkLeft <= 0, runLamp) | bit (recording || (notes.playsSong != 0 && composer.isEditingSong()), recordLamp);
}

Lcd Sp12Engine::display() const noexcept
{
    if (fullLeft > 0)
    {
        Lcd full;
        constexpr std::string_view words = "Memory Full";
        std::copy (words.begin(), words.end(), full.text.begin());
        return full;
    }
    auto& me = const_cast<Sp12Engine&> (*this); // the desk is made for the keys, which write; the display only reads
    const auto stage = input.stateNow();
    return composer.display (me.desk(), { stage == Sp12Sampler::State::armed ? Meter::armed : stage == Sp12Sampler::State::sampling ? Meter::sampling : Meter::idle, input.level(), input.peak(), input.wasTooLoud() });
}

// ---- Sound

// velocity: how hard, of 1. tune: a place of the slider's, or -1 for where the mix has it.
void Sp12Engine::strike (int sound, float velocity01, int tune) noexcept
{
    const auto s = (std::size_t) sound;
    const auto& p = kit.now[s];
    const bool own = library.isOwn (sound);
    Blow b;
    b.recording = sounds[s];
    b.level = squared ((float) p.level / (float) topLevel * velocity01);
    b.end = (int) b.recording.size();
    if (b.recording.empty() || b.level <= 0.0f)
        return;
    if (const auto& c = kit.cuts[s]; own && c.end > c.start && ! trimmed[s])
    {
        b.end = std::min (b.end, (int) c.end);
        b.start = (int) c.start;
        b.loop = (int) c.loop;
    }
    const int value = tune >= 0 ? tune : p.slider(), range = own ? kit.ranges[s] : 0;
    const float seconds = (float) ((double) (b.end - b.start) / circuit::machineRate);
    if (p.usesDecay())
    {
        constexpr float ranges[] = { 1.0f, 0.5f, 2.0f };
        if (value < topTune)
            b.decaySeconds = ranges[range] * 4.0f * seconds * std::exp2 (0.5f * (float) (value - middleTune));
    }
    else
    {
        constexpr double ranges[] = { 0.0, -12.0, 12.0 };
        b.speed = std::exp2 (((double) (value - middleTune) + ranges[range]) / 12.0);
        if (own && kit.defaultDecay < 31)
            b.decaySeconds = 0.03f * std::exp2 ((float) kit.defaultDecay / 4.0f);
    }
    channels[(std::size_t) p.output()].strike (b);
}

void Sp12Engine::takeInput (float v) noexcept
{
    constexpr float steps[] = { 1.0f, 10.0f, 100.0f };
    input.take (v * steps[std::min<int> (kit.gainStep, 2)] * 4.0f * squared (settings.knobs[gain]));
}

float Sp12Engine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();
    for (int* left : { &blinkLeft, &fullLeft })
        *left -= *left > 0 ? 1 : 0;
    sinceTap = std::min (sinceTap + 1, 1 << 30);

    // ---- Time: where the clock is, and every tick up to there
    const double bpm = 0.1 * tempoNow();
    const auto run = clock.run();
    if (run.begins && run.fromStart)
    {
        player.start (notes, recording);
        clock.toStart();
        played = -1;
    }
    const bool moved = clock.advance (0.0f, bpm);
    if (run.isGoing && clock.hasPlace())
    {
        const auto now = (std::int64_t) std::floor (clock.beat() * ticksPerBeat + 1.0e-6);
        if (moved || now > played + 2 * ticksPerBeat)
        {
            player.placeAt (notes, now, recording);
            recorder.reset();
            played = now - 1;
        }
        while (played < now && clock.source().isSwitchedOn())
        {
            ++played;
            playTick();
        }
    }
    if (freely != Free::no)
    {
        freePart += bpm / 60.0 * ticksPerBeat / sampleRate;
        if (freePart >= 1.0)
        {
            freePart -= 1.0;
            freeTick();
        }
    }

    // ---- The eight channels, mixed; the metronome has a volume of its own, and the panel's beep goes with it
    float mixed = 0.0f;
    for (size_t c = 0; c < channels.size(); ++c)
        mixed += apart.split ((int) c, channels[c].next());
    apart.finish (k[volume] * k[volume] * outputGain);
    float other = 1.2f * click.next();
    if (beepLeft > 0)
    {
        beepPhase += 1200.0 / sampleRate;
        beepPhase -= std::floor (beepPhase);
        const float edge = std::min (1.0f, std::min ((float) beepLeft, (float) (0.07 * sampleRate) - (float) beepLeft) / (0.003f * (float) sampleRate));
        other += 0.25f * edge * (float) std::sin (6.283185307 * beepPhase);
        --beepLeft;
    }
    const float out = softClip (centre.process (mixed) * k[volume] * k[volume] * outputGain + other * k[metronome]);
    bay.write (0, 5.0f * out);
    return out;
}
} // namespace omega::sp12
