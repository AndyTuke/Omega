#include "Audio/LmDrumEngine.h"
#include "Audio/LmDrumCircuit.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::lmdrum
{
namespace
{
struct Jack { const char* id; const char* label; };
constexpr Jack voiceJacks[numVoices] = {
    { "bass", "BASS" }, { "snare", "SNARE" }, { "sidestick", "SIDESTICK" }, { "closedHat", "CLOSED HAT" }, { "openHat", "OPEN HAT" },
    { "hiTom", "HI TOM" }, { "midTom", "MID TOM" }, { "loTom", "LO TOM" }, { "ride", "RIDE" }, { "crash", "CRASH" }, { "cabasa", "CABASA" },
    { "tambourine", "TAMB" }, { "hiConga", "HI CONGA" }, { "loConga", "LO CONGA" }, { "cowbell", "COWBELL" }, { "claps", "CLAPS" } };
// The mixer's amplifiers run out at about 13 V, 2.6 times a drum's own 5 V; mixLevel then puts a busy bar's peaks near full scale.
constexpr float amplifierLimit = 2.6f, mixLevel = 1.8f;

double onePole (double hz, double sampleRate) noexcept { return 1.0 - std::exp (-6.283185307179586 * hz / sampleRate); }
} // namespace

// ---- The closing filter

void LmDrumEngine::ClosingFilter::prepare (double rate, double capacitor) noexcept
{
    picofarads = capacitor;
    filter.prepare (rate);
    filter.setResonance (0.0f);
    filter.setDrive (0.3f); // the chip has room to spare for a converter's 5 V
    charging = 1.0 - std::exp (-1.0 / (circuit::filterOpenSeconds * rate));
    emptying = std::exp (-1.0 / (circuit::filterShutSeconds * rate));
    hitSamples = (int) (circuit::hitSeconds * rate);
    hitLeft = 0;
    charge = 0.0;
}

void LmDrumEngine::ClosingFilter::hit() noexcept
{
    filter.reset();
    hitLeft = hitSamples;
}

float LmDrumEngine::ClosingFilter::process (float in) noexcept
{
    if (hitLeft > 0)
    {
        charge += charging * (1.0 - charge);
        --hitLeft;
    }
    else
        charge *= emptying;
    filter.setCutoff (circuit::filterHz (picofarads, charge));
    return filter.process (in);
}

// ---- Setting up

PatchBay LmDrumEngine::makePatchBay()
{
    using K = JackKind;
    std::vector<JackDef> outs, ins;
    for (const auto& j : voiceJacks)
        ins.push_back ({ j.id, j.label, K::gate });
    ins.push_back ({ "snareCv", "SNARE CV", K::cv });
    ins.push_back ({ "tomCv", "TOM CV", K::cv });
    ins.push_back ({ "filterCv", "FILTER CV", K::cv });
    ins.push_back ({ "sync", "SYNC IN", K::clock });
    static constexpr const char* labels[numChannels] = { "BASS", "SNARE", "SIDESTICK", "HI-HAT", "HI TOM", "MID TOM", "LO TOM", "RIDE", "CRASH",
                                                         "CABASA", "TAMB", "HI CONGA", "LO CONGA", "COWBELL", "CLAPS" };
    for (int c = 0; c < numChannels; ++c)
        outs.push_back ({ channelNames[c].id, labels[c], K::audio });
    outs.push_back ({ "mixLeft", "MIX L", K::audio });
    outs.push_back ({ "mixRight", "MIX R", K::audio });
    outs.push_back ({ "clock", "CLOCK", K::clock });
    return PatchBay (std::move (outs), std::move (ins));
}

LmDrumEngine::LmDrumEngine() : bay (makePatchBay())
{
    recording (bassChip); // makes them all now, off the audio thread
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
}

void LmDrumEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    player.prepare (sampleRate);
    knobs.prepare (sampleRate, settings.knobs);
    setSettings (settings);
    knobs.prepare (sampleRate, knobs.next()); // begins at the sliders' gains, and takes the next settings at once

    for (auto& c : cores)
    {
        c.player.prepare (sampleRate);
        c.level = 0.0f;
    }
    settledFor.fill (0.0);
    for (auto& t : tails)
        t.prepare (sampleRate);
    bassFilter.prepare (sampleRate, circuit::bassFilterPicofarads);
    tomFilter.prepare (sampleRate, circuit::tomFilterPicofarads);
    hatHitSamples = (int) (circuit::hitSeconds * sampleRate);
    hatHitLeft = 0;
    hatCharge = 0.0f;
    hatOpen = false;
    setHatDecay();

    pending.fill (0.0f);
    channelNow.fill (0.0f);
    jackNow.fill (0.0f);
    for (auto& t : triggers)
        t.reset();
    jackSmoothing = (float) onePole (15900.0, sampleRate); // 1k and 0.01 uF at a jack, and 10k and 1000 pF at the mix
    for (auto& m : mixAmplifiers)
    {
        m.now = 0.0f;
        m.centre.prepare (sampleRate);
    }
    clickSamples = (int) (0.001 * sampleRate);
    clickLeft = 0;

    for (int c = 0; c < numChannels; ++c)
    {
        sends[(size_t) c].prepare (sampleRate);
        sends[(size_t) c].snapTo ((settings.sent >> c & 1u) != 0 ? 1.0f : 0.0f);
    }
    shaper.prepare (sampleRate);
    for (auto& f : filters)
    {
        f.prepare (sampleRate);
        f.setDrive (0.5f);
    }
    filterIn.prepare (sampleRate);
    filterIn.snapTo (settings.filterOn ? 1.0f : 0.0f);
    filterHigh.prepare (sampleRate);
    filterHigh.snapTo (settings.highPass ? 1.0f : 0.0f);
    sentPeak = 0.0f;
    sentFall = (float) std::exp (-1.0 / (0.15 * sampleRate));
    fillWanted = crashNext = triggerWas = false;
    fillSteps = 0;
    repeatStep = repeatPart = -1;
    repeatIn = 0;
    bay.clear();
}

