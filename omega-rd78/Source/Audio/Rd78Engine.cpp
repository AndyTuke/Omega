#include "Audio/Rd78Engine.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::rd78
{
namespace
{
// How loud each voice is, its knob at the middle of its use. The makers' table gives volts for all but the clap; noise and
// short clicks are then set so that the whole sits as it does there by meter.
constexpr float bassMix = 0.60f, snareDrumMix = 0.26f, snareWiresMix = 1.3f, rimshotMix = 0.60f, clapMix = 1.0f, hatMix = 1.6f, crashMix = 1.5f, shakerMix = 1.5f,
                clavesMix = 0.25f, bellMix = 0.42f, highBongoMix = 0.27f, lowBongoMix = 0.29f, congaMix = 0.42f, jinglesMix = 1.7f, scrapeMix = 0.50f, metalMix = 0.55f;

// A level knob's taper: nothing at 0, as made at 0.7, twice that at 1.
float loudness (float knob) noexcept { return 2.0f * knob * knob; }
} // namespace

PatchBay Rd78Engine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

Rd78Engine::Rd78Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
    for (int i = 0; i < numRhythms; ++i)
        sequencer().setPattern (firstRhythm + i, rhythms[(size_t) i].pattern);
}

void Rd78Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);

    // The makers give the time to a tenth of the level: 2.3 time constants.
    const auto ring = [this] (Ring& r, double hz, double toATenth) { r.prepare (sampleRate, hz, toATenth / 2.303); };
    ring (bass, 62.5, 0.100);
    ring (conga, 208.0, 0.150);
    ring (lowBongoRing, 400.0, 0.040);
    ring (highBongoRing, 600.0, 0.040);
    ring (snareDrum, 340.0, 0.060);
    ring (rimshotRing, 1480.0, 0.005);
    ring (clavesRing, 2630.0, 0.018);

    const auto envelope = [this] (StruckCapacitor& c, double timeConstant) { c.prepare (sampleRate, 0.0004); c.setTimeConstant (timeConstant); };
    envelope (hat, 0.027);
    envelope (crash, 0.200);
    envelope (crashStart, 0.008);
    envelope (shaker, 0.0082);
    envelope (snareWires, 0.027);
    envelope (jingles, 0.095);
    hissCoil.tune (sampleRate, 9100.0, 2.2f);
    wiresCoil.tune (sampleRate, 7000.0, 0.75f);
    jinglesCoil.tune (sampleRate, 8000.0, 4.0f);
    shortScrape.prepare (sampleRate, 6126.0, 0.0005, 0.0);
    longScrape.prepare (sampleRate, 6126.0, 0.0005, 0.0);
    bell.prepare (sampleRate);
    metal.prepare (sampleRate);
    hands.prepare (sampleRate);
    noise.setSeed (0x1978cafeu);
    noiseGain = (float) std::sqrt (sampleRate / 96000.0); // white noise spreads over the whole band, so a coil hears less of it at higher rates

    accentLift.prepare (sampleRate, 0.003); // slow enough not to click on what is still ringing
    accentLift.setTimeConstant (0.090);
    centre.prepare (sampleRate);
    pending.fill (0.0f);
    voiceNow.fill (0.0f);
    fade = fadeSmooth = 1.0f;
    fadeSmoothing = (float) (1.0 - std::exp (-1.0 / (0.004 * sampleRate)));
    fadingOut = false;
    bay.clear();

    player.prepare (sampleRate);
    variation.reset();
    syncEdge.reset();
    syncSteps.prepare (sampleRate);
    tapped = false;
}

void Rd78Engine::setSettings (const Settings& s)
{
    if (s.run && ! settings.run)
    {
        if (! fadingOut) // START pressed during a fade out: it comes back up from where it was
        {
            syncSteps.reset(); // the next pulse is step 1
            variation.reset();
            fade = s.fadeIn == fadeOff ? 1.0f : 0.0f;
        }
        fadingOut = false;
    }
    else if (settings.run && ! s.run)
        fadingOut = s.fadeOut != fadeOff && player.isRunning();
    settings = s;
    if (settings.fadeOut == fadeOff)
        fadingOut = false;
    knobs.setTargets (settings.knobs);

    mutedVoices = 0;
    for (size_t i = 0; i < mutedBy.size(); ++i)
        if ((settings.muted >> i & 1u) != 0)
            mutedVoices |= 1u << (mutedBy[i] + 1);
    if (isMuted (guiro))
        mutedVoices |= 1u << (longGuiro + 1);

    sequencer().selectPattern (settings.mode == playRhythm ? firstRhythm + settings.rhythm : settings.pattern);
    player.setSettings ({ settings.run || fadingOut, settings.hostSync });
}

int Rd78Engine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 35: case 36: return bassDrum;
        case 37: return rimshot;
        case 38: case 40: return snare;
        case 39: return clap;
        case 42: case 44: case 46: return hiHat;
        case 49: case 51: case 57: return cymbal;
        case 54: return tambourine;
        case 56: return cowbell;
        case 60: return highBongo;
        case 61: return lowBongo;
        case 62: case 63: case 64: return lowConga;
        case 70: return maracas;
        case 73: return guiro;
        case 74: return longGuiro;
        case 75: return claves;
        case 80: case 81: return metallicBeat;
        default: return -1;
    }
}

