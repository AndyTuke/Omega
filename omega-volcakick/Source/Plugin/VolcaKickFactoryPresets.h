#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcakick
{
// Our own kicks and basses. What they play is in VolcaKickLines.cpp, by these names; unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Front Door", { { "tempo", 124.0f }, { "bend", 0.62f }, { "time", 0.38f }, { "decay", 0.52f }, { "pulse", 0.45f }, { "drive", 0.25f }, { "volume", 0.38f } }, {} },
        { "Heavy Curtain", { { "tempo", 92.0f }, { "bend", 0.42f }, { "time", 0.45f }, { "decay", 0.82f }, { "pulse", 0.2f }, { "colour", 0.3f }, { "tone", 0.5f }, { "drive", 0.1f }, { "swing", 0.12f }, { "volume", 0.31f } }, {} },
        { "Warehouse Lights", { { "tempo", 138.0f }, { "bend", 0.7f }, { "time", 0.34f }, { "decay", 0.6f }, { "drive", 0.75f }, { "tone", 0.62f }, { "pulse", 0.55f }, { "colour", 0.65f }, { "volume", 0.26f } }, {} },
        { "Rolling Stock", { { "tempo", 130.0f }, { "bend", 0.55f }, { "time", 0.3f }, { "decay", 0.38f }, { "drive", 0.4f }, { "tone", 0.45f }, { "accent", 0.7f }, { "volume", 0.37f } }, {} },
        { "Rubber Boots", { { "tempo", 118.0f }, { "bend", 0.5f }, { "time", 0.6f }, { "decay", 0.45f }, { "pulse", 0.0f }, { "tone", 0.75f }, { "swing", 0.18f }, { "volume", 0.37f } }, {} },
        { "Low Tide", { { "tempo", 84.0f }, { "sustain", 1.0f }, { "attack", 0.1f }, { "decay", 0.4f }, { "bend", 0.2f }, { "time", 0.3f }, { "pulse", 0.0f }, { "drive", 0.35f }, { "tone", 0.45f }, { "volume", 0.25f } }, {} },
        { "Tin Drum Major", { { "tempo", 126.0f }, { "pitch", 0.62f }, { "bend", 0.45f }, { "time", 0.42f }, { "decay", 0.36f }, { "pulse", 0.6f }, { "colour", 0.8f }, { "tone", 0.9f }, { "volume", 0.36f } }, {} },
        { "Broken Lift", { { "tempo", 140.0f }, { "bend", 0.58f }, { "time", 0.7f }, { "decay", 0.5f }, { "drive", 0.55f }, { "tone", 0.65f }, { "volume", 0.31f } }, {} },
        { "Gas Main", { { "tempo", 150.0f }, { "bend", 0.66f }, { "time", 0.42f }, { "decay", 0.7f }, { "drive", 1.0f }, { "tone", 0.55f }, { "pulse", 0.5f }, { "volume", 0.24f } }, {} },
        { "Soft Shoe", { { "tempo", 112.0f }, { "bend", 0.35f }, { "time", 0.22f }, { "decay", 0.4f }, { "attack", 0.15f }, { "pulse", 0.15f }, { "colour", 0.2f }, { "tone", 0.4f }, { "drive", 0.0f }, { "swing", 0.25f }, { "volume", 0.49f } }, {} },
        { "Night Bus Home", { { "tempo", 136.0f }, { "sustain", 1.0f }, { "bend", 0.3f }, { "time", 0.35f }, { "decay", 0.3f }, { "drive", 0.6f }, { "tone", 0.42f }, { "pulse", 0.25f }, { "volume", 0.24f } }, {} },
        { "Stairwell", { { "tempo", 122.0f }, { "pitch", 0.5f }, { "bend", 0.6f }, { "time", 0.55f }, { "decay", 0.55f }, { "tone", 0.8f }, { "drive", 0.3f }, { "volume", 0.34f } }, {} },
        { "Upside Down", { { "tempo", 128.0f }, { "bend", 0.55f }, { "time", 0.5f }, { "decay", 0.5f }, { "drive", 0.45f }, { "tone", 0.6f }, { "volume", 0.33f } }, {} },
        { "Heartbeat", { { "tempo", 70.0f }, { "bend", 0.4f }, { "time", 0.32f }, { "decay", 0.5f }, { "pulse", 0.1f }, { "colour", 0.2f }, { "tone", 0.35f }, { "drive", 0.15f }, { "volume", 0.42f } }, {} },
        { "Steam Hammer", { { "tempo", 132.0f }, { "bend", 0.85f }, { "time", 0.3f }, { "decay", 0.48f }, { "drive", 0.85f }, { "tone", 0.72f }, { "pulse", 0.9f }, { "colour", 0.9f }, { "volume", 0.29f } }, {} },
    };
    return presets;
}
} // namespace omega::volcakick
