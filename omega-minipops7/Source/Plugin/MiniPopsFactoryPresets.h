#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::minipops7
{
// Settings of the sound and which pattern plays; every preset has the same 32 patterns, the original's 20 rhythms
// from I-13 to II-16. Pattern numbers here count from 0.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Sunday Bossa",     { { "pattern", 17.0f }, { "mode", 0.0f }, { "tempo", 132.0f }, { "balance", 0.45f }, { "volume", 0.66f } }, {} },
        { "Rock and Fuzz",    { { "pattern", 18.0f }, { "mode", 0.0f }, { "tempo", 118.0f }, { "distortionOn", 1.0f }, { "distortion", 0.5f }, { "tone", 3500.0f }, { "distortionLevel", 0.55f }, { "balance", 0.4f }, { "volume", 0.60f } }, {} },
        { "Slow Dance",       { { "pattern", 27.0f }, { "mode", 0.0f }, { "tempo", 72.0f }, { "variant", 1.0f }, { "volume", 0.75f } }, {} },
        { "Beguine at Dusk",  { { "pattern", 25.0f }, { "mode", 0.0f }, { "tempo", 112.0f }, { "balance", 0.38f }, { "volume", 0.61f } }, {} },
        { "Crushed Box",      { { "pattern", 0.0f },  { "tempo", 126.0f }, { "distortionOn", 1.0f }, { "distortion", 0.85f }, { "tone", 1800.0f }, { "distortionLevel", 0.6f }, { "guiroPitch", 0.2f }, { "quijadaPitch", 0.8f }, { "volume", 0.40f } }, {} },
    };
    return presets;
}
} // namespace omega::minipops7
