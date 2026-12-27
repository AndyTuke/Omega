#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::rd8
{
// Settings of the sound and which pattern plays; every preset has the same 32 patterns. Pattern numbers here count from 0.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Low End",       { { "pattern", 0.0f }, { "tempo", 92.0f }, { "bassDecay", 0.75f }, { "bassLevel", 0.9f }, { "volume", 0.61f } }, {} },
        { "Starship",      { { "pattern", 1.0f }, { "tempo", 126.0f }, { "bassDecay", 0.35f }, { "snareSnappy", 0.7f }, { "cowbellLevel", 0.6f }, { "volume", 0.77f } }, {} },
        { "Bedroom Slow",  { { "pattern", 2.0f }, { "tempo", 72.0f }, { "swing", 0.56f }, { "bassDecay", 0.8f }, { "midConga", 1.0f }, { "closedHatLevel", 0.5f }, { "volume", 0.88f } }, {} },
        { "Four Walls",    { { "pattern", 3.0f }, { "tempo", 124.0f }, { "bassTone", 0.8f }, { "bassDecay", 0.3f }, { "openDecay", 0.4f }, { "claves", 1.0f }, { "volume", 0.58f } }, {} },
        { "Trunk Rattle",  { { "pattern", 4.0f }, { "tempo", 140.0f }, { "bassTuning", 0.2f }, { "bassDecay", 1.0f }, { "bassLevel", 1.0f }, { "snareTone", 0.7f }, { "closedTone", 0.7f }, { "volume", 0.35f } }, {} },
        { "Conga Line",    { { "pattern", 5.0f }, { "tempo", 112.0f }, { "lowConga", 1.0f }, { "midConga", 1.0f }, { "hiConga", 1.0f }, { "claves", 1.0f }, { "maracas", 1.0f },
                             { "lowTomLevel", 0.9f }, { "midTomLevel", 0.9f }, { "hiTomLevel", 0.9f }, { "volume", 0.43f } }, {} },
        { "Skyline",       { { "pattern", 6.0f }, { "tempo", 118.0f }, { "cymbalDecay", 0.8f }, { "snareTone", 0.65f }, { "snareSend", 1.0f }, { "waveSustain", 0.4f }, { "volume", 0.71f } }, {} },
        { "Half Speed",    { { "pattern", 7.0f }, { "tempo", 146.0f }, { "bassTuning", 0.15f }, { "bassDecay", 0.95f }, { "lowTuning", 0.2f }, { "clapOffset", 0.75f }, { "volume", 0.93f } }, {} },
        { "Swinger",       { { "pattern", 8.0f }, { "tempo", 96.0f }, { "openTone", 0.4f }, { "closedTone", 0.4f }, { "volume", 0.78f } }, {} },
        { "Machine Soul",  { { "pattern", 9.0f }, { "tempo", 110.0f }, { "swing", 0.54f }, { "chance", 0.5f }, { "flam", 14.0f }, { "volume", 0.72f } }, {} },
        { "Shaker Room",   { { "pattern", 10.0f }, { "tempo", 104.0f }, { "maracas", 1.0f }, { "claves", 1.0f }, { "bassDecay", 0.6f }, { "volume", 0.75f } }, {} },
        { "Filtered Floor", { { "pattern", 3.0f }, { "tempo", 122.0f }, { "filterOn", 1.0f }, { "cutoff", 1800.0f }, { "resonance", 0.55f }, { "closedHatSend", 1.0f }, { "openHatSend", 1.0f },
                             { "handClapSend", 1.0f }, { "rimShotSend", 1.0f }, { "volume", 0.70f } }, {} },
    };
    return presets;
}
} // namespace omega::rd8
