#pragma once

#include "Audio/Sy1Params.h"

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::sy1
{
// Our own patches, for the sounds this machine is known by: falling toms, zaps, bells, noise and random notes.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Falling Toms",
          { { "ch.1.mode", (float) modeSingle }, { "ch.1.tune", 95.0f }, { "ch.1.decay", 0.55f }, { "ch.1.width", 6000.0f }, { "ch.1.sweepSpeed", 0.5f }, { "ch.1.sweepRange", 0.45f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeSingle }, { "ch.2.tune", 165.0f }, { "ch.2.decay", 0.42f }, { "ch.2.width", 7000.0f }, { "ch.2.sweepSpeed", 0.55f }, { "ch.2.sweepRange", 0.42f }, { "ch.2.sweep", (float) sweepDown }, { "ch.2.output", 0.70f } },
          {} },
        { "Disco Drums",
          { { "ch.1.mode", (float) modeSingle }, { "ch.1.tune", 180.0f }, { "ch.1.decay", 0.5f }, { "ch.1.width", 12000.0f }, { "ch.1.sweepSpeed", 0.35f }, { "ch.1.sweepRange", 0.75f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeSingle }, { "ch.2.tune", 320.0f }, { "ch.2.decay", 0.42f }, { "ch.2.width", 12000.0f }, { "ch.2.sweepSpeed", 0.35f }, { "ch.2.sweepRange", 0.75f }, { "ch.2.sweep", (float) sweepDown }, { "ch.2.output", 0.70f } },
          {} },
        { "Kick And Snare",
          { { "ch.1.mode", (float) modeSingle }, { "ch.1.tune", 48.0f }, { "ch.1.decay", 0.32f }, { "ch.1.width", 4000.0f }, { "ch.1.sweepSpeed", 0.75f }, { "ch.1.sweepRange", 0.55f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeFmNoise }, { "ch.2.tune", 185.0f }, { "ch.2.decay", 0.2f }, { "ch.2.width", 11000.0f }, { "ch.2.sweepSpeed", 0.8f }, { "ch.2.sweepRange", 0.2f }, { "ch.2.sweep", (float) sweepDown }, { "ch.2.output", 0.70f } },
          {} },
        { "Zaps",
          { { "ch.1.mode", (float) modeSingle }, { "ch.1.tune", 260.0f }, { "ch.1.decay", 0.34f }, { "ch.1.width", 18000.0f }, { "ch.1.sweepSpeed", 0.6f }, { "ch.1.sweepRange", 1.0f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeSingle }, { "ch.2.tune", 420.0f }, { "ch.2.decay", 0.3f }, { "ch.2.width", 18000.0f }, { "ch.2.sweepSpeed", 0.45f }, { "ch.2.sweepRange", 0.9f }, { "ch.2.sweep", (float) sweepUp }, { "ch.2.output", 0.70f } },
          {} },
        { "Bells",
          { { "ch.1.mode", (float) modeFm }, { "ch.1.tune", 520.0f }, { "ch.1.decay", 1.6f }, { "ch.1.width", 9000.0f }, { "ch.1.sweepSpeed", 0.5f }, { "ch.1.sweepRange", 0.0f }, { "ch.1.sweep", (float) sweepOff }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeFm }, { "ch.2.tune", 930.0f }, { "ch.2.decay", 1.1f }, { "ch.2.width", 14000.0f }, { "ch.2.sweepSpeed", 0.5f }, { "ch.2.sweepRange", 0.0f }, { "ch.2.sweep", (float) sweepOff }, { "ch.2.output", 0.70f } },
          {} },
        { "Noise Tops",
          { { "ch.1.mode", (float) modeNoise }, { "ch.1.tune", 4000.0f }, { "ch.1.decay", 0.05f }, { "ch.1.width", 18000.0f }, { "ch.1.sweepSpeed", 0.5f }, { "ch.1.sweepRange", 0.0f }, { "ch.1.sweep", (float) sweepOff }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeNoise }, { "ch.2.tune", 4000.0f }, { "ch.2.decay", 0.38f }, { "ch.2.width", 18000.0f }, { "ch.2.sweepSpeed", 0.5f }, { "ch.2.sweepRange", 0.0f }, { "ch.2.sweep", (float) sweepOff }, { "ch.2.output", 0.70f } },
          {} },
        { "Two Notes At Once",
          { { "ch.1.mode", (float) modeMix }, { "ch.1.tune", 110.0f }, { "ch.1.decay", 0.7f }, { "ch.1.width", 7000.0f }, { "ch.1.sweepSpeed", 0.5f }, { "ch.1.sweepRange", 0.18f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeMix }, { "ch.2.tune", 220.0f }, { "ch.2.decay", 0.5f }, { "ch.2.width", 9000.0f }, { "ch.2.sweepSpeed", 0.5f }, { "ch.2.sweepRange", 0.18f }, { "ch.2.sweep", (float) sweepDown }, { "ch.2.output", 0.70f } },
          {} },
        { "Hit It Harder",
          { { "ch.1.mode", (float) modeHitSweep }, { "ch.1.tune", 120.0f }, { "ch.1.decay", 0.6f }, { "ch.1.width", 9000.0f }, { "ch.1.sweepSpeed", 0.4f }, { "ch.1.sweepRange", 0.7f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeHitSweep }, { "ch.2.tune", 240.0f }, { "ch.2.decay", 0.45f }, { "ch.2.width", 12000.0f }, { "ch.2.sweepSpeed", 0.4f }, { "ch.2.sweepRange", 0.7f }, { "ch.2.sweep", (float) sweepDown }, { "ch.2.output", 0.70f } },
          {} },
        { "Random Robots",
          { { "ch.1.mode", (float) modeSingle }, { "ch.1.tune", 300.0f }, { "ch.1.decay", 0.3f }, { "ch.1.width", 9000.0f }, { "ch.1.sweepSpeed", 0.5f }, { "ch.1.sweepRange", 0.0f }, { "ch.1.sweep", (float) sweepOff }, { "ch.1.lfo", (float) lfoTriangle }, { "ch.1.lfoSpeed", 7.3f }, { "ch.1.lfoDepth", 0.9f }, { "ch.1.sampleHold", 1.0f }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeSingle }, { "ch.2.tune", 600.0f }, { "ch.2.decay", 0.22f }, { "ch.2.width", 12000.0f }, { "ch.2.sweepSpeed", 0.5f }, { "ch.2.sweepRange", 0.0f }, { "ch.2.sweep", (float) sweepOff }, { "ch.2.lfo", (float) lfoTriangle }, { "ch.2.lfoSpeed", 11.1f }, { "ch.2.lfoDepth", 0.8f }, { "ch.2.sampleHold", 1.0f }, { "ch.2.output", 0.70f } },
          {} },
        { "Alarm",
          { { "ch.1.mode", (float) modeSingle }, { "ch.1.tune", 440.0f }, { "ch.1.decay", 1.1f }, { "ch.1.width", 9000.0f }, { "ch.1.sweepSpeed", 0.5f }, { "ch.1.sweepRange", 0.0f }, { "ch.1.sweep", (float) sweepOff }, { "ch.1.lfo", (float) lfoSquare }, { "ch.1.lfoSpeed", 7.0f }, { "ch.1.lfoDepth", 0.45f }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeSingle }, { "ch.2.tune", 330.0f }, { "ch.2.decay", 1.3f }, { "ch.2.width", 7000.0f }, { "ch.2.sweepSpeed", 0.5f }, { "ch.2.sweepRange", 0.0f }, { "ch.2.sweep", (float) sweepOff }, { "ch.2.lfo", (float) lfoTriangle }, { "ch.2.lfoSpeed", 5.0f }, { "ch.2.lfoDepth", 0.5f }, { "ch.2.output", 0.70f } },
          {} },
        { "Surf And Thunder",
          { { "ch.1.mode", (float) modeNoise }, { "ch.1.tune", 60.0f }, { "ch.1.decay", 2.2f }, { "ch.1.width", 320.0f }, { "ch.1.sweepSpeed", 0.15f }, { "ch.1.sweepRange", 0.8f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeNoise }, { "ch.2.tune", 400.0f }, { "ch.2.decay", 2.4f }, { "ch.2.width", 5000.0f }, { "ch.2.sweepSpeed", 0.2f }, { "ch.2.sweepRange", 0.9f }, { "ch.2.sweep", (float) sweepUp }, { "ch.2.output", 0.70f } },
          {} },
        { "Metal Sheet",
          { { "ch.1.mode", (float) modeFmNoise }, { "ch.1.tune", 310.0f }, { "ch.1.decay", 0.9f }, { "ch.1.width", 16000.0f }, { "ch.1.sweepSpeed", 0.4f }, { "ch.1.sweepRange", 0.3f }, { "ch.1.sweep", (float) sweepDown }, { "ch.1.output", 0.70f },
            { "ch.2.mode", (float) modeFm }, { "ch.2.tune", 1450.0f }, { "ch.2.decay", 0.45f }, { "ch.2.width", 18000.0f }, { "ch.2.sweepSpeed", 0.5f }, { "ch.2.sweepRange", 0.12f }, { "ch.2.sweep", (float) sweepDown }, { "ch.2.output", 0.70f } },
          {} },
    };
    return presets;
}
} // namespace omega::sy1