void Rd78Engine::hit (int voice, float velocity01) noexcept { pending[(size_t) voice] = std::clamp (velocity01, 0.0f, 1.0f); }

void Rd78Engine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int voice = voiceOfNote (midiNote); voice >= 0)
        hit (voice, velocity01);
}

void Rd78Engine::strike (int voice, float velocity) noexcept
{
    // A scrape lasts by the tempo, between limits that keep it a scrape.
    const auto beats = [this] (double quarters, double shortest, double longest)
    {
        return (int) std::clamp (quarters * player.currentStepSamples() * stepsPerQuarter(), shortest * sampleRate, longest * sampleRate);
    };
    switch (voice)
    {
        case bassDrum:     bass.hit (velocity); break;
        case snare:        snareDrum.hit (velocity); snareWires.hit (velocity); break;
        case rimshot:      rimshotRing.hit (velocity); break;
        case clap:         hands.hit (velocity); break;
        case hiHat:        hat.hit (velocity); break;
        case cymbal:       crash.hit (velocity); crashStart.hit (velocity); break;
        case maracas:      shaker.hit (velocity); break;
        case claves:       clavesRing.hit (velocity); break;
        case cowbell:      bell.hit (velocity); break;
        case highBongo:    highBongoRing.hit (velocity); break;
        case lowBongo:     lowBongoRing.hit (velocity); break;
        case lowConga:     conga.hit (velocity); break;
        case tambourine:   jingles.hit (velocity); break;
        case guiro:        shortScrape.scrape (velocity, beats (0.2, 0.05, 0.12)); break;
        case longGuiro:    longScrape.scrape (velocity, beats (0.7, 0.15, 0.45)); break;
        case metallicBeat: metal.hit (velocity); break;
        default: break;
    }
}

void Rd78Engine::play (const DrumSequencer::Hits& hits) noexcept
{
    for (int v = 0; v < numVoices; ++v)
        if (hits.has (v) && ! isMuted (v))
            hit (v, 1.0f);
    // In RHYTHM the metallic beat goes along with the cymbal and hi-hat.
    if (sequencer().playingPattern() >= firstRhythm && ! isMuted (metallicBeat) && ((hits.has (cymbal) && ! isMuted (cymbal)) || (hits.has (hiHat) && ! isMuted (hiHat))))
        hit (metallicBeat, 1.0f);
    if (hits.accent && ! isMuted (accentRow))
        accentLift.hit (1.0f);
}

// What the tambourine and guiro do under every rhythm, and the metallic beat with nothing to go along with.
void Rd78Engine::playAddedVoices() noexcept
{
    const int perQuarter = stepsPerQuarter(), step = sequencer().playingStep(), within = step % perQuarter, beat = step / perQuarter;
    const bool onTheBeat = within == 0, after = perQuarter == 3 ? within == 2 : within * 2 == perQuarter; // "and", swung over triplets
    const auto add = [this] (Voice v) { if (! isMuted (v)) hit (v, 1.0f); };
    if (beat % 2 == 1 && (onTheBeat || (after && beat == 3)))
        add (tambourine);
    if (onTheBeat && beat % 2 == 0)
        add (longGuiro);
    if (beat % 2 == 1 && (onTheBeat || after))
        add (guiro);
    if (isMuted (cymbal) && isMuted (hiHat) && (onTheBeat || after))
        add (metallicBeat);
}

void Rd78Engine::recordTap() noexcept
{
    if (settings.voice < 0)
        accentLift.hit (1.0f);
    else
        hit (settings.voice, 1.0f);
    if (settings.mode != writePattern || sequencer().playingPattern() >= firstRhythm) // the last bar of a rhythm may still be playing
        return;
    if (const int step = player.stepForHit (std::max (0, settings.voice)); step >= 0)
        setStep (sequencer(), sequencer().playingPattern(), settings.voice, step, true);
}

// FADE IN from START, FADE OUT after STOP, so many sixteenths long at the tempo that plays.
float Rd78Engine::nextFade() noexcept
{
    const double sixteenth = player.currentStepSamples() * stepsPerQuarter() / 4.0;
    if (fadingOut)
    {
        fade -= (float) (1.0 / ((settings.fadeOut == fadeShort ? 8.0 : 32.0) * sixteenth));
        if (fade <= 0.0f)
        {
            fade = 0.0f;
            if (fadeSmooth < 1.0e-3f) // all gone: now it stops, and is ready for drums played by hand
            {
                fadingOut = false;
                player.setSettings ({ settings.run, settings.hostSync });
            }
        }
    }
    else if (! settings.run)
        fade = 1.0f;
    else if (fade < 1.0f && player.isRunning() && player.playingStep() >= 0)
        fade = settings.fadeIn == fadeOff ? 1.0f : std::min (1.0f, fade + (float) (1.0 / ((settings.fadeIn == fadeShort ? 8.0 : 48.0) * sixteenth)));
    fadeSmooth += fadeSmoothing * (fade * fade - fadeSmooth); // squared, so it sounds even all the way
    return fadeSmooth;
}

