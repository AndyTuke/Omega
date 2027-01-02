#include "Audio/BmxEngine.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::bmx
{
namespace
{
constexpr float mixLevel = 1.8f; // for the family's loudness (docs/design-plugin-family.md)
} // namespace

// ---- Setting up

BmxEngine::BmxEngine()
{
    recording (bassChip); // makes them all now, off the audio thread
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
}

void BmxEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    player.prepare (sampleRate);
    knobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);
    setSettings (settings);
    knobs.prepare (sampleRate, knobs.next()); // begins at the faders' gains, and takes the next settings at once

    for (int i = 0; i < numCards; ++i)
    {
        auto& c = cards[(size_t) i];
        c.player.prepare (sampleRate);
        c.tail.prepare (sampleRate, 0.003);
        for (int s = 0; s < circuit::filterStages; ++s)
        {
            const auto stage = circuit::filterStage (circuit::parts[i].bright, s);
            c.filter[(size_t) s].set (stage.hz, stage.q, sampleRate);
            c.filter[(size_t) s].reset();
        }
        c.envelope = 0.0;
        c.converted = c.out = 0.0f;
        sends[(size_t) i].prepare (sampleRate);
        sends[(size_t) i].snapTo ((settings.sent >> i & 1u) != 0 ? 1.0f : 0.0f);
    }
    pending.fill (0.0f);
    for (auto& c : centres)
        c.prepare (sampleRate);
    metronome.prepare (sampleRate, 0.001);
    sendSection.prepare (sampleRate, settings.filterOn, settings.highPass);
    autofill.stop();
    repeats.reset();
}

void BmxEngine::setSettings (const Settings& s)
{
    settings = s;
    auto targets = settings.knobs;
    for (int c = 0; c < numCards; ++c)
    {
        const auto [left, right] = circuit::mixerGains (settings.knobs[(size_t) (firstLevel + c)], settings.knobs[(size_t) (firstPan + c)]);
        targets[(size_t) (firstLevel + c)] = (float) left;
        targets[(size_t) (firstPan + c)] = (float) right;
        const double decay = settings.knobs[(size_t) (firstDecay + c)];
        fallPerSample[(size_t) c] = circuit::playsToItsEnd (decay)
                                        ? 0.0 : 1.0e3 / (circuit::emptyingKilohms (c) * circuit::decayMicrofarads (decay) * sampleRate);
        sends[(size_t) c].setTarget ((settings.sent >> c & 1u) != 0 ? 1.0f : 0.0f);
    }
    targets[clickLevel] = (float) circuit::mixerGains (settings.knobs[clickLevel], 0.0).left;
    knobs.setTargets (targets);
    sendSection.set (settings.filterOn, settings.highPass);
    player.setSettings ({ settings.run, settings.hostSync, 2.0f * settings.knobs[swing] - 1.0f, settings.trigger ? settings.stepRepeat : 0 });
}

int BmxEngine::voiceOfNote (int midiNote) noexcept
{
    switch (midiNote)
    {
        case 34: return bass1;
        case 35: return bass2;
        case 36: return bass3;
        case 31: return snare1;
        case 40: return snare2;
        case 38: return snare3;
        case 42: return closedHat;
        case 44: return accentHat;
        case 46: return openHat;
        case 50: return tom1;
        case 48: return tom2;
        case 47: return tom3;
        case 45: return tom4;
        case 43: return tom5;
        case 41: return tom6;
        case 59: return ride1;
        case 51: case 53: return ride2;
        case 49: case 55: case 57: return crash;
        case 58: return tambourine1;
        case 54: return tambourine2;
        case 37: return rimshot;
        case 69: return shaker1;
        case 70: case 82: return shaker2;
        case 39: return claps;
        default: return -1;
    }
}

// ---- Playing

void BmxEngine::hit (int voice, float velocity01) noexcept { pending[(size_t) voice] = std::clamp (velocity01, 0.0f, 1.0f); }

void BmxEngine::play (int voice, float velocity01) noexcept
{
    hit (voice, velocity01);
    if (! settings.recording)
        return;
    if (const int step = player.stepForHit (voice); step >= 0)
        setStep (sequencer(), sequencer().playingPattern(), voice, step, velocity01 < softBelow ? Loudness::soft : Loudness::loud);
}

void BmxEngine::noteOn (int midiNote, float velocity01) noexcept
{
    if (const int voice = voiceOfNote (midiNote); voice >= 0)
        play (voice, velocity01);
}

