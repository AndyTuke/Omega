#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcabass
{
// Our own basses and lines. What they play is in VolcaBassLines.cpp, by these names; unlisted controls are at their first settings.
// group: 0 each oscillator its own line, 1 the first two together, 2 all together.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Low Tide", { { "tempo", 104.0f }, { "pitch2", 0.54f }, { "pitch3", 0.0f }, { "cutoff", 0.5f }, { "egInt", 0.25f }, { "decay", 0.5f }, { "volume", 0.42f } }, {} },
        { "Acid Reflex", { { "tempo", 132.0f }, { "mute2", 1.0f }, { "mute3", 1.0f }, { "cutoff", 0.45f }, { "peak", 0.8f }, { "egInt", 0.35f }, { "decay", 0.3f }, { "slideTime", 0.45f }, { "volume", 0.49f } }, {} },
        { "Three Deep", { { "tempo", 116.0f }, { "group", 0.0f }, { "wave3", 1.0f }, { "cutoff", 0.58f }, { "peak", 0.5f }, { "egInt", 0.2f }, { "decay", 0.35f }, { "volume", 0.41f } }, {} },
        { "Wobble Board", { { "tempo", 140.0f }, { "pitch2", 0.55f }, { "pitch3", 0.0f }, { "wave3", 1.0f }, { "cutoff", 0.42f }, { "peak", 0.65f }, { "lfoInt", 0.55f }, { "lfoRate", 0.58f }, { "lfoWave", 0.0f }, { "egInt", 0.05f }, { "volume", 0.46f } }, {} },
        { "Fifth Column", { { "tempo", 124.0f }, { "pitch2", 0.852f }, { "pitch3", 0.53f }, { "cutoff", 0.5f }, { "peak", 0.45f }, { "decay", 0.4f }, { "volume", 0.41f } }, {} },
        { "Rubber Room", { { "tempo", 118.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "pitch2", 0.56f }, { "mute3", 1.0f }, { "ampEg", 1.0f }, { "cutoff", 0.42f }, { "peak", 0.7f }, { "egInt", 0.4f }, { "decay", 0.3f }, { "volume", 0.78f } }, {} },
        { "Night Bus", { { "tempo", 90.0f }, { "wave1", 1.0f }, { "pitch2", 0.46f }, { "pitch3", 0.0f }, { "cutoff", 0.38f }, { "peak", 0.3f }, { "egInt", 0.3f }, { "decay", 0.65f }, { "volume", 0.43f } }, {} },
        { "Square Dance", { { "tempo", 128.0f }, { "group", 1.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "wave3", 1.0f }, { "pitch2", 1.0f }, { "cutoff", 0.55f }, { "egInt", 0.25f }, { "decay", 0.3f }, { "volume", 0.39f } }, {} },
        { "Tidal Drone", { { "tempo", 80.0f }, { "pitch2", 0.57f }, { "pitch3", 0.44f }, { "cutoff", 0.4f }, { "peak", 0.4f }, { "lfoInt", 0.12f }, { "lfoRate", 0.2f }, { "egInt", 0.0f }, { "volume", 0.41f } }, {} },
        { "Hoover Dam", { { "tempo", 138.0f }, { "pitch1", 0.58f }, { "pitch2", 0.42f }, { "pitch3", 1.0f }, { "cutoff", 0.72f }, { "peak", 0.35f }, { "egInt", 0.1f }, { "lfoPitch", 1.0f }, { "lfoCutoff", 0.0f }, { "lfoInt", 0.12f }, { "lfoRate", 0.7f }, { "volume", 0.40f } }, {} },
        { "Pocket Funk", { { "tempo", 104.0f }, { "wave2", 1.0f }, { "pitch2", 0.52f }, { "mute3", 1.0f }, { "cutoff", 0.4f }, { "peak", 0.6f }, { "egInt", 0.42f }, { "decay", 0.32f }, { "attack", 0.15f }, { "volume", 0.44f } }, {} },
        { "Self Portrait", { { "tempo", 112.0f }, { "peak", 1.0f }, { "cutoff", 0.45f }, { "egInt", 0.0f }, { "mute2", 1.0f }, { "mute3", 1.0f }, { "wave1", 1.0f }, { "volume", 0.30f } }, {} },
        { "Seven League", { { "tempo", 126.0f }, { "group", 0.0f }, { "wave2", 1.0f }, { "pitch2", 0.0f }, { "cutoff", 0.5f }, { "peak", 0.55f }, { "egInt", 0.3f }, { "decay", 0.35f }, { "volume", 0.45f } }, {} },
        { "Steam Hammer", { { "tempo", 145.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "wave3", 1.0f }, { "pitch2", 0.54f }, { "pitch3", 0.46f }, { "cutoff", 0.45f }, { "peak", 0.75f }, { "egInt", 0.3f }, { "decay", 0.25f }, { "volume", 0.40f } }, {} },
        { "Organ Loft", { { "tempo", 108.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "wave3", 1.0f }, { "pitch2", 0.852f }, { "pitch3", 1.0f }, { "cutoff", 0.62f }, { "peak", 0.1f }, { "egInt", 0.05f }, { "lfoAmp", 1.0f }, { "lfoCutoff", 0.0f }, { "lfoInt", 0.3f }, { "lfoRate", 0.68f }, { "volume", 0.44f } }, {} },
        { "Slow Worm", { { "tempo", 96.0f }, { "pitch2", 0.53f }, { "mute3", 1.0f }, { "slideTime", 0.85f }, { "cutoff", 0.5f }, { "peak", 0.7f }, { "egInt", 0.1f }, { "lfoRate", 0.5f }, { "volume", 0.42f } }, {} },
    };
    return presets;
}
} // namespace omega::volcabass
