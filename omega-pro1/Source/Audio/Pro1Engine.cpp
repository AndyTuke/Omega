#include "Audio/Pro1Engine.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::pro1
{
namespace
{
constexpr float gateVolts = 5.0f, fullVolts = 5.0f;
constexpr int controlInterval = 8;
constexpr double middleC = 261.6255653;
constexpr float bendOctaves = 2.0f / 12.0f;
constexpr double lowRangeOctaves = -7.0;                       // LO FREQ: B's middle C becomes 2 Hz
constexpr float pitchReach = 2.5f, widthReach = 0.5f, filterReach = 5.0f; // what full modulation moves: octaves, share of the cycle, octaves
constexpr float envReach = 8.0f;                               // octaves the filter's own ENVELOPE AMOUNT opens it

float clamp01 (float v) noexcept { return std::clamp (v, 0.0f, 1.0f); }
float audioTaper (float v) noexcept { return v * v; }
float voltsOf (int note) noexcept { return (float) (note - 60) / 12.0f; }
constexpr float socketZero = 2.0f; // 0 V in a socket is the low C, MIDI note 36, two octaves under middle C
} // namespace

PatchBay Pro1Engine::makePatchBay()
{
    using K = JackKind;
    PatchBay layout (
        { { "lfoOut", "LFO OUT", K::cv }, { "keyboardCv", "KYBD CV", K::cv }, { "gate", "GATE", K::gate }, { "mixer", "MIXER", K::audio },
          { "filterEnv", "FILTER ENV", K::cv }, { "ampEnv", "AMP ENV", K::cv }, { "phones", "PHONES", K::audio }, { "audio", "AUDIO OUT", K::audio } },
        { { "modWheelCv", "MOD WH CV", K::cv }, { "oscCv", "OSC CV", K::cv }, { "gateClock", "GATE/CLK", K::gate }, { "lfoCv", "LFO CV", K::cv },
          { "ext", "EXT", K::audio }, { "cutoffCv", "CUTOFF CV", K::cv }, { "resoCv", "RESO CV", K::cv } });
    layout.setNormalSource (inOscCv, PatchBay::sourceOfOutput (outKeyboard));
    return layout;
}

Pro1Engine::Pro1Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (size_t i = 0; i < settings.on.size(); ++i)
        settings.on[i] = switchSpecs[i].initially;
    for (size_t i = 0; i < settings.sources.size(); ++i)
        settings.sources[i] = destinationSpecs[i].initially;
}

void Pro1Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    noise.prepare (sampleRate);
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    oscA.prepare (sampleRate);
    oscB.prepare (sampleRate);
    driftA.prepare (sampleRate, 0x1a51u);
    driftB.prepare (sampleRate, 0x2b52u);
    driftA.setDepthCents (2.5);
    driftB.setDepthCents (2.5);
    filter.prepare (sampleRate);
    beforeAmp.prepare (sampleRate);
    filterEnv.prepare (sampleRate);
    ampEnv.prepare (sampleRate);
    clock.prepare (sampleRate);
    clockEdge.reset();
    for (auto& s : switches)
        s.prepare (sampleRate);
    for (auto& d : busses)
        for (auto& s : d)
            s.prepare (sampleRate);
    bay.clear();
    lfoShare = (float) (1.0 - std::exp (-1.0 / (0.0003 * sampleRate)));
    slowShare = (float) (1.0 - std::exp (-1.0 / (0.005 * sampleRate)));
    lfoPhase = 0.0;
    lfoSmoothed = follower = 0.0f;
    pitch = target = {};
    resetOfB = -1.0;
    controlCounter = 0;
    allNotesOff();
    restart();
}

void Pro1Engine::setSettings (const Settings& s)
{
    const auto was = settings;
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) s.hostPulsesPerQuarter);
    if (firstSettings)
    {
        firstSettings = false;
        arpDirection = s.arpeggio;
        return;
    }

    if (was.bank != s.bank)
    {
        recordingBegun = false;
        transpose = 0;
        restart();
        if (was.bank == bankOff)
        {
            clock.forgetStop();
            setRunning (true, transportPlays);
        }
    }
    else if (isRecording() && ! was.on[record] && recordingBegun) // RECORD to PLAY and back: a rest
    {
        memory.add (bankIndex(), restNote);
        ++edits;
    }
    if (was.arpeggio != s.arpeggio && (was.arpeggio == arpOff || s.arpeggio == arpOff))
    {
        arpNote = -1;
        arpDirection = s.arpeggio;
        goingUp = true;
        if (s.arpeggio == arpOff)
            aimAtKeys (false);
    }
    // RECORD holds what the arpeggiator is playing; PLAY lets it go.
    if (s.arpeggio != arpOff && s.on[record] && ! was.on[record])
        latched = keys;
    if (! s.on[record] || s.arpeggio == arpOff)
        latched.clear();
}

