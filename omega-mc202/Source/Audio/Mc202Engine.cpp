#include "Audio/Mc202Engine.h"

#include <algorithm>
#include <cmath>

namespace omega::mc202
{
namespace
{
constexpr float gateVolts = 5.0f, fullVolts = 5.0f;
constexpr int controlInterval = 8, lowC = 36; // 0 V
float voltsOf (int pitch) noexcept { return (float) (pitch - lowC) / 12.0f; }
} // namespace

PatchBay Mc202Engine::makePatchBay()
{
    using K = JackKind;
    return PatchBay (
        { { "syncOut1", "SYNC OUT 1", K::clock }, { "syncOut2", "SYNC OUT 2", K::clock }, { "synthCv", "SYNTH CV", K::cv }, { "synthGate", "SYNTH GATE", K::gate },
          { "extCv", "EXT SYNTH CV", K::cv }, { "extGate", "EXT SYNTH GATE", K::gate }, { "phones", "PHONES", K::audio }, { "audio", "OUTPUT", K::audio } },
        { { "syncIn", "SYNC IN", K::clock }, { "kybdCv", "EXT KYBD CV", K::cv }, { "kybdGate", "EXT KYBD GATE", K::gate } });
}

void Mc202Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    voice.prepare (sampleRate);
    clock.prepare (sampleRate);
    clockEdge.reset();
    keyboardGate.reset();
    bay.clear();
    slowShare = (float) (1.0 - std::exp (-1.0 / (0.005 * sampleRate)));
    beepFall = (float) std::exp (-1.0 / (0.02 * sampleRate));
    beepLevel = beepAim = 0.0f;
    recordPhase = 0.0;
    controlCounter = 0;
    recorder = {};
    keyboardNote = -1;
    allNotesOff();
    player.rewind();
}

void Mc202Engine::setSettings (const Settings& s) noexcept
{
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, 24.0);
    tempoNow = s.hostSync ? hostBpm : (double) s.knobs[tempo];
    clock.setInternalRateHz (tempoNow * 24.0 / 60.0);
}

void Mc202Engine::setMemory (const Memory& m) noexcept
{
    recorder = {};
    notes = m;
    composer.rewind();
    player.rewind();
    ++edits;
}

// ---- Playing and recording -----------------------------------------------------------------------------------------------

void Mc202Engine::setRunning (bool on, bool transport) noexcept
{
    const bool was = running && transportPlays, started = transport && ! transportPlays;
    running = on;
    transportPlays = transport;
    if (was && ! (running && transportPlays))
        player.closeGates();
    if (! (running && transportPlays) || was)
        return;
    clock.relock(); // following the song, it joins at the song's place
    if (started && ! settings.hostSync)
        player.rewind();
}

void Mc202Engine::startPlaying() noexcept
{
    player.rewind();
    running = true;
    composer.setCursor (0);
    clock.forgetStop();
    clock.relock();
    clock.restartInternal();
    clockEdge.reset();
}

void Mc202Engine::stopPlaying() noexcept
{
    if (isPlaying() && composer.mode() == Mode::play) // it goes on from here
        composer.setCursor (std::max (0, player.channel (composer.channel()).now));
    running = false;
    player.closeGates();
}

void Mc202Engine::stopRecording() noexcept
{
    recorder.stop (notes, composer.channel());
    composer.rewind();
    player.rewind();
    ++edits;
}

void Mc202Engine::playTick() noexcept
{
    player.tick (notes);
    if (player.hasFinished() && ! settings.hostSync)
    {
        running = false;
        composer.setCursor (0);
    }
}

void Mc202Engine::recordTick() noexcept
{
    const int ch = composer.channel();
    if (const auto beat = recorder.beat(); beat != Mc202Recorder::Beat::none && notes.muteMetronome == 0)
    {
        beepStep = (beat == Mc202Recorder::Beat::first ? 2093.0 : 1046.5) / sampleRate;
        beepAim = 0.25f;
    }
    const bool before = recorder.isCountingIn();
    const bool tapping = recorder.what() == Mc202Recorder::Kind::tapping;
    recorder.tick (notes, ch, composer.cursor(), tapping ? (tapped >= 0 ? 60 : -1) : held.last());
    if (before && ! recorder.isCountingIn()) // the other channel plays along
        player.placeAt (notes, notes.ticksBetween (ch, 0, composer.cursor()));
    else if (! recorder.isCountingIn())
        player.tick (notes, ch);
    if (notes.isFull())
        stopRecording();
}

// ---- Keys, and notes from outside ----------------------------------------------------------------------------------------

void Mc202Engine::pressKey (Key key, bool shifted) noexcept
{
    // DOWN is the TAP key while a rhythm is being tapped.
    if (key == keyDown && recorder.isRunning() && recorder.what() == Mc202Recorder::Kind::tapping)
    {
        tapped = recorder.press (notes, composer.channel(), 60);
        if (tapped >= 0)
            held.press (tapped);
        return;
    }
    const int cursorBefore = composer.cursor();
    const auto a = composer.press (key, shifted, notes, player, recorder, isPlaying());
    using Does = Mc202Composer::Answer::Does;
    switch (a.does)
    {
        case Does::start: startPlaying(); break;
        case Does::record:
            running = false;
            player.closeGates();
            recorder.start (composer.armedFor(), composer.beatsInBar());
            recordPhase = 1.0;
            break;
        case Does::contStop:
            if (recorder.isRunning())
                stopRecording();
            else if (running)
                stopPlaying();
            else
            {
                const int ch = composer.channel();
                startPlaying();
                composer.setCursor (cursorBefore);
                player.placeAt (notes, notes.ticksBetween (ch, 0, cursorBefore));
            }
            break;
        case Does::nothing: break;
    }
    edits += a.changed ? 1u : 0u;
    if (a.sounds >= 0)
    {
        soundOf[(size_t) key] = a.sounds + 1;
        held.press (a.sounds);
        if (recorder.isRunning() && recorder.what() == Mc202Recorder::Kind::playing)
            recorder.press (notes, composer.channel(), a.sounds);
    }
}

