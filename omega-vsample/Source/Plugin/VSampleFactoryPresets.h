#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::vsample
{
// Our own sequences, each with a second one and a song of the two. What the parts play is in VSampleBeats.cpp, by these names; unlisted
// controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Basement Tape", { { "tempo", 92.0f }, { "swing", 0.25f }, { "volume", 0.5f } }, {} },
        { "Warehouse Door", { { "tempo", 126.0f }, { "reverbMix", 0.35f }, { "volume", 0.5f } }, {} },
        { "Tape Dust", { { "tempo", 82.0f }, { "swing", 0.3f }, { "volume", 0.5f } }, {} },
        { "Steel Yard", { { "tempo", 134.0f }, { "volume", 0.5f } }, {} },
        { "Paper Lanterns", { { "tempo", 98.0f }, { "swing", 0.12f }, { "reverbMix", 0.5f }, { "volume", 0.5f } }, {} },
        { "Half Speed", { { "tempo", 140.0f }, { "reverbMix", 0.55f }, { "volume", 0.5f } }, {} },
        { "Quick Feet", { { "tempo", 168.0f }, { "volume", 0.5f } }, {} },
        { "Night Bus", { { "tempo", 132.0f }, { "swing", 0.3f }, { "reverbMix", 0.55f }, { "volume", 0.5f } }, {} },
        { "Box Of Toys", { { "tempo", 112.0f }, { "swing", 0.1f }, { "volume", 0.5f } }, {} },
        { "Iron Lung", { { "tempo", 88.0f }, { "reverbMix", 0.55f }, { "volume", 0.5f } }, {} },
        { "Seven Steps", { { "tempo", 118.0f }, { "volume", 0.5f } }, {} },
        { "Chopped Choir", { { "tempo", 122.0f }, { "swing", 0.15f }, { "volume", 0.5f } }, {} },
        { "Water Clock", { { "tempo", 74.0f }, { "reverbMix", 0.6f }, { "volume", 0.5f } }, {} },
        { "Shaken Loose", { { "tempo", 104.0f }, { "swing", 0.2f }, { "volume", 0.5f } }, {} },
        { "Acid Rain", { { "tempo", 128.0f }, { "swing", 0.08f }, { "volume", 0.5f } }, {} },
        { "Broken Radio", { { "tempo", 108.0f }, { "volume", 0.5f } }, {} },
    };
    return presets;
}
} // namespace omega::vsample
