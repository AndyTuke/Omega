#include "Audio/Sy1Engine.h"

#include <Audio/Pitch.h>

#include <algorithm>
#include <cmath>

namespace omega::sy1
{
namespace
{
constexpr int controlInterval = 8;     // times and rates are refreshed this often (samples)
constexpr float channelGain = 0.9f;
constexpr double mutedSeconds = 0.03;
} // namespace

PatchBay Sy1Engine::makePatchBay()
{
    using K = JackKind;
    return PatchBay (
        { { "output1", "CH 1 OUTPUT", K::audio }, { "output2", "CH 2 OUTPUT", K::audio }, { "phones", "PHONES", K::audio } },
        { { "tune1", "CH 1 TUNE", K::cv }, { "trig1", "CH 1 TRIG", K::gate }, { "tune2", "CH 2 TUNE", K::cv }, { "trig2", "CH 2 TRIG", K::gate },
          { "mute", "MUTE", K::gate } });
}

Sy1Engine::Sy1Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
}

void Sy1Engine::prepare (double engineSampleRate)
{
    smoothedKnobs.prepare (engineSampleRate, settings.knobs);
    for (size_t c = 0; c < numChannels; ++c)
    {
        drums[c].prepare (engineSampleRate, 0x51f15eedu + 0x01000193u * (std::uint32_t) (c + 1));
        triggers[c].prepare (engineSampleRate);
    }
    pendingHits.fill (0.0f);
    playedHertz.fill (0.0f);
    decayOffsets.fill (0.0f);
    bay.clear();
    muteHeld = muted = false;
    controlCounter = 0;
    updateControlRate();
}

void Sy1Engine::setSettings (const Settings& s)
{
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    if (! settings.notesSetPitch)
        playedHertz.fill (0.0f);
}

void Sy1Engine::hit (int channel, float velocity01) noexcept { pendingHits[(size_t) channel] = std::clamp (velocity01, 0.0f, 1.0f); }

void Sy1Engine::noteOn (int midiChannel, int midiNote, float velocity01) noexcept
{
    const int channel = ! settings.notesSetPitch ? channelOfNote (midiNote) : midiChannel == 2 ? 1 : 0;
    if (settings.notesSetPitch)
        playedHertz[(size_t) channel] = (float) (440.0 * std::exp2 ((std::clamp (midiNote, 21, 84) - 69) / 12.0));
    hit (channel, velocity01);
}

void Sy1Engine::choke() noexcept
{
    for (auto& drum : drums)
        drum.choke();
}

void Sy1Engine::updateControlRate() noexcept
{
    for (int c = 0; c < numChannels; ++c)
    {
        const auto knob = [&] (ChannelKnob which) { return (double) settings.knobs[(size_t) channelKnob (c, which)]; };
        auto& drum = drums[(size_t) c];
        const auto& range = knobSpecs[channelKnob (c, decay)];
        const double seconds = std::clamp (knob (decay) * std::pow ((double) range.max / range.min, (double) decayOffsets[(size_t) c]), (double) range.min, (double) range.max);
        drum.setDecaySeconds (muted ? std::min (seconds, mutedSeconds) : seconds);
        drum.setSweepSpeed (knob (sweepSpeed));
        drum.setLfoHertz (knob (lfoSpeed));
    }
}

float Sy1Engine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();
    muted = muteHeld || bay.read (inMute) > 1.6f;
    if (++controlCounter >= controlInterval)
    {
        controlCounter = 0;
        updateControlRate();
    }

    float sum = 0.0f;
    for (int c = 0; c < numChannels; ++c)
    {
        const auto i = (size_t) c;
        const auto knob = [&] (ChannelKnob which) { return k[(size_t) channelKnob (c, which)]; };

        const float heard = triggers[i].process (bay.read (c == 0 ? inTrig1 : inTrig2) * MicTrigger::gain (knob (sense)));
        if (const float velocity = std::max (heard, pendingHits[i]); velocity > 0.0f)
        {
            updateControlRate();
            drums[i].trigger (velocity);
        }
        pendingHits[i] = 0.0f;

        const auto& switches = settings.channels[i];
        DrumChannel::Controls d;
        d.mode = switches.mode;
        d.sweep = switches.sweep;
        d.lfo = switches.lfo;
        d.sampleHold = switches.sampleHold;
        d.hertz = playedHertz[i] > 0.0f ? playedHertz[i] : knob (tune);
        d.octaves = knob (fine) / 1200.0f + bay.read (c == 0 ? inTune1 : inTune2);
        d.width = knob (width);
        d.sweepRange = knob (sweepRange);
        d.lfoDepth = knob (lfoDepth);
        const float drum = drums[i].next (d) * knob (output) * channelGain;
        bay.write (out1 + c, drum * 5.0f);
        sum += drum;
    }

    const float mix = softClip (sum);
    bay.write (outPhones, mix * 5.0f);
    return mix;
}
} // namespace omega::sy1