void LmDrumEngine::setSettings (const Settings& s)
{
    settings = s;
    auto targets = settings.knobs;
    for (int c = 0; c < numChannels; ++c)
    {
        const auto [left, right] = circuit::mixerGains (c, settings.knobs[(size_t) c], settings.knobs[(size_t) (firstPan + c)]);
        targets[(size_t) c] = (float) left;
        targets[(size_t) (firstPan + c)] = (float) right;
    }
    const auto clickGains = circuit::mixerGains (bassOut, settings.knobs[clickLevel], settings.knobs[clickPan]); // no resistor before its slider either
    targets[clickLevel] = (float) clickGains.left;
    targets[clickPan] = (float) clickGains.right;
    knobs.setTargets (targets);
    setHatDecay();
    for (int c = 0; c < numChannels; ++c)
        sends[(size_t) c].setTarget ((settings.sent >> c & 1u) != 0 ? 1.0f : 0.0f);
    filterIn.setTarget (settings.filterOn ? 1.0f : 0.0f);
    filterHigh.setTarget (settings.highPass ? 1.0f : 0.0f);
    player.setSettings ({ settings.run, settings.hostSync, 2.0f * settings.knobs[swing] - 1.0f, settings.trigger ? settings.stepRepeat : 0 });
}

void LmDrumEngine::setHatDecay() noexcept
{
    hatKeep = (float) std::exp (-1.0 / (circuit::hatSeconds (hatOpen, settings.knobs[hatDecay]) * sampleRate));
}

int LmDrumEngine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bass;
        case 37: return sidestick;
        case 38: case 40: return snare;
        case 39: return claps;
        case 42: case 44: return closedHat;
        case 46: return openHat;
        case 41: case 43: case 45: return loTom;
        case 47: case 48: return midTom;
        case 50: return hiTom;
        case 49: case 57: return crash;
        case 51: case 59: return ride;
        case 54: return tambourine;
        case 56: return cowbell;
        case 62: case 63: return hiConga;
        case 64: return loConga;
        case 69: return cabasa;
        default: return -1;
    }
}

// ---- Playing

void LmDrumEngine::hit (int voice, float velocity01) noexcept { pending[(size_t) voice] = std::clamp (velocity01, 0.0f, 1.0f); }

void LmDrumEngine::play (int voice, float velocity01) noexcept
{
    hit (voice, velocity01);
    if (! settings.recording)
        return;
    if (const int step = player.stepForHit (voice); step >= 0)
        setStep (sequencer(), sequencer().playingPattern(), voice, step, velocity01 < softBelow ? Loudness::soft : Loudness::loud);
}

void LmDrumEngine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int voice = voiceOfNote (midiNote); voice >= 0)
        play (voice, velocity01);
}