void Pro1Engine::setNoteMemory (const NoteMemory& m) noexcept
{
    memory = m;
    recordingBegun = false;
    ++edits;
}

void Pro1Engine::setRunning (bool on, bool transport) noexcept
{
    const bool was = running && transportPlays, started = transport && ! transportPlays;
    running = on;
    transportPlays = transport;
    if (! (running && transportPlays) || was)
        return;
    clock.relock(); // following the song, it joins on the song's step
    if (started && ! settings.hostSync)
        restart();
}

void Pro1Engine::restart() noexcept
{
    step = -1; // the next clock plays the first note
    stepGate = false;
}

Pro1Engine::Playing Pro1Engine::playing() const noexcept
{
    if (settings.bank != bankOff && ! settings.on[record])
        return Playing::sequence;
    return settings.arpeggio != arpOff && keys.size() + latched.size() > 0 ? Playing::arpeggio : Playing::keys;
}

void Pro1Engine::aimAt (int noteA, int noteB, bool glided) noexcept
{
    target = { voltsOf (noteA), voltsOf (noteB) };
    glideNext = glided;
}

// NORMAL sounds the lowest key, RETRIG the last. POLY gives each oscillator an end of the chord.
void Pro1Engine::aimAtKeys (bool glided) noexcept
{
    if (keys.size() == 0)
        return;
    const int note = settings.on[retrigger] ? keys.last() : keys.lowest();
    if (settings.on[poly] && keys.size() > 1)
        aimAt (keys.lowest(), keys.highest(), glided);
    else
        aimAt (note, note, glided);
}

void Pro1Engine::noteOn (int midiNote, int) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    if (isRecording())
    {
        if (! recordingBegun)
            memory.clear (bankIndex());
        recordingBegun = true;
        memory.add (bankIndex(), (std::uint8_t) midiNote);
        ++edits;
    }
    const bool legato = keys.size() > 0;
    keys.press (midiNote);
    if (playing() == Playing::sequence)
    {
        transpose = midiNote - 60; // a key moves the sequence, middle C back to where it was
        return;
    }
    if (settings.arpeggio != arpOff)
        return; // its clock will come to it
    aimAtKeys (! settings.on[glideAuto] || legato);
    if (settings.on[retrigger])
        retriggerNow = true;
}

void Pro1Engine::noteOff (int midiNote) noexcept
{
    keys.release (std::clamp (midiNote, 0, 127));
    if (playing() == Playing::keys && settings.arpeggio == arpOff)
        aimAtKeys (true);
}

void Pro1Engine::allNotesOff() noexcept
{
    keys.clear();
    latched.clear();
    arpNote = -1;
}

void Pro1Engine::nextArpeggioNote() noexcept
{
    HeldKeys all = keys;
    for (int note = latched.above (-1); note >= 0; note = latched.above (note))
        all.press (note);
    int next = -1;
    if (arpNote >= 0)
        next = goingUp ? all.above (arpNote) : all.below (arpNote);
    if (next < 0) // an end: a new direction is taken up only here
    {
        const bool turned = arpNote >= 0;
        arpDirection = settings.arpeggio;
        goingUp = arpDirection == arpUp || ! turned || ! goingUp;
        next = goingUp ? (arpDirection == arpUpDown && turned ? all.above (arpNote) : all.lowest()) : all.below (arpNote);
        if (next < 0)
            next = goingUp ? all.lowest() : all.highest();
    }
    arpNote = next;
    aimAt (next, next, ! settings.on[glideAuto]);
}

void Pro1Engine::onClock() noexcept
{
    switch (playing())
    {
        case Playing::arpeggio:
            nextArpeggioNote();
            stepGate = true;
            break;
        case Playing::sequence:
        {
            const int length = memory.count (bankIndex());
            stepGate = false;
            if (length == 0)
                break;
            step = (step + 1) % length;
            const int note = memory.notes[(size_t) bankIndex()][(size_t) step];
            if (note == restNote)
                break;
            const int moved = std::clamp (note + transpose, 0, 127);
            aimAt (moved, moved, ! settings.on[glideAuto]);
            stepGate = true;
            break;
        }
        case Playing::keys:
            break;
    }
}

