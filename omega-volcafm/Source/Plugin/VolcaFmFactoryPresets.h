#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcafm
{
// Our own. What they play is in VolcaFmLines.cpp, by these names; unlisted controls are at their first settings. program counts
// from 0. arpType: 1 to 3 up, 4 to 6 down, 7 to 9 at random, over so many octaves. arpDiv: 3 is a quarter of a beat, 5 a half.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Corner Table", { { "program", 0.0f }, { "tempo", 88.0f }, { "chorus", 1.0f }, { "chorusDepth", 0.6f }, { "reverb", 1.0f }, { "reverbDepth", 0.25f }, { "volume", 0.33f } }, {} },
        { "Lately Again", { { "program", 8.0f }, { "tempo", 122.0f }, { "voiceMode", 1.0f }, { "volume", 0.51f } }, {} },
        { "Bus Shelter", { { "program", 4.0f }, { "tempo", 76.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.6f }, { "volume", 0.27f } }, {} },
        { "Hoist The Flag", { { "program", 12.0f }, { "tempo", 116.0f }, { "chorus", 1.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.3f }, { "volume", 0.38f } }, {} },
        { "Bamboo Lift", { { "program", 6.0f }, { "tempo", 112.0f }, { "arp", 1.0f }, { "arpType", 2.0f }, { "arpDiv", 3.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.3f }, { "volume", 0.54f } }, {} },
        { "Warehouse Door", { { "program", 21.0f }, { "tempo", 128.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.35f }, { "volume", 0.36f } }, {} },
        { "Slow Ferry", { { "program", 16.0f }, { "tempo", 70.0f }, { "chorus", 1.0f }, { "chorusDepth", 0.7f }, { "reverb", 1.0f }, { "reverbDepth", 0.5f }, { "volume", 0.34f } }, {} },
        { "Thumbs Up", { { "program", 9.0f }, { "tempo", 104.0f }, { "volume", 0.42f } }, {} },
        { "Bleep Street", { { "program", 22.0f }, { "tempo", 126.0f }, { "voiceMode", 1.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.3f }, { "volume", 0.55f } }, {} },
        { "Pier Organ", { { "program", 18.0f }, { "tempo", 118.0f }, { "chorus", 1.0f }, { "chorusDepth", 0.8f }, { "volume", 0.35f } }, {} },
        { "Six Abreast", { { "program", 23.0f }, { "tempo", 130.0f }, { "voiceMode", 2.0f }, { "volume", 0.26f } }, {} },
        { "Ice Cream Van", { { "program", 5.0f }, { "tempo", 100.0f }, { "arp", 1.0f }, { "arpType", 1.0f }, { "arpDiv", 4.0f }, { "chorus", 1.0f }, { "reverb", 1.0f }, { "volume", 0.53f } }, {} },
        { "Kettle Song", { { "program", 14.0f }, { "tempo", 96.0f }, { "voiceMode", 1.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.5f }, { "volume", 0.39f } }, {} },
        { "Changing Trains", { { "program", 25.0f }, { "tempo", 124.0f }, { "chorus", 1.0f }, { "chorusDepth", 0.4f }, { "volume", 0.55f } }, {} },
        { "Long Exposure", { { "program", 26.0f }, { "tempo", 64.0f }, { "chorus", 1.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.6f }, { "volume", 0.31f } }, {} },
        { "Scrap Yard", { { "program", 30.0f }, { "tempo", 120.0f }, { "reverb", 1.0f }, { "reverbDepth", 0.2f }, { "volume", 0.67f } }, {} },
    };
    return presets;
}
} // namespace omega::volcafm
