#include "Audio/DrumtraksEngine.h"
#include "Sequencer/DrumtraksPatterns.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace omega::drumtraks
{
namespace
{
constexpr float outputGain = 1.0f; // for the family's loudness
constexpr Recording chipOf[numDrums] = { bassChip, snareChip, rimChip, tomChip, tomChip, crashChip, rideChip, hatChip, hatChip, clapsChip, tambourineChip, cowbellChip, cabasaChip };
constexpr int bassChannel = 0, snareChannel = 1, tomChannel = 2, cymbalChannel = 3, hatChannel = 4, percussionChannel = 5;
} // namespace

// ---- The filters

void DrumtraksEngine::ClosingFilter::prepare (double rate, int ofChannel) noexcept
{
    channel = ofChannel;
    filter.prepare (rate);
    filter.setResonance (0.0f);
    filter.setDrive (0.3f); // the chip has room to spare for a converter's volts
    empty = circuit::emptyingAmps / circuit::envelopeFarads / rate;
    charge = 5.0;
    hit (2.5, rate);
}

void DrumtraksEngine::ClosingFilter::hit (double tuningVolts, double rate) noexcept
{
    control = circuit::filterControl (channel, tuningVolts);
    follow = 1.0 - std::exp (-1.0 / (control.seconds * rate));
    filter.reset();
}

float DrumtraksEngine::ClosingFilter::process (float in, bool closing) noexcept
{
    charge = closing ? charge + follow * (control.rest - charge) : std::max (0.0, charge - empty);
    filter.setCutoff (circuit::filterHz (control.offset + control.perVolt * charge));
    return filter.process (in);
}

void DrumtraksEngine::FixedFilter::prepare (double rate, const circuit::TwoPole& p) noexcept
{
    const double both = std::sqrt (p.farads1 * p.farads2), hz = 1.0 / (6.283185307179586 * p.kilohms * 1.0e3 * both);
    g = std::tan (3.141592653589793 * std::min (hz / rate, 0.45));
    k = 2.0 * p.farads2 / both;
    a = 1.0 / (1.0 + g * (g + k));
    s1 = s2 = 0.0;
}

float DrumtraksEngine::FixedFilter::process (float in) noexcept
{
    const double band = a * (s1 + g * ((double) in - s2)), low = s2 + g * band;
    s1 = 2.0 * band - s1;
    s2 = 2.0 * low - s2;
    return (float) low;
}

// ---- Setting up

DrumtraksEngine::DrumtraksEngine() : bay (makePatchBay()), notes (startingMemory())
{
    recording (bassChip); // makes them all now, off the audio thread
    for (int d = 0; d < numDrums; ++d)
        for (int t = 0; t <= topSetting; ++t)
        {
            volts[(size_t) d][(size_t) t] = circuit::tuningVolts (d, t);
            clocks[(size_t) d][(size_t) t] = circuit::clockHz (circuit::timers[circuit::channelOf (d)], volts[(size_t) d][(size_t) t]);
        }
}

void DrumtraksEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    clock.prepare (sampleRate);
    clockEdge.reset();
    bay.clear();
    for (auto& c : channels)
    {
        c.player.prepare (sampleRate);
        c.tail.prepare (sampleRate, 0.004);
        c.now = 0.0f;
    }
    bassFilter.prepare (sampleRate, bassChannel);
    tomFilter.prepare (sampleRate, tomChannel);
    snareFilter.prepare (sampleRate, circuit::snareFilter);
    hatFilter.prepare (sampleRate, circuit::hatFilter);
    cymbalPole.prepare (sampleRate, circuit::cymbalPoleSeconds);
    percussionPole.prepare (sampleRate, circuit::percussionPoleSeconds);
    centre.prepare (sampleRate);
    hatCharge = 0.0;
    hatKeep = std::exp (-1.0 / (circuit::closedHatSeconds * sampleRate));
    hatEnd = std::exp (-1.0 / (circuit::hatEndSeconds * sampleRate));
    clickSamples = (int) (0.0015 * sampleRate);
    clickLeft = blinkLeft = fullLeft = settingLeft = 0;
    settingShown = -1;
    allNotesOff();
    recorder.reset();
    player.start (notes.playsSong != 0, false);
}

void DrumtraksEngine::setSettings (const Settings& s) noexcept
{
    // A drum's volume or tuning being turned is shown; a whole kit that changes at once is not.
    int moved = 0, which = -1;
    for (int i = 0; i < tempo; ++i)
        if (std::lround (s.knobs[(size_t) i]) != std::lround (settings.knobs[(size_t) i]))
        {
            ++moved;
            which = i;
        }
    if (moved == 1)
    {
        settingShown = which;
        settingLeft = (int) (1.2 * sampleRate);
    }
    if (s.knobs[tempo] != settings.knobs[tempo])
        player.usePanelTempo();
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) ticksPerBeat);
    clock.setInternalRateHz (bpm() * ticksPerBeat / 60.0);
}

double DrumtraksEngine::bpm() const noexcept
{
    return settings.hostSync ? hostBpm : player.songTempo() >= 0 ? (double) tempos[player.songTempo()] : (double) settings.knobs[tempo];
}

