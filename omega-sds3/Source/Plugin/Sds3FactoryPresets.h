#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::sds3
{
// Our own patches, named for the sounds this kind of drum synth was sold on: toms, bass drums,
// cymbals, bells, gongs, thunder and passing jets.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Disco Toms",
          { { "drum.1.pitch", 70.0f }, { "drum.1.decay", 0.9f }, { "drum.1.bend", 0.45f }, { "drum.1.balance", 0.95f },
            { "drum.2.pitch", 105.0f }, { "drum.2.decay", 0.8f }, { "drum.2.bend", 0.45f }, { "drum.2.balance", 0.95f },
            { "drum.3.pitch", 150.0f }, { "drum.3.decay", 0.7f }, { "drum.3.bend", 0.45f }, { "drum.3.balance", 0.95f },
            { "drum.4.pitch", 220.0f }, { "drum.4.decay", 0.6f }, { "drum.4.bend", 0.45f }, { "drum.4.balance", 0.95f } },
          {} },
        { "Studio Kit",
          { { "drum.1.pitch", 48.0f }, { "drum.1.decay", 0.35f }, { "drum.1.bend", 0.4f }, { "drum.1.click", 0.6f },
            { "drum.2.pitch", 210.0f }, { "drum.2.decay", 0.25f }, { "drum.2.balance", 0.3f }, { "drum.2.click", 0.5f },
            { "drum.3.pitch", 900.0f }, { "drum.3.decay", 0.07f }, { "drum.3.balance", 0.0f }, { "drum.3.bend", 0.0f }, { "drum.3.level", 0.5f },
            { "drum.4.pitch", 1100.0f }, { "drum.4.decay", 1.3f }, { "drum.4.balance", 0.0f }, { "drum.4.bend", 0.0f }, { "drum.4.level", 0.5f } },
          {} },
        { "Laser Toms",
          { { "drum.1.pitch", 90.0f }, { "drum.1.decay", 0.5f }, { "drum.1.bend", 0.9f }, { "drum.1.balance", 1.0f },
            { "drum.2.pitch", 160.0f }, { "drum.2.decay", 0.5f }, { "drum.2.bend", 0.9f }, { "drum.2.balance", 1.0f },
            { "drum.3.pitch", 400.0f }, { "drum.3.decay", 0.4f }, { "drum.3.bend", 0.8f }, { "drum.3.balance", 1.0f }, { "drum.3.bendDirection", 0.0f },
            { "drum.4.pitch", 800.0f }, { "drum.4.decay", 0.4f }, { "drum.4.bend", 0.8f }, { "drum.4.balance", 1.0f }, { "drum.4.bendDirection", 0.0f } },
          {} },
        { "Bells and Gongs",
          { { "lfoRange", 1.0f }, { "lfoRate", 0.42f },
            { "drum.1.pitch", 110.0f }, { "drum.1.decay", 5.0f }, { "drum.1.bend", 0.0f }, { "drum.1.balance", 0.9f }, { "drum.1.effect", 0.45f }, { "drum.1.lfo", 1.0f },
            { "drum.2.pitch", 330.0f }, { "drum.2.decay", 3.0f }, { "drum.2.bend", 0.0f }, { "drum.2.balance", 1.0f }, { "drum.2.effect", 0.4f }, { "drum.2.lfo", 1.0f },
            { "drum.3.pitch", 620.0f }, { "drum.3.decay", 2.5f }, { "drum.3.bend", 0.0f }, { "drum.3.balance", 1.0f }, { "drum.3.effect", 0.35f }, { "drum.3.lfo", 1.0f },
            { "drum.4.pitch", 1250.0f }, { "drum.4.decay", 2.0f }, { "drum.4.bend", 0.0f }, { "drum.4.balance", 1.0f }, { "drum.4.effect", 0.3f }, { "drum.4.lfo", 1.0f } },
          {} },
        { "Vibes",
          { { "lfoRate", 0.76f },
            { "drum.1.pitch", 262.0f }, { "drum.1.decay", 2.2f }, { "drum.1.bend", 0.0f }, { "drum.1.balance", 1.0f }, { "drum.1.effect", 0.1f }, { "drum.1.lfo", 1.0f },
            { "drum.2.pitch", 330.0f }, { "drum.2.decay", 2.2f }, { "drum.2.bend", 0.0f }, { "drum.2.balance", 1.0f }, { "drum.2.effect", 0.1f }, { "drum.2.lfo", 1.0f },
            { "drum.3.pitch", 392.0f }, { "drum.3.decay", 2.2f }, { "drum.3.bend", 0.0f }, { "drum.3.balance", 1.0f }, { "drum.3.effect", 0.1f }, { "drum.3.lfo", 1.0f },
            { "drum.4.pitch", 523.0f }, { "drum.4.decay", 2.2f }, { "drum.4.bend", 0.0f }, { "drum.4.balance", 1.0f }, { "drum.4.effect", 0.1f }, { "drum.4.lfo", 1.0f } },
          {} },
        { "Random Runs",
          { { "drum.1.pitch", 110.0f }, { "drum.1.bend", 0.1f }, { "drum.1.effect", 0.6f }, { "drum.1.run", 1.0f }, { "drum.1.balance", 1.0f },
            { "drum.2.pitch", 220.0f }, { "drum.2.bend", 0.1f }, { "drum.2.effect", 0.6f }, { "drum.2.run", 1.0f }, { "drum.2.balance", 1.0f },
            { "drum.3.pitch", 440.0f }, { "drum.3.bend", 0.1f }, { "drum.3.effect", 0.6f }, { "drum.3.run", 1.0f }, { "drum.3.balance", 1.0f },
            { "drum.4.pitch", 880.0f }, { "drum.4.bend", 0.1f }, { "drum.4.effect", 0.6f }, { "drum.4.run", 1.0f }, { "drum.4.balance", 1.0f } },
          {} },
        { "Sliding Runs",
          { { "runGlide", 1.0f }, { "runTime", 0.6f },
            { "drum.1.pitch", 90.0f }, { "drum.1.decay", 1.5f }, { "drum.1.bend", 0.0f }, { "drum.1.effect", 0.7f }, { "drum.1.run", 1.0f }, { "drum.1.balance", 1.0f },
            { "drum.2.pitch", 180.0f }, { "drum.2.decay", 1.5f }, { "drum.2.bend", 0.0f }, { "drum.2.effect", 0.7f }, { "drum.2.run", 1.0f }, { "drum.2.balance", 0.8f },
            { "drum.3.pitch", 360.0f }, { "drum.3.decay", 1.5f }, { "drum.3.bend", 0.0f }, { "drum.3.effect", 0.7f }, { "drum.3.run", 1.0f }, { "drum.3.balance", 0.6f },
            { "drum.4.pitch", 700.0f }, { "drum.4.decay", 1.5f }, { "drum.4.bend", 0.0f }, { "drum.4.effect", 0.7f }, { "drum.4.run", 1.0f }, { "drum.4.balance", 0.2f } },
          {} },
        { "Thunder and Jets",
          { { "lfoRate", 0.12f },
            { "drum.1.pitch", 18.0f }, { "drum.1.decay", 6.0f }, { "drum.1.balance", 0.05f }, { "drum.1.click", 0.0f }, { "drum.1.bend", 0.6f },
            { "drum.2.pitch", 40.0f }, { "drum.2.decay", 7.0f }, { "drum.2.balance", 0.1f }, { "drum.2.click", 0.0f }, { "drum.2.bend", 0.7f }, { "drum.2.bendDirection", 0.0f },
            { "drum.3.pitch", 120.0f }, { "drum.3.decay", 7.0f }, { "drum.3.balance", 0.0f }, { "drum.3.click", 0.0f }, { "drum.3.bend", 0.0f }, { "drum.3.effect", 0.6f }, { "drum.3.lfo", 1.0f },
            { "drum.4.pitch", 600.0f }, { "drum.4.decay", 5.0f }, { "drum.4.balance", 0.0f }, { "drum.4.click", 0.1f }, { "drum.4.bend", 0.3f } },
          {} },
    };
    return presets;
}
} // namespace omega::sds3