float Rd78Engine::tick() noexcept
{
    const auto& k = knobs.next();
    const int rate = syncRates[(size_t) settings.syncRate];
    const float steps = syncSteps.next (syncEdge.process (bay.read (inSync)), rate == 0 ? 1.0 : (double) stepsPerQuarter() / rate, clockHighVolts);
    if (player.next ((double) k[tempo], settings.waitForSync || bay.isCabled (inSync), steps))
    {
        const int now = sequencer().playingPattern();
        const VariationBar::Settings how { settings.variation, settings.variationAuto, variationBars[(size_t) settings.every] };
        // RHYTHM changes A to B and B to A: the next rhythm along, or the pattern on the same key of the other group.
        const auto& other = now >= firstRhythm ? rhythms[(size_t) ((now - firstRhythm) ^ 1)].pattern : otherPattern;
        if (now < firstRhythm && settings.variation == otherRhythm)
            otherPattern = sequencer().pattern (now ^ 16);
        const bool varied = variation.step (how, sequencer(), other);
        if (! varied)
            play (player.hits());
        if (now >= firstRhythm && ! (varied && settings.variation == silentBar))
            playAddedVoices();
    }
    if (player.isRunning() && variation.next (player.placeInStep()))
        play (variation.hits());
    if (tapped)
        recordTap();
    tapped = false;
    bay.write (outSync, player.isClockHigh() ? 5.0f : 0.0f);

    // ---- What is struck
    for (int v = 0; v < numVoices; ++v)
        if (pending[(size_t) v] > 0.0f)
        {
            strike (v, pending[(size_t) v]);
            pending[(size_t) v] = 0.0f;
        }

    // ---- The voices
    const float hiss = noise.next() * noiseGain;
    // BALANCE: the bass drum at one end, the hi-hat, cymbal and maracas at the other, all of both in the middle.
    const float lowShare = std::min (1.0f, 2.0f * (1.0f - k[balance])), highShare = std::min (1.0f, 2.0f * k[balance]);
    const float plates = loudness (k[cymbalHatLevel]), bongos = loudness (k[bongoLevel]), wood = loudness (k[claveBellLevel]), crack = loudness (k[clapRimLevel]);
    auto& out = voiceNow;
    out[bassDrum] = bass.next() * bassMix * loudness (k[bassLevel]) * lowShare;
    out[snare] = (snareDrum.next() * snareDrumMix + wiresCoil.next (hiss * snareWires.next()) * snareWiresMix) * loudness (k[snareLevel]);
    out[rimshot] = rimshotRing.next() * rimshotMix * crack;
    out[clap] = hands.next (hiss) * clapMix * 3.0f * crack;
    // One coil for three envelopes: what each puts in is measured before it, for the panel and the tests.
    const float hatIn = hat.next() * hatMix * plates, crashIn = (0.55f * crash.next() + 0.45f * crashStart.next()) * crashMix * plates,
                shakerIn = shaker.next() * shakerMix * loudness (k[maracasLevel]);
    const float shared = hissCoil.next (hiss * (hatIn + crashIn + shakerIn)) * highShare;
    const float all = hatIn + crashIn + shakerIn, share = all > 1.0e-6f ? 1.0f / all : 0.0f;
    out[hiHat] = shared * hatIn * share;
    out[cymbal] = shared * crashIn * share;
    out[maracas] = shared * shakerIn * share;
    out[claves] = clavesRing.next() * clavesMix * wood;
    out[cowbell] = bell.next() * bellMix * wood;
    out[highBongo] = highBongoRing.next() * highBongoMix * bongos;
    out[lowBongo] = lowBongoRing.next() * lowBongoMix * bongos;
    out[lowConga] = conga.next() * congaMix * bongos;
    out[tambourine] = jinglesCoil.next (hiss * jingles.next()) * jinglesMix * loudness (k[tambourineLevel]);
    out[guiro] = shortScrape.next (125.0) * scrapeMix * loudness (k[guiroLevel]);
    out[longGuiro] = longScrape.next (77.0) * scrapeMix * loudness (k[guiroLevel]);
    out[metallicBeat] = metal.next() * metalMix * loudness (k[metallicLevel]);

    float mixed = shared;
    for (int v = 0; v < numVoices; ++v)
    {
        const float left = apart.split (v, out[(size_t) v]);
        mixed += v == hiHat || v == cymbal || v == maracas ? left - out[(size_t) v] : left; // those three are in there already
    }

    // ---- One amplifier: accents open it for a moment, up to 8 dB; the fades close it
    const float lift = 0.6f * (1.0f + 1.5f * k[accent] * accentLift.next()), fadeNow = nextFade();
    apart.finish (1.1f * 1.2f * lift * fadeNow * k[volume]);
    const float sound = std::tanh (1.1f * lift * mixed) * fadeNow;
    const float mix = softClip (centre.process (sound) * k[volume] * 1.2f);
    bay.write (outMix, 5.0f * mix);
    return mix;
}
} // namespace omega::rd78