void LmDrumEngine::strike (int voice, float velocity) noexcept
{
    // Which chip each voice plays, on which counter, to which output.
    struct Route { CoreIndex core; Recording chip; Channel channel; };
    static constexpr Route routes[numVoices] = {
        { bassCore, bassChip, bassOut },             { snareCore, snareChip, snareOut },
        { snareCore, sidestickChip, sidestickOut },  { hatCore, hatChip, hiHatOut },
        { hatCore, hatChip, hiHatOut },              { tomCore, tomChip, hiTomOut },
        { tomCore, tomChip, midTomOut },             { tomCore, tomChip, loTomOut },
        { rideCore, rideChip, rideOut },             { crashCore, crashChip, crashOut },
        { cabasaCore, cabasaChip, cabasaOut },       { tambourineCore, tambourineChip, tambourineOut },
        { tomCore, congaChip, hiCongaOut },          { tomCore, congaChip, loCongaOut },
        { cowbellCore, cowbellChip, cowbellOut },    { clapsCore, clapsChip, clapsOut } };
    if (isSilenced (channelOf (voice)))
        return; // it does not cut a drum it shares a counter with either
    const auto& r = routes[voice];
    auto& core = cores[(size_t) r.core];

    // A counter plays one thing at a time: what it was playing is cut off, wherever that was going.
    if (core.player.isSounding())
        tails[(size_t) core.channel].cut (channelNow[(size_t) core.channel]);
    core.player.start (recording (r.chip));
    core.channel = r.channel;
    core.level = circuit::loudness (velocity);

    if (r.core == bassCore)
        bassFilter.hit();
    else if (r.core == tomCore)
    {
        tomFilter.hit();
        tuneKnob = voice == hiTom ? hiTomTune : voice == midTom ? midTomTune : voice == loTom ? loTomTune : voice == hiConga ? hiCongaTune : loCongaTune;
    }
    else if (r.core == hatCore)
    {
        hatOpen = voice == openHat;
        hatHitLeft = hatHitSamples;
        setHatDecay();
    }
}

// One step of the pattern, or of a fill in its place.
void LmDrumEngine::playStep() noexcept
{
    auto hits = player.hits();
    const int now = player.playingStep(), perQuarter = sequencer().stepsPerQuarter();
    if (settings.click && now % perQuarter == 0)
        clickLeft = clickSamples;

    if (crashNext)
    {
        hits.voices |= 1u << crash | 1u << bass;
        hits.soft &= ~(1u << crash | 1u << bass);
        crashNext = false;
    }
    if (fillWanted)
    {
        const int bar = 4 * perQuarter, end = std::min (sequencer().lengthOf (sequencer().playingPattern()), (now / bar + 1) * bar);
        if (end - now >= std::min (2, bar)) // too late for this bar: wait for the next
        {
            fillWanted = false;
            fillSteps = fillLength = end - now;
        }
    }
    if (fillSteps > 0)
    {
        hits = fillHits (hits, fillLength - fillSteps, fillLength, dice);
        crashNext = --fillSteps == 0;
    }

    for (int v = 0; v < numVoices; ++v)
        if (hits.has (v))
            hit (v, hits.isSoft (v) ? softVelocity : 1.0f);
}

// While TRIGGER is held. Note repeat keeps to the parts of the step when the sequencer runs, to the tempo when it does not.
void LmDrumEngine::playRepeats() noexcept
{
    const bool pressed = settings.trigger && ! triggerWas;
    triggerWas = settings.trigger;
    if (! settings.trigger)
        return;
    const int parts = settings.noteRepeat;
    if (parts == 0)
    {
        if (pressed && settings.stepRepeat == 0)
            play (settings.chosen, 1.0f);
        return;
    }
    if (! player.isRunning())
    {
        if (pressed || --repeatIn <= 0)
        {
            play (settings.chosen, 1.0f);
            repeatIn = (int) (sampleRate * 60.0 / ((double) knobs[tempo] * sequencer().stepsPerQuarter() * parts));
        }
        return;
    }
    const float place = player.placeInStep();
    const int step = player.playingStep(), part = place < 0.0f ? -1 : std::min (parts - 1, (int) (place * (float) parts));
    if (part >= 0 && ! pressed && (step != repeatStep || part != repeatPart))
    {
        if (part == 0) play (settings.chosen, 1.0f); // so that recording keeps it
        else           hit (settings.chosen, 1.0f);
    }
    if (part >= 0)
    {
        repeatStep = step;
        repeatPart = part;
    }
}

