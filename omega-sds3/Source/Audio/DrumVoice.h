#pragma once

#include <Audio/AdEnvelope.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/Saturation.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/SwitchFade.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace omega::sds3
{
// One drum: a tone and a noise blended, opened by a decay, its pitch bent by a shorter decay, and the
// click of the stick on top. The noise goes through a filter that follows the pitch, so pitch, bend
// and the effects shape a cymbal or a thunderclap as they do a tom.
class DrumVoice
{
public:
    // What the panel asks of it this sample.
    struct Controls { float click = 0, bend = 0, balance = 1, pitchHz = 100, pitchOctaves = 0, level = 1; bool bendDown = true; };

    void prepare (double newSampleRate, std::uint32_t seed) noexcept
    {
        sampleRate = newSampleRate;
        for (auto* oscillator : { &tone, &stick })
            oscillator->prepare (sampleRate);
        noise.setSeed (seed);
        filter.prepare (sampleRate);
        filter.setResonance (0.35f);
        direction.prepare (sampleRate);
        for (auto* envelope : { &amp, &bendEnvelope, &clickEnvelope })
        {
            envelope->prepare (sampleRate);
            envelope->setAttackSeconds (0.001);
        }
        clickEnvelope.setAttackSeconds (0.0003);
        clickEnvelope.setDecaySeconds (0.012);
        choked = false;
    }

    void setDecaySeconds (double seconds) noexcept
    {
        amp.setDecaySeconds (choked ? chokeSeconds : seconds);
        bendEnvelope.setDecaySeconds (std::clamp (seconds * 0.4, 0.02, 1.5));
    }

    void trigger (float velocity01) noexcept
    {
        choked = false;
        amp.trigger (velocity01);
        bendEnvelope.trigger();
        clickEnvelope.trigger (velocity01);
    }

    void choke() noexcept
    {
        choked = true;
        amp.setDecaySeconds (chokeSeconds);
    }

    float next (const Controls& c) noexcept
    {
        const float bendSide = direction.next (c.bendDown) * 2.0f - 1.0f; // down starts high and falls to the pitch
        if (! amp.isActive() && ! clickEnvelope.isActive() && amp.getLevel() <= 0.0f && clickEnvelope.getLevel() <= 0.0f)
            return 0.0f;

        const double octaves = (double) (c.pitchOctaves + bendSide * c.bend * bendOctaves * bendEnvelope.next());
        const double hz = std::clamp ((double) c.pitchHz * std::exp2 (octaves), 1.0, 0.45 * sampleRate);

        // The oscillator is a triangle worn towards a sine.
        tone.setFrequency (hz);
        const float oscillator = tone.nextBlend (Waveform::sine, Waveform::triangle, 0.35f);

        const double cutoff = std::clamp (hz * 16.0, 150.0, 18000.0);
        filter.setCutoff (cutoff);
        const float hiss = filter.process (noise.next()).low * (float) std::clamp (std::sqrt (9000.0 / cutoff), 0.8, 4.0);

        const float angle = std::clamp (c.balance, 0.0f, 1.0f) * 1.5707963f;
        const float body = (oscillator * std::sin (angle) + hiss * std::cos (angle)) * amp.next();

        // The stick: a tick that drops from 3 kHz in a few milliseconds.
        const float strike = clickEnvelope.next();
        stick.setFrequency (350.0 + 2800.0 * (double) (strike * strike));
        const float tick = stick.next (Waveform::triangle) * strike * c.click;

        return softClip ((body * 0.8f + tick * 0.7f) * c.level);
    }

    float level() const noexcept { return amp.getLevel(); }

private:
    static constexpr float bendOctaves = 4.0f;
    static constexpr double chokeSeconds = 0.03;

    double sampleRate = 96000.0;
    Oscillator tone, stick;
    WhiteNoise noise;
    StateVariableFilter filter;
    SwitchFade direction;
    AdEnvelope amp, bendEnvelope, clickEnvelope;
    bool choked = false;
};
} // namespace omega::sds3
