#pragma once

#include <Audio/Noise.h>
#include <Audio/RingingLadder.h>
#include <Audio/Saturation.h>
#include <Audio/StruckCapacitor.h>
#include <Audio/SwitchFade.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace omega::sds3
{
// One drum, wired as the original is. There is no oscillator: a ladder filter fed with noise makes
// both sounds. NOISE / TONE is its feedback, so one end is noise filtered at the drum's pitch, the other
// rings as a tone, and between them the noise takes on a pitch. One capacitor, charged by the hit and
// emptied by DECAY TIME, sets the loudness and the bend together; a second, much shorter, kicks the pitch
// up at the start, and that is the impact click.
class DrumVoice
{
public:
    // What the panel asks of it this sample.
    struct Controls { float click = 0, bend = 0, balance = 1, pitchHz = 100, pitchOctaves = 0, level = 1; bool bendDown = true; };

    void prepare (double newSampleRate, std::uint32_t seed) noexcept
    {
        sampleRate = newSampleRate;
        noise.setSeed (seed);
        noise.prepare (sampleRate);
        ladder.prepare (sampleRate);
        direction.prepare (sampleRate);
        decay.prepare (sampleRate, 0.005);  // as fast as the original's op-amp can fill its 10 uF
        impact.prepare (sampleRate, 0.001);
        impact.setTimeConstant (0.029);     // 0.47 uF into the resistors around it
        choked = false;
        gain = 0.0f;
    }

    // DECAY TIME as the maker counts it, one and a half time constants. The sound ends at about twice this.
    void setDecaySeconds (double seconds) noexcept
    {
        decay.setTimeConstant ((choked ? std::min (seconds, chokeSeconds) : seconds) / 1.5);
    }

    void trigger (float velocity01) noexcept
    {
        if (velocity01 <= 0.0f)
            return;
        choked = false;
        const float strength = threshold + (1.0f - threshold) * velocity01;
        decay.hit (strength);
        impact.hit (strength);
    }

    void choke() noexcept
    {
        choked = true;
        setDecaySeconds (chokeSeconds);
    }

    float next (const Controls& c) noexcept
    {
        const float down = direction.next (c.bendDown);
        const float charge = decay.next(), kick = impact.next();
        const bool wasSilent = gain <= 0.0f;
        gain = amplifierGain (charge);
        if (gain <= 0.0f)
            return 0.0f;

        const float balance = std::clamp (c.balance, 0.0f, 1.0f);
        const float feedback = balance * fullFeedback;
        if (wasSilent && feedback > RingingLadder::edge)
            startRinging (feedback);

        // Bending down, the charge pushes the pitch up directly. Bending up, it goes through the same
        // inverting amplifier as the click, which can only swing so far.
        const float inverter = softClip (2.5f * c.click * kick - 1.66f * c.bend * charge * (1.0f - down));
        const double octaves = (double) (c.pitchOctaves + bendOctaves * c.bend * charge * down + inverterOctaves * inverter);
        const double hz = std::clamp ((double) c.pitchHz * std::exp2 (octaves), 5.0, 0.45 * sampleRate);

        // The noise is fed in harder at low pitches, where the filter lets little of it through.
        const float hiss = noise.next() * (1.0f - balance) * 1.2f * (float) std::clamp (std::sqrt (6000.0 / hz), 1.0, 4.0);
        const float body = ladder.process (hiss, hz, feedback) / 0.3f;

        // The voltage-controlled amplifier's input pair rounds the peaks off.
        return softClip (std::tanh (0.73f * body) * 1.28f * gain * c.level);
    }

    // How far open the amplifier is, 0 to 1.
    float level() const noexcept { return gain; }

private:
    static constexpr float bendOctaves = 4.0f, inverterOctaves = 6.0f;
    static constexpr float fullFeedback = 2.0f * RingingLadder::edge; // it starts to ring with the knob at its middle
    static constexpr float threshold = 0.05f, knee = 0.025f;
    static constexpr double chokeSeconds = 0.03;

    // A transistor turns the charge into the amplifier's current, and shuts off when too little is left.
    static float amplifierGain (float charge) noexcept
    {
        const float over = charge - threshold;
        if (over <= -knee)
            return 0.0f;
        return (over >= knee ? over : (over + knee) * (over + knee) / (4.0f * knee)) / (1.0f - threshold);
    }

    // The original rings all the time behind its closed amplifier. Ours rests in silence, so bring it up
    // to strength, at a high pitch where that takes few samples, before the drum is heard.
    void startRinging (float feedback) noexcept
    {
        for (int i = 0; i < 300; ++i)
            ladder.process (0.5f * noise.next(), 6000.0, feedback);
    }

    double sampleRate = 96000.0;
    WhiteNoise noise;
    RingingLadder ladder;
    SwitchFade direction;
    StruckCapacitor decay, impact;
    float gain = 0.0f;
    bool choked = false;
};
} // namespace omega::sds3