StereoSample LmDrumEngine::shapeAndFilter (StereoSample in) noexcept
{
    const float size = std::max (std::fabs (in.left), std::fabs (in.right));
    sentPeak = std::max (size, sentPeak * sentFall);
    in = in * shaper.gainFor (size, knobs[attack], knobs[sustain]);

    const float wet = filterIn.next(), high = filterHigh.next();
    if (wet < 1.0e-5f)
        return in;
    const double hz = (double) knobs[cutoff] * std::exp2 ((double) bay.read (inFilterCv)); // a volt an octave
    const auto filtered = [&] (LadderFilter& f, float v)
    {
        f.setCutoff (hz);
        f.setResonance (0.98f * knobs[resonance]);
        const float low = f.process (v);
        return v + wet * (low + high * (f.highPass() - low) - v);
    };
    return { filtered (filters[0], in.left), filtered (filters[1], in.right) };
}

StereoSample LmDrumEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- The sequencer
    if (player.next ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
        playStep();
    if (! player.isRunning())
    {
        fillWanted = crashNext = false;
        fillSteps = 0;
    }
    playRepeats();
    bay.write (outClock, player.isClockHigh() ? clockHighVolts : 0.0f);

    // ---- What is struck
    for (int v = 0; v < numVoices; ++v)
    {
        if (triggers[(size_t) v].process (bay.read (inTrigger1 + v)))
            hit (v, 1.0f);
        if (pending[(size_t) v] > 0.0f)
        {
            strike (v, pending[(size_t) v]);
            pending[(size_t) v] = 0.0f;
        }
    }

    // ---- The hi-hat's envelope: full while the hit lasts, then its capacitor empties
    if (hatHitLeft > 0)
    {
        hatCharge = 1.0f;
        --hatHitLeft;
    }
    else
        hatCharge *= hatKeep;

    // ---- Counters, converters and what follows each
    std::array<float, numChannels> now {};
    for (int c = 0; c < numCores; ++c)
    {
        auto& core = cores[(size_t) c];
        if (! core.player.isSounding())
            continue;
        double clock = k[drumClock];
        if (c == snareCore)
            clock = circuit::snareClockHz (k[snareTune], bay.read (inSnareCv));
        else if (c == tomCore)
            clock = circuit::tomClockHz (k[(size_t) tuneKnob], bay.read (inTomCv));
        else if (clock != settledFor[(size_t) c])
        {
            core.player.setSettling ((float) circuit::settlingShare (circuit::holdPicofarads (core.channel), clock));
            settledFor[(size_t) c] = clock;
        }

        float v = core.level * core.player.next (clock);
        if (c == bassCore)     v = -bassFilter.process (v); // an inverting amplifier follows it
        else if (c == tomCore) v = tomFilter.process (v);
        else if (c == hatCore) v *= hatCharge;
        now[(size_t) core.channel] = v;
    }

    // ---- The outputs and the mixer
    std::array<float, 2> mixed {};
    StereoSample sent;
    for (int c = 0; c < numChannels; ++c)
    {
        const float v = now[(size_t) c] + tails[(size_t) c].next();
        channelNow[(size_t) c] = v;
        const float left = v * k[(size_t) c], right = v * k[(size_t) (firstPan + c)], away = sends[(size_t) c].next();
        mixed[0] += (1.0f - away) * left;
        mixed[1] += (1.0f - away) * right;
        sent.left += away * left;
        sent.right += away * right;

        // A drum that shares the converter has a capacitor at its jack too, except the bass.
        const bool smoothed = c == hiHatOut || (c >= rideOut && c != hiCongaOut && c != loCongaOut);
        auto& jack = jackNow[(size_t) c];
        jack = smoothed ? jack + jackSmoothing * (v - jack) : v;
        bay.write (outChannel1 + c, 5.0f * jack);
    }
    sent = shapeAndFilter (sent);
    mixed[0] += sent.left;
    mixed[1] += sent.right;

    // The metronome: one pulse of a thousandth of a second.
    if (clickLeft > 0)
    {
        const float click = std::sin (3.1415927f * (float) clickLeft-- / (float) clickSamples);
        mixed[0] += k[clickLevel] * click;
        mixed[1] += k[clickPan] * click;
    }

    StereoSample out;
    for (size_t side = 0; side < 2; ++side)
    {
        auto& m = mixAmplifiers[side];
        const float sum = amplifierLimit * softClip (mixed[side] / amplifierLimit);
        m.now += jackSmoothing * (sum - m.now);
        const float v = softClip (m.centre.process (m.now) * k[volume] * mixLevel);
        (side == 0 ? out.left : out.right) = v;
        bay.write (outMixLeft + (int) side, 5.0f * v);
    }
    return out;
}
} // namespace omega::lmdrum