float Pro1Engine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();
    const auto fade = [this] (Switch s) { return switches[(size_t) s].next (settings.on[(size_t) s]); };

    // ---- The LFO, which is the clock too unless the song or a cable is
    const double lfoHz = std::min ((double) k[lfoRate] * std::exp2 ((double) bay.read (inLfoCv)), 2000.0);
    lfoPhase += lfoHz / sampleRate;
    lfoPhase -= std::floor (lfoPhase);
    const float lfoNow = fade (lfoSaw) * (float) lfoPhase + fade (lfoTriangle) * (float) (1.0 - 4.0 * std::fabs (lfoPhase - 0.5)) + fade (lfoPulse) * (lfoPhase < 0.5 ? 1.0f : 0.0f);
    lfoSmoothed += lfoShare * (lfoNow - lfoSmoothed);
    bay.write (outLfo, lfoSmoothed * fullVolts);

    const auto mode = playing();
    const bool cabledClock = settings.on[repeatExternal] && bay.isCabled (inGateClock);
    const float songClock = clock.next();
    const bool withSong = clock.isMidiClockActive() || (settings.hostSync && transportPlays && (mode == Playing::sequence || mode == Playing::arpeggio));
    float clockNow = cabledClock ? bay.read (inGateClock) : withSong ? songClock : mode == Playing::sequence && clock.isMidiStopped() ? 0.0f : lfoPhase < 0.5 ? gateVolts : 0.0f;

    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && ! cabledClock && mode == Playing::sequence)
    {
        step = TimelineLock::wrap (lastPulse, std::max (1, memory.count (bankIndex())));
        clockEdge.reset();
    }
    if (mode != before)
    {
        stepGate = false;
        if (mode == Playing::arpeggio && before == Playing::keys)
        {
            arpNote = -1;
            goingUp = true;
            if (! withSong && ! cabledClock) // the first key starts the LFO over, so its note comes at once and lasts
            {
                lfoPhase = 0.0;
                clockEdge.reset();
                clockNow = gateVolts;
            }
        }
        before = mode;
    }
    const bool maySound = mode != Playing::sequence || (running && transportPlays);
    if (clockEdge.process (clockNow) && maySound)
        onClock();
    if (clockNow <= 2.5f || ! maySound)
        stepGate = false;

    // ---- The gate
    const float outside = bay.isCabled (inExternal) ? bay.read (inExternal) / fullVolts : 0.0f;
    follower = std::max (std::fabs (outside) * k[noiseLevel], follower * (1.0f - 0.2f * slowShare));
    bool gate = mode != Playing::keys ? stepGate : keys.size() > 0;
    if (mode == Playing::keys && settings.on[repeatExternal])
        gate = cabledClock ? clockNow > 2.5f : (gate && clockNow > 2.5f) || follower > 0.1f;
    else if (mode == Playing::keys && bay.isCabled (inGateClock)) // a cable plays it without REPEAT/EXT too, and beside the keys
        gate = gate || bay.read (inGateClock) > 2.5f;
    gate = gate || settings.on[drone];
    gateNow = gate;
    bay.write (outGate, gate ? gateVolts : 0.0f);
    filterEnv.setGate (gate);
    ampEnv.setGate (gate);
    if (retriggerNow && gate)
    {
        filterEnv.trigger();
        ampEnv.trigger();
    }
    retriggerNow = false;

    if (controlCounter-- <= 0)
    {
        controlCounter = controlInterval - 1;
        filterEnv.setTimes (k[filterAttack], k[filterDecay], k[filterRelease]);
        ampEnv.setTimes (k[ampAttack], k[ampDecay], k[ampRelease]);
        filterEnv.setSustain (k[filterSustain]);
        ampEnv.setSustain (k[ampSustain]);
        const double seconds = k[glide] < 0.005f ? 0.0 : 0.004 * std::pow (600.0, (double) k[glide]); // to 2.4 s
        glideShare = seconds <= 0.0 ? 1.0f : (float) (1.0 - std::exp (-1.0 / (0.3 * seconds * sampleRate)));
    }
    const float envF = filterEnv.next(), envA = ampEnv.next();
    bay.write (outFilterEnv, envF * fullVolts);
    bay.write (outAmpEnv, envA * fullVolts);

    // ---- Pitch: the keyboard's voltage and its glide
    for (size_t i = 0; i < pitch.size(); ++i)
        pitch[i] += (glideNext ? glideShare : 1.0f) * (target[i] - pitch[i]);
    bay.write (outKeyboard, pitch[0] + socketZero);
    const bool ownPitch = ! bay.isCabled (inOscCv);
    const float voltsA = bay.read (inOscCv) - socketZero, voltsB = ownPitch ? pitch[1] : voltsA;
    bend += slowShare * (bendTarget - bend);

    // ---- Modulation: three sources onto two busses, one of them through the wheel
    wheel += slowShare * (midiWheel - wheel);
    const float hand = clamp01 (k[modWheel] + wheel + bay.read (inModWheel) / fullVolts);
    const float sawB = fade (oscBSaw), triangleB = fade (oscBTriangle), pulseB = fade (oscBPulse);
    // Saw and pulse stand on ground as the original's do, the triangle round it.
    const float waveB = 0.5f * sawB * (oscB.getSaw() + 1.0f) + triangleB * oscB.getTriangle() + 0.5f * pulseB * (oscB.getPulse() + 1.0f);
    const float sources[] = { envF * audioTaper (k[filEnvAmount]), waveB * audioTaper (k[oscBAmount]), lfoSmoothed * audioTaper (k[lfoAmount]) };
    float byWheel = 0.0f, direct = 0.0f;
    for (int i = 0; i < 3; ++i)
    {
        const float share = fade ((Switch) (envByWheel + i));
        byWheel += share * sources[i];
        direct += (1.0f - share) * sources[i];
    }
    byWheel *= hand;
    std::array<float, numDestinations> moved;
    for (size_t d = 0; d < moved.size(); ++d)
        moved[d] = busses[d][0].next (settings.sources[d] == busWheel) * byWheel + busses[d][1].next (settings.sources[d] == busDirect) * direct;

    // ---- The oscillators. B first: A may start over with it
    const double common = (double) (k[masterTune] / 12.0f + bend * bendOctaves);
    const double keyed = (double) fade (oscBKeyboard), low = (double) fade (oscBLow);
    const double octavesB = (double) voltsB * keyed + (double) (settings.oscBOctave - 2) + (double) k[oscBFrequency] / 12.0 + common + lowRangeOctaves * low
                          + (double) (pitchReach * moved[toOscBFrequency]) + (double) driftB.next();
    const double octavesA = (double) voltsA + (double) (settings.oscAOctave - 2) + (double) k[oscAFrequency] / 12.0 + common
                          + (double) (pitchReach * moved[toOscAFrequency]) + (double) driftA.next();
    oscB.next (std::min (middleC * std::exp2 (octavesB), 0.45 * sampleRate), (double) clamp01 (k[oscBWidth] + widthReach * moved[toOscBWidth]));
    hertzA = std::min (middleC * std::exp2 (octavesA), 0.45 * sampleRate);
    oscA.next (hertzA, (double) clamp01 (k[oscAWidth] + widthReach * moved[toOscAWidth]), settings.on[oscSync] ? oscB.getWrap() : -1.0);

    // ---- The mixer, and the filter
    const float a = fade (oscASaw) * oscA.getSaw() + fade (oscAPulse) * oscA.getPulse();
    const float b = sawB * oscB.getSaw() + triangleB * oscB.getTriangle() + pulseB * oscB.getPulse();
    const float third = bay.isCabled (inExternal) ? outside : noise.next();
    const float mix = 0.5f * (audioTaper (k[oscALevel]) * a + audioTaper (k[oscBLevel]) * b + audioTaper (k[noiseLevel]) * third);
    bay.write (outMixer, mix * fullVolts);

    const double open = (double) (envReach * k[envAmount] * envF + k[keyboardAmount] * voltsA + bay.read (inCutoff) + filterReach * moved[toFilter]);
    const double cutoffHz = std::clamp ((double) k[cutoff] * std::exp2 (open), 8.0, 0.42 * sampleRate);
    const float whistle = clamp01 (k[resonance] + bay.read (inResonance) / fullVolts);
    const float filtered = filter.process (0.9f * mix, cutoffHz, 1.12f * RingingLadder::edge * whistle) / 0.9f;

    // ---- The amplifier
    const float voice = beforeAmp.process (filtered) * envA;
    const float sound = softClip (4.5f * voice * audioTaper (k[volume]));
    bay.write (outPhones, sound * fullVolts);
    bay.write (outAudio, sound * fullVolts);
    return sound;
}
} // namespace omega::pro1