void Mc202Engine::releaseKey (Key key) noexcept
{
    composer.release (key);
    if (key == keyDown && tapped >= 0)
    {
        held.release (tapped);
        tapped = -1;
        recorder.release();
    }
    if (const int pitch = std::exchange (soundOf[(size_t) key], 0) - 1; pitch >= 0)
    {
        held.release (pitch);
        if (held.size() == 0)
            recorder.release();
    }
}

void Mc202Engine::noteOn (int midiNote) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    held.press (midiNote);
    if (recorder.isRunning())
    {
        if (recorder.what() == Mc202Recorder::Kind::playing)
            recorder.press (notes, composer.channel(), midiNote);
    }
    else if (composer.note (midiNote, notes))
        ++edits;
}

void Mc202Engine::noteOff (int midiNote) noexcept
{
    held.release (std::clamp (midiNote, 0, 127));
    if (held.size() == 0)
        recorder.release();
}

void Mc202Engine::allNotesOff() noexcept
{
    held.clear();
    soundOf = {};
    tapped = -1;
    recorder.release();
}

// EXT KYBD: a keyboard's volts, heard as the nearest semitone once they have stood still for a moment.
void Mc202Engine::readKeyboardSockets() noexcept
{
    keyboardGate.process (bay.read (inKeyboardGate));
    const int there = keyboardGate.isHigh() ? std::clamp ((int) std::lround (bay.read (inKeyboardCv) * 12.0f) + lowC, 0, 127) : -1;
    settling = there == keyboardNote ? 0 : settling + 1;
    if (settling < (there < 0 ? 1 : (int) (0.001 * sampleRate)))
        return;
    const int old = std::exchange (keyboardNote, there);
    if (there >= 0)
        noteOn (there);
    if (old >= 0 && old != there)
        noteOff (old);
    settling = 0;
}

float Mc202Engine::nextMetronome() noexcept
{
    if (beepAim < 1.0e-5f && beepLevel < 1.0e-5f)
        return 0.0f;
    beepAim *= beepFall;
    beepLevel += 0.02f * (beepAim - beepLevel);
    beepPhase += beepStep;
    beepPhase -= std::floor (beepPhase);
    return beepLevel * (float) std::sin (6.283185307179586 * beepPhase);
}

float Mc202Engine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();
    readKeyboardSockets();

    // ---- Time: 24 pulses a beat, each pulse's rise and fall a tick
    const float inside = clock.next();
    const bool cabled = bay.isCabled (inSync);
    const float pulse = cabled ? bay.read (inSync) : inside;
    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && ! cabled)
    {
        player.placeAt (notes, 2 * (lastPulse + 1));
        clockEdge.reset();
    }
    const bool wasHigh = clockEdge.isHigh();
    const bool rose = clockEdge.process (pulse), fell = wasHigh && ! clockEdge.isHigh();
    if (recorder.isRunning()) // by its own clock
    {
        recordPhase += tempoNow * ticksPerBeat / 60.0 / sampleRate;
        if (recordPhase >= 1.0)
        {
            recordPhase -= 1.0;
            recordTick();
        }
    }
    else if ((rose || fell) && running && transportPlays)
        playTick();
    const float syncOut = clockEdge.isHigh() && running && transportPlays ? gateVolts : 0.0f;
    bay.write (outSync1, syncOut);
    bay.write (outSync2, syncOut);

    // ---- What the voice plays: a key held down, or the channel shown
    if (controlCounter-- <= 0)
    {
        controlCounter = controlInterval - 1;
        const double tau = 0.47 * (double) Mc202Voice::taperA (k[portamento]);
        slideShare = tau < 1.0e-5 ? 1.0f : (float) (1.0 - std::exp (-1.0 / (tau * sampleRate)));
    }
    const auto& own = player.channel (composer.channel());
    const auto& other = player.channel (1 - composer.channel());
    if (held.size() > 0)
    {
        note.gate = true;
        note.accented = false;
        aim = voltsOf (held.last());
        sliding = false;
    }
    else
    {
        note.gate = own.gate && ! recorder.isRunning();
        if (note.gate)
        {
            note.accented = own.accented;
            aim = voltsOf (own.pitch);
            sliding = own.slides;
        }
    }
    note.accentsFilter = notes.accentsFilter != 0;
    volts += (sliding ? slideShare : 1.0f) * (aim - volts);
    note.volts = volts;
    bend += slowShare * (bendTarget - bend);
    bay.write (outSynthCv, volts);
    bay.write (outSynthGate, note.gate ? gateVolts : 0.0f);

    // ---- The other channel, out of the sockets and to the host
    otherSounds = other.gate ? other.pitch : -1;
    if (other.gate)
    {
        otherAim = voltsOf (other.pitch);
        otherSliding = other.slides;
        otherAccented = other.accented;
    }
    otherVolts += (otherSliding ? slideShare : 1.0f) * (otherAim - otherVolts);
    bay.write (outExtCv, otherVolts);
    bay.write (outExtGate, other.gate ? gateVolts : 0.0f);

    const float sound = voice.next (k, settings.choices, note, bend * (2.0f / 12.0f)) + nextMetronome() * k[volume];
    bay.write (outPhones, sound * fullVolts);
    bay.write (outAudio, sound * fullVolts);
    return sound;
}
} // namespace omega::mc202
