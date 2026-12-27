#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::rd9
{
// Settings of the sound and which pattern plays; every preset has the same 32 patterns. Pattern numbers here count from 0.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Warehouse",      { { "pattern", 0.0f }, { "tempo", 130.0f }, { "bassAttack", 0.7f }, { "bassDecay", 0.45f }, { "bassLevel", 0.9f }, { "volume", 0.39f } }, {} },
        { "Second City",    { { "pattern", 1.0f }, { "tempo", 122.0f }, { "swing", 0.54f }, { "snareTune", 0.6f }, { "openDecay", 0.35f }, { "volume", 0.45f } }, {} },
        { "Belleville Bus", { { "pattern", 2.0f }, { "tempo", 132.0f }, { "lowTune", 0.3f }, { "lowDecay", 0.35f }, { "hiDecay", 0.3f }, { "rideLevel", 0.55f }, { "volume", 0.37f } }, {} },
        { "Rolling",        { { "pattern", 3.0f }, { "tempo", 136.0f }, { "snareSnappy", 0.8f }, { "snareTone", 0.3f }, { "bassDepth", 0.7f }, { "bassTune", 0.6f }, { "volume", 0.50f } }, {} },
        { "Piano Morning",  { { "pattern", 4.0f }, { "tempo", 124.0f }, { "crashTune", 0.45f }, { "clapLevel", 0.85f }, { "openDecay", 0.5f }, { "volume", 0.38f } }, {} },
        { "Break Room",     { { "pattern", 5.0f }, { "tempo", 104.0f }, { "bassDecay", 0.3f }, { "snareTune", 0.35f }, { "snareTone", 0.65f }, { "volume", 0.64f } }, {} },
        { "Late Garage",    { { "pattern", 6.0f }, { "tempo", 133.0f }, { "swing", 0.58f }, { "bassPitch", 0.6f }, { "hatTune", 0.65f }, { "closedDecay", 0.3f }, { "volume", 0.75f } }, {} },
        { "Slow Machine",   { { "pattern", 7.0f }, { "tempo", 92.0f }, { "bassPitch", 0.3f }, { "bassDecay", 0.85f }, { "bassLevel", 1.0f }, { "snareTone", 0.8f }, { "volume", 0.56f } }, {} },
        { "Shuffle Floor",  { { "pattern", 8.0f }, { "tempo", 126.0f }, { "bassDecay", 0.4f }, { "volume", 0.45f } }, {} },
        { "Tom Tour",       { { "pattern", 9.0f }, { "tempo", 128.0f }, { "lowDecay", 0.7f }, { "midDecay", 0.6f }, { "hiDecay", 0.5f }, { "lowTune", 0.25f }, { "midTune", 0.4f },
                              { "volume", 0.41f } }, {} },
        { "Peak Time",      { { "pattern", 10.0f }, { "tempo", 138.0f }, { "bassAttack", 0.9f }, { "bassDepth", 0.6f }, { "bassSend", 1.0f }, { "waveAttack", 0.35f }, { "rideTune", 0.6f }, { "volume", 0.34f } }, {} },
        { "Under Water",    { { "pattern", 0.0f }, { "tempo", 124.0f }, { "filterOn", 1.0f }, { "cutoff", 900.0f }, { "resonance", 0.6f }, { "bassSend", 1.0f }, { "handClapSend", 1.0f },
                              { "closedHatSend", 1.0f }, { "openHatSend", 1.0f }, { "volume", 0.63f } }, {} },
    };
    return presets;
}
} // namespace omega::rd9