void DrumtraksEngine::setMemory (const Memory& m) noexcept
{
    notes = m;
    composer.showFor (notes);
    recorder.reset();
    restart();
    ++edits;
}

// ---- Running

void DrumtraksEngine::restart() noexcept
{
    player.start (notes.playsSong != 0, isOfRecording (composer.function()));
    recorder.reset();
    erasing = 0;
    clock.relock(); // following the song, it joins at the song's place
}

void DrumtraksEngine::stop() noexcept
{
    running = false;
    composer.stopped();
    erasing = 0;
}

void DrumtraksEngine::toggleRun() noexcept
{
    if (isPlaying())
        return stop();
    running = true;
    restart(); // it always begins at the beginning
    clock.restartInternal();
    clockEdge.reset();
}

void DrumtraksEngine::setRunning (bool on, bool transport) noexcept
{
    const bool was = running && transportPlays;
    running = on;
    transportPlays = transport;
    const bool is = running && transportPlays;
    if (was && ! is)
        composer.stopped();
    if (is && ! was)
        restart();
}

void DrumtraksEngine::playTick() noexcept
{
    const bool recording = isOfRecording (composer.function());
    player.setRecording (recording);
    if (! player.advance (notes, panelTempo()))
    {
        if (player.hasEnded() && ! settings.hostSync && ! clock.isMidiClockActive())
            stop();
        return;
    }
    if (player.isAtStart())
        blinkLeft = (int) (0.07 * sampleRate);

    const auto& p = notes.patternAt (player.pattern());
    const auto now = player.tick();
    if (recording)
    {
        if (now % (std::uint32_t) p.ticksPerMark() == 0)
        {
            clickLeft = clickSamples;
            clickLevel = now == 0 ? 1.0f : 0.45f;
        }
        if (erasing != 0 && DrumtraksRecorder::erase (notes, player.pattern(), now, erasing))
            ++edits;
    }
    for (int i = 0, first = notes.firstHit (player.pattern()); i < p.count; ++i)
    {
        const auto& h = notes.hits[(size_t) (first + i)];
        if (swungTick (p, h.tick) != now || (recording && recorder.hasSounded (h)))
            continue;
        const bool own = h.is (Hit::programmed);
        strike (h.drum, circuit::unitsFor (own ? h.volume : settings.volumeOf (h.drum), h.is (Hit::accented), player.volumeChange()),
                own ? h.tuning : settings.tuningOf (h.drum));
    }
}

// ---- Keys, and notes from outside

int DrumtraksEngine::drumOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bass;
        case 37: return rim;
        case 38: case 40: return snare;
        case 39: return claps;
        case 41: case 43: return tom1;
        case 42: case 44: return closedHat;
        case 45: case 47: return tom2;
        case 46: return openHat;
        case 49: return crash;
        case 51: return ride;
        case 54: return tambourine;
        case 56: return cowbell;
        case 58: case 69: return cabasa; // 69 is where General MIDI put it later
        default: return -1;
    }
}

// A drum played by hand: heard, and recorded or erased as the panel stands. velocityVolume: in place of the knob's, or -1.
void DrumtraksEngine::playHere (int drum, bool accented, int velocityVolume) noexcept
{
    const auto f = composer.function();
    const bool playing = isPlaying() && player.pattern() >= 0;
    if (f == eraseInstrument)
    {
        erasing |= 1u << drum;
        if (playing && DrumtraksRecorder::erase (notes, player.pattern(), player.tick(), 1u << drum))
            ++edits;
        return;
    }
    const int level = velocityVolume >= 0 ? velocityVolume : settings.volumeOf (drum), tuning = settings.tuningOf (drum);
    strike (drum, circuit::unitsFor (level, accented, 0), tuning);
    if (! isOfRecording (f))
        return;
    if (! playing)
    {
        if (! (running && transportPlays))
            DrumtraksRecorder::program (notes, notes.pattern, drum, level, tuning);
        ++edits;
        return;
    }
    const bool own = velocityVolume >= 0 || (notes.patternAt (player.pattern()).programmed >> drum & 1) != 0;
    Hit h;
    h.drum = (std::uint8_t) drum;
    h.flags = (std::uint8_t) ((accented ? Hit::accented : 0) | (own ? Hit::programmed : 0));
    h.volume = (std::uint8_t) (own ? level : 0);
    h.tuning = (std::uint8_t) (own ? tuning : 0);
    if (recorder.write (notes, player.pattern(), player.tick(), h))
        ++edits;
    else
    {
        fullLeft = (int) (1.5 * sampleRate);
        clickLeft = clickSamples;
        clickLevel = 1.0f;
    }
}

