#include "Audio/Sds3Engine.h"

#include <Audio/ControlMaps.h>
#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::sds3
{
namespace
{
constexpr int controlInterval = 8;      // times and rates are refreshed this often (samples)
constexpr float effectOctaves = 4.0f;   // EFFECT RANGE at full
} // namespace

PatchBay Sds3Engine::makePatchBay()
{
    using K = JackKind;
    return PatchBay (
        { { "mic1", "MIC 1 OUT", K::audio }, { "mic2", "MIC 2 OUT", K::audio }, { "mic3", "MIC 3 OUT", K::audio }, { "mic4", "MIC 4 OUT", K::audio },
          { "channel1", "CHANNEL 1", K::audio }, { "channel2", "CHANNEL 2", K::audio }, { "channel3", "CHANNEL 3", K::audio },
          { "channel4", "CHANNEL 4", K::audio }, { "mix", "MIX", K::audio } },
        { { "mic1", "MIC 1 IN", K::gate }, { "mic2", "MIC 2 IN", K::gate }, { "mic3", "MIC 3 IN", K::gate }, { "mic4", "MIC 4 IN", K::gate },
          { "pitchPedal", "PITCH PEDAL", K::cv } });
}

Sds3Engine::Sds3Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
}

void Sds3Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    apart.prepare (sampleRate);
    lfo.prepare (sampleRate);
    lfoSquare.prepare (sampleRate);
    run.prepare (sampleRate);
    for (size_t d = 0; d < numDrums; ++d)
    {
        voices[d].prepare (sampleRate, 0x1234abcdu + 0x01000193u * (std::uint32_t) (d + 1));
        mics[d].prepare (sampleRate);
        lfoSend[d].prepare (sampleRate);
        runSend[d].prepare (sampleRate);
    }
    pendingHits.fill (0.0f);
    bay.clear();
    decayKill = false;
    controlCounter = 0;
    updateControlRate();
}

void Sds3Engine::setSettings (const Settings& s)
{
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
}

void Sds3Engine::hit (int drum, float velocity01) noexcept
{
    pendingHits[(size_t) drum] = std::clamp (velocity01, 0.0f, 1.0f);
}

void Sds3Engine::choke() noexcept
{
    for (auto& voice : voices)
        voice.choke();
}

void Sds3Engine::startDrum (size_t drum, float velocity01) noexcept
{
    updateControlRate();
    if (settings.drums[drum].run)
        run.hit();
    voices[drum].trigger (velocity01);
}

void Sds3Engine::updateControlRate() noexcept
{
    const auto& k = settings.knobs;
    for (int d = 0; d < numDrums; ++d)
    {
        const double seconds = (double) k[(size_t) drumKnob (d, decay)];
        voices[(size_t) d].setDecaySeconds (decayKill ? std::min (seconds, 0.03) : seconds);
    }

    const double travel = (double) smoothedKnobs[lfoRate];
    lfo.setFrequency (settings.lfoFast ? mapExponential (travel, 20.0, 4300.0) : mapExponential (travel, 0.1, 20.0));
    run.setSeconds ((double) k[runTime]);
}

float Sds3Engine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();
    if (++controlCounter >= controlInterval)
    {
        controlCounter = 0;
        updateControlRate();
    }

    // The sine swings either side of the pitch; the square, through a diode, only pushes it up, twice as far.
    const float square = lfoSquare.next (! settings.lfoSine);
    lfoNow = 0.5f * (lfo.nextBlend (Waveform::sine, Waveform::pulse, square) + square);
    const float runNow = run.next();
    const float sharedOctaves = k[overallPitch] + bay.read (inPitchPedal);

    float sum = 0.0f;
    for (int d = 0; d < numDrums; ++d)
    {
        const auto i = (size_t) d;
        const auto& switches = settings.drums[i];
        const auto knob = [&] (DrumKnob which) { return k[(size_t) drumKnob (d, which)]; };

        const float mic = bay.read (inMic1 + d) * MicTrigger::gain (knob (sensitivity));
        bay.write (outMic1 + d, 5.0f * softClip (mic / 5.0f));
        const float heard = mics[i].process (switches.mic ? mic : 0.0f);
        if (const float velocity = std::max (heard, pendingHits[i]); velocity > 0.0f)
            startDrum (i, velocity);
        pendingHits[i] = 0.0f;

        // EFFECT RANGE turns slowly at first, so a small vibrato and a four-octave sweep are both easy to set.
        const float effects = lfoSend[i].next (switches.lfo && settings.lfoOn) * lfoNow
                            + runSend[i].next (switches.run && settings.runOn) * runNow;
        const float range = knob (effect);

        DrumVoice::Controls c;
        c.click = knob (click);
        c.bend = knob (bend);
        c.bendDown = switches.bendDown;
        c.balance = knob (balance);
        c.pitchHz = knob (pitch);
        c.pitchOctaves = sharedOctaves + range * range * effectOctaves * effects;
        c.level = knob (level);
        const float drum = voices[i].next (c);
        bay.write (outChannel1 + d, drum * 5.0f);
        sum += apart.split (d, drum);
    }

    apart.finish (k[output] * 0.6f);
    const float mix = softClip (sum * k[output] * 0.6f);
    bay.write (outMix, mix * 5.0f);
    return mix;
}
} // namespace omega::sds3
