#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::rd78
{
// Settings of the sound and which rhythm or pattern plays; every preset has the same 32 patterns. Numbers count from 0:
// rhythms two to a key, A then B; variations and bars as in Rd78Processor's lists.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Slow Heart",      { { "rhythm", 32.0f }, { "tempo", 95.0f }, { "maracasLevel", 0.5f }, { "metallicLevel", 0.0f }, { "accent", 0.7f }, { "volume", 0.44f } }, {} },
        { "Glass Disco",     { { "rhythm", 30.0f }, { "tempo", 116.0f }, { "metallicLevel", 0.7f }, { "tambourineLevel", 0.5f }, { "variation", 5.0f }, { "variationEvery", 2.0f }, { "volume", 0.43f } }, {} },
        { "Hotel Bossa",     { { "rhythm", 14.0f }, { "tempo", 126.0f }, { "clapRimLevel", 0.8f }, { "balance", 0.45f }, { "variation", 1.0f }, { "volume", 0.54f } }, {} },
        { "Everybody Rhumba", { { "rhythm", 21.0f }, { "tempo", 112.0f }, { "guiroLevel", 0.6f }, { "bongoLevel", 0.8f }, { "variation", 10.0f }, { "variationEvery", 2.0f }, { "volume", 0.53f } }, {} },
        { "Waltz For Coats", { { "rhythm", 0.0f }, { "tempo", 92.0f }, { "tambourineLevel", 0.3f }, { "fadeIn", 1.0f }, { "fadeOut", 1.0f }, { "variation", 3.0f }, { "volume", 0.50f } }, {} },
        { "Machine Pop",     { { "mode", 1.0f }, { "pattern", 0.0f }, { "tempo", 108.0f }, { "metallicLevel", 0.6f }, { "variation", 7.0f }, { "volume", 0.49f } }, {} },
        { "Clap Track",      { { "mode", 1.0f }, { "pattern", 1.0f }, { "tempo", 122.0f }, { "clapRimLevel", 0.8f }, { "claveBellLevel", 0.6f }, { "variation", 2.0f }, { "variationEvery", 3.0f }, { "volume", 0.66f } }, {} },
        { "Half Asleep",     { { "mode", 1.0f }, { "pattern", 2.0f }, { "tempo", 82.0f }, { "bassLevel", 0.85f }, { "balance", 0.4f }, { "volume", 0.53f } }, {} },
        { "Island Clock",    { { "mode", 1.0f }, { "pattern", 3.0f }, { "tempo", 104.0f }, { "maracasLevel", 0.6f }, { "variation", 10.0f }, { "variationEvery", 2.0f }, { "volume", 1.00f } }, {} },
    };
    return presets;
}
} // namespace omega::rd78
