#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcanubass
{
// Our own basses and lines. What they play is in VolcaNubassLines.cpp, by these names; unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Warm Glass", { { "tempo", 110.0f }, { "saturation", 0.35f }, { "level", 0.7f }, { "cutoff", 0.38f }, { "peak", 0.35f }, { "egInt", 0.35f }, { "swing", 0.12f }, { "volume", 0.63f } }, {} },
        { "Copper Snake", { { "tempo", 130.0f }, { "level", 0.15f }, { "cutoff", 0.3f }, { "peak", 0.85f }, { "egInt", 0.6f }, { "decay", 0.3f }, { "accent", 0.8f }, { "drive", 0.45f }, { "volume", 0.47f } }, {} },
        { "Night Shift", { { "tempo", 86.0f }, { "wave", 1.0f }, { "saturation", 0.55f }, { "level", 0.8f }, { "cutoff", 0.28f }, { "peak", 0.3f }, { "egInt", 0.3f }, { "decay", 0.55f }, { "swing", 0.2f }, { "volume", 0.56f } }, {} },
        { "Burnt Toast", { { "tempo", 126.0f }, { "saturation", 0.8f }, { "level", 0.6f }, { "cutoff", 0.45f }, { "peak", 0.6f }, { "drive", 0.8f }, { "tone", 0.5f }, { "decay", 0.35f }, { "volume", 0.32f } }, {} },
        { "Lighthouse", { { "tempo", 100.0f }, { "level", 0.5f }, { "peak", 0.75f }, { "egInt", 0.0f }, { "lfoInt", 0.15f }, { "lfoRate", 0.3f }, { "drive", 0.2f }, { "volume", 0.68f } }, {} },
        { "Walking Pace", { { "tempo", 120.0f }, { "wave", 1.0f }, { "saturation", 0.2f }, { "level", 0.6f }, { "cutoff", 0.25f }, { "peak", 0.15f }, { "egInt", 0.42f }, { "decay", 0.42f }, { "swing", 0.25f }, { "drive", 0.0f }, { "volume", 0.89f } }, {} },
        { "Square Meal", { { "tempo", 124.0f }, { "wave", 1.0f }, { "level", 0.4f }, { "cutoff", 0.3f }, { "peak", 0.65f }, { "decay", 0.28f }, { "volume", 0.72f } }, {} },
        { "Bent Fork", { { "tempo", 138.0f }, { "saturation", 0.6f }, { "cutoff", 0.35f }, { "peak", 0.8f }, { "egInt", 0.5f }, { "decay", 0.35f }, { "lfoPitch", 1.0f }, { "lfoCutoff", 0.0f }, { "lfoInt", 0.12f }, { "lfoRate", 0.65f }, { "drive", 0.3f }, { "volume", 0.55f } }, {} },
        { "Overtime", { { "tempo", 144.0f }, { "level", 0.9f }, { "cutoff", 0.4f }, { "peak", 0.45f }, { "egInt", 0.4f }, { "decay", 0.25f }, { "drive", 0.35f }, { "volume", 0.43f } }, {} },
        { "Sleepwalker", { { "tempo", 78.0f }, { "level", 0.55f }, { "cutoff", 0.42f }, { "peak", 0.55f }, { "egInt", 0.1f }, { "lfoRate", 0.45f }, { "drive", 0.1f }, { "volume", 0.78f } }, {} },
        { "Rust And Dust", { { "tempo", 104.0f }, { "saturation", 1.0f }, { "level", 0.7f }, { "cutoff", 0.36f }, { "peak", 0.5f }, { "egInt", 0.45f }, { "drive", 1.0f }, { "tone", 0.38f }, { "volume", 0.31f } }, {} },
        { "Long Goodbye", { { "tempo", 72.0f }, { "wave", 1.0f }, { "saturation", 0.3f }, { "level", 0.75f }, { "cutoff", 0.3f }, { "peak", 0.4f }, { "attack", 0.45f }, { "decay", 0.7f }, { "egInt", 0.4f }, { "volume", 0.61f } }, {} },
        { "Tick Follows Tock", { { "tempo", 128.0f }, { "level", 0.3f }, { "cutoff", 0.3f }, { "peak", 0.7f }, { "egInt", 0.55f }, { "accent", 0.7f }, { "volume", 0.81f } }, {} },
        { "Deep Field", { { "tempo", 90.0f }, { "wave", 1.0f }, { "saturation", 0.5f }, { "cutoff", 0.24f }, { "peak", 0.3f }, { "egInt", 0.25f }, { "decay", 0.6f }, { "volume", 0.64f } }, {} },
        { "Hot Cathode", { { "tempo", 136.0f }, { "saturation", 0.75f }, { "level", 0.45f }, { "cutoff", 0.36f }, { "egInt", 0.55f }, { "decay", 0.32f }, { "accent", 0.9f }, { "drive", 0.6f }, { "tone", 0.6f }, { "volume", 0.36f } }, {} },
    };
    return presets;
}
} // namespace omega::volcanubass