void BmxEngine::strike (int voice, float velocity) noexcept
{
    static constexpr Recording chips[numVoices] = {
        bassChip, bassChip, bassChip, snareChip, snareChip, snareChip, hatChip, hatChip, hatChip, highTomChip, highTomChip, highTomChip,
        lowTomChip, lowTomChip, lowTomChip, rideChip, rideChip, crashChip, tambourineChip, tambourineChip, rimshotChip, shakerChip, shakerChip, clapsChip };
    const int card = cardOf (voice);
    if (isSilenced (card))
        return; // it does not cut what its card is playing either
    auto& c = cards[(size_t) card];
    if (c.player.isSounding())
        c.tail.cut (c.converted);
    c.player.start (recording (chips[voice]));
    c.divider = circuit::dividerFor (voice);
    c.envelope = circuit::fullVolts;
    c.held = circuit::stepsHeld (voice);
    c.pitch = circuit::pitchRatio (voice);
    c.velocity = circuit::loudness (velocity);
}

// One step of the pattern, or of a fill in its place.
void BmxEngine::playStep() noexcept
{
    const int now = player.playingStep();
    if (settings.click && now % sequencer().stepsPerQuarter() == 0)
        metronome.start();
    const auto hits = autofill.process (player.hits(), now, sequencer(), 1u << crash | 1u << bass3,
                                        [this] (const auto& from, int at, int length) { return fillHits (from, at, length, dice); });
    for (int v = 0; v < numVoices; ++v)
        if (hits.has (v))
            hit (v, hits.isSoft (v) ? softVelocity : 1.0f);
}

// A counter, its converter and the filter behind it.
float BmxEngine::cardSample (int card) noexcept
{
    auto& c = cards[(size_t) card];
    const auto i = (size_t) card;
    float v = c.tail.next();
    if (c.player.isSounding())
    {
        const double volts = c.divider.at (c.envelope);
        if (c.player.stepsPlayed() >= c.held)
            c.envelope -= fallPerSample[i] * (c.envelope - volts);

        float now = c.player.next (circuit::parts[card].clockHz * c.pitch * std::exp2 ((double) knobs[firstTune + i] / 12.0));
        if (const float bits = knobs[firstBits + i]; bits < 11.99f)
        {
            const float steps = std::exp2 (bits - 1.0f);
            now = std::round (now * steps) / steps;
        }
        c.converted = now * c.velocity * (float) (volts / circuit::loudestVolts);
        c.tail.watch (c.converted);
        v += c.converted;
    }
    double filtered = v;
    for (auto& stage : c.filter)
        filtered = stage.process (filtered);
    v = (float) filtered;

    // DRIVE: up to 26 dB into a soft clipper, brought back down so that it thickens more than it gets louder.
    if (const float drive = knobs[firstDrive + i]; drive > 1.0e-4f)
    {
        const float gain = std::exp (3.0f * drive);
        v += std::min (1.0f, 10.0f * drive) * (softClip (gain * v) * std::pow (gain, -0.35f) - v);
    }
    return c.out = v;
}

StereoSample BmxEngine::tick() noexcept
{
    const auto& k = knobs.next();

    // ---- The sequencer
    if (player.next ((double) k[tempo], false, 0.0f))
        playStep();
    if (! player.isRunning())
        autofill.stop();
    repeats.tick (settings.trigger, settings.noteRepeat, settings.stepRepeat, player,
                  settings.trigger ? sampleRate * 60.0 / ((double) k[tempo] * sequencer().stepsPerQuarter()) : 0.0,
                  [this] { play (settings.chosen, 1.0f); }, [this] { hit (settings.chosen, 1.0f); });

    // ---- What is struck. Two pads of a card at once: the lower, louder one, as its switches on the original both close.
    for (int v = 0; v < numVoices; ++v)
        if (pending[(size_t) v] > 0.0f)
        {
            strike (v, pending[(size_t) v]);
            pending[(size_t) v] = 0.0f;
        }

    // ---- The cards and the mixer
    StereoSample mixed, sent;
    for (int c = 0; c < numCards; ++c)
    {
        const float v = cardSample (c), away = sends[(size_t) c].next();
        const auto [left, right] = apart.split (c, { v * k[(size_t) (firstLevel + c)], v * k[(size_t) (firstPan + c)] });
        mixed.left += (1.0f - away) * left;
        mixed.right += (1.0f - away) * right;
        sent.left += away * left;
        sent.right += away * right;
    }
    apart.finish (k[volume] * mixLevel);
    sent = sendSection.process (sent, k[attack], k[sustain], (double) k[cutoff], k[resonance]);

    // The metronome: one pulse of a thousandth of a second.
    const float click = k[clickLevel] * metronome.next();
    const auto side = [&] (DcBlocker& centre, float in) { return softClip (centre.process (in + click) * k[volume] * mixLevel); };
    return { side (centres[0], mixed.left + sent.left), side (centres[1], mixed.right + sent.right) };
}
} // namespace omega::bmx
