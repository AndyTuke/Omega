#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::rd6
{
// Settings of the sound and which pattern plays; every preset has the same 32 patterns. Numbers count from 0.
// VOLUME is set so that all sound as loud as each other: scripts/levels.sh rd6.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Silver Box",   { { "pattern", 0.0f }, { "tempo", 128.0f }, { "volume", 0.82f } }, {} },
        { "Night Bus",    { { "pattern", 1.0f }, { "tempo", 112.0f }, { "bassLevel", 0.65f }, { "hatLevel", 0.4f }, { "volume", 0.94f } }, {} },
        { "Post Punk",    { { "pattern", 2.0f }, { "tempo", 152.0f }, { "snareLevel", 0.6f }, { "hatLevel", 0.35f }, { "volume", 0.53f } }, {} },
        { "Acid Crunch",  { { "pattern", 0.0f }, { "tempo", 134.0f }, { "distortionOn", 1.0f }, { "distortion", 0.45f }, { "tone", 4000.0f }, { "bassLevel", 0.7f }, { "volume", 0.74f } }, {} },
        { "Tin Foil",     { { "pattern", 3.0f }, { "tempo", 124.0f }, { "cymbalLevel", 0.35f }, { "hatLevel", 0.55f }, { "clap", 1.0f }, { "volume", 0.41f } }, {} },
        { "Tom Ladder",   { { "pattern", 4.0f }, { "tempo", 118.0f }, { "tomLevel", 0.75f }, { "accent", 0.7f }, { "volume", 0.54f } }, {} },
        { "Broken Radio", { { "pattern", 5.0f }, { "tempo", 98.0f }, { "distortionOn", 1.0f }, { "distortion", 0.75f }, { "tone", 1200.0f }, { "accent", 0.8f }, { "volume", 0.63f } }, {} },
        { "Half Light",   { { "pattern", 6.0f }, { "tempo", 84.0f }, { "bassLevel", 0.75f }, { "cymbalLevel", 0.3f }, { "hatLevel", 0.35f }, { "volume", 0.84f } }, {} },
        { "Triplets",     { { "pattern", 7.0f }, { "tempo", 96.0f }, { "bassLevel", 0.6f }, { "volume", 1.00f } }, {} },
    };
    return presets;
}
} // namespace omega::rd6