void DrumtraksEngine::pressKey (Key key, bool together) noexcept
{
    if (key >= keyDrum)
    {
        if (key >= numKeys)
            return;
        chosen = key - keyDrum;
        playHere (chosen, accentHeld || together, -1);
        return;
    }
    settingLeft = 0;
    if (key == keyAccent)
        accentHeld = true;
    else if (key == keyRun)
        toggleRun();
    else
    {
        const auto a = composer.press (key, together, notes, isPlaying(), nearestTempo (bpm()));
        if (composer.function() != eraseInstrument)
            erasing = 0;
        edits += a.changed ? 1u : 0u;
        // Following the song, a pattern that was empty begins once there is something in it, or something to come.
        if (running && (a.switched || (player.hasEnded() && (a.changed || isOfRecording (composer.function())))))
            restart();
    }
}

void DrumtraksEngine::releaseKey (Key key) noexcept
{
    if (key >= keyDrum)
        erasing &= ~(1u << (key - keyDrum));
    else if (key == keyAccent)
        accentHeld = false;
    else
        composer.release (key);
}

void DrumtraksEngine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int d = drumOfNote (midiNote); d >= 0)
        playHere (d, false, std::clamp ((int) std::lround (velocity01 * topSetting), 1, topSetting));
}

void DrumtraksEngine::noteOff (int midiNote) noexcept
{
    if (const int d = drumOfNote (midiNote); d >= 0)
        erasing &= ~(1u << d);
}

Display4 DrumtraksEngine::display() const noexcept
{
    if (fullLeft > 0)
        return { 'F', 'U', 'L', 'L' };
    auto d = composer.display (notes, player, isPlaying(), tempoNow());
    if (settingLeft > 0)
    {
        const int value = (int) std::lround (settings.knobs[(size_t) settingShown]);
        d[0] = (char) ('0' + value / 10);
        d[1] = (char) ('0' + value % 10);
    }
    return d;
}

// ---- Sound

void DrumtraksEngine::strike (int drum, int units, int tuning) noexcept
{
    if (units <= 0)
        return;
    const int ch = circuit::channelOf (drum);
    auto& c = channels[(size_t) ch];
    if (c.player.isSounding()) // a counter plays one thing at a time
        c.tail.cut (c.now);
    c.drum = drum;
    c.clock = clocks[(size_t) drum][(size_t) tuning];
    c.level = (float) units / 255.0f;
    c.player.start (recording (chipOf[drum]));
    if (ch == bassChannel)
        bassFilter.hit (volts[(size_t) drum][(size_t) tuning], sampleRate);
    else if (ch == tomChannel)
        tomFilter.hit (volts[(size_t) drum][(size_t) tuning], sampleRate);
    else if (ch == hatChannel)
    {
        hatCharge = circuit::hatVolts (5.0 * c.level);
        hatFilter.s1 = hatFilter.s2 = 0.0;
    }
    else if (ch == snareChannel)
        snareFilter.s1 = snareFilter.s2 = 0.0;
    else if (ch == cymbalChannel)
        cymbalPole.now = 0.0f;
    else
        percussionPole.now = 0.0f;
}

float DrumtraksEngine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();
    for (int* left : { &blinkLeft, &fullLeft, &settingLeft })
        *left -= *left > 0 ? 1 : 0;

    // ---- Time: 24 pulses a beat, each a tick
    const float pulse = clock.next();
    if (std::int64_t lastPulse = 0; clock.takeTimelineLock (lastPulse) && running)
    {
        player.placeAt (notes, lastPulse + 1, notes.playsSong != 0, isOfRecording (composer.function()), panelTempo());
        clockEdge.reset();
    }
    if (clockEdge.process (pulse) && running && transportPlays)
        playTick();

    // ---- Each channel: its counter and converter, then its filter
    float mixed = 0.0f;
    for (int i = 0; i < circuit::numChannels; ++i)
    {
        auto& c = channels[(size_t) i];
        float v = 0.0f;
        if (c.player.isSounding())
        {
            v = c.player.next (c.clock) * (float) circuit::channelGain[i];
            const bool past = c.player.stepsPlayed() > circuit::bytesUntilClosing;
            if (i == hatChannel)
            {
                if (past && c.drum == closedHat)
                    hatCharge *= hatKeep;
                v *= (float) (std::max (0.0, hatCharge - circuit::hatOffsetVolts) / 5.0);
            }
            else
                v *= c.level;
            switch (i)
            {
                case bassChannel:   v = bassFilter.process (v, past); break;
                case snareChannel:  v = snareFilter.process (v); break;
                case tomChannel:    v = tomFilter.process (v, past); break;
                case cymbalChannel: v = cymbalPole.process (v); break;
                case hatChannel:    v = hatFilter.process (v); break;
                default:            v = percussionPole.process (v); break;
            }
            if (! c.player.isSounding()) // what the filter still holds goes down smoothly
                c.tail.cut (std::exchange (v, 0.0f));
            else
                c.tail.watch (v);
        }
        c.now = v + c.tail.next();
        mixed += c.now;
    }

    // ---- The metronome's pulse, through its own knob, and the mixer
    if (clickLeft > 0)
        mixed += 1.2f * clickLevel * k[metronome] * std::sin (3.1415927f * (float) clickLeft-- / (float) clickSamples);
    const float out = softClip (centre.process (mixed) * k[volume] * k[volume] * outputGain);
    bay.write (0, 5.0f * out);
    return out;
}
} // namespace omega::drumtraks
