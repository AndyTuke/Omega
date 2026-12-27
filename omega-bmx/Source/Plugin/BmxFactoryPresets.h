#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::bmx
{
// Settings of the sound and which pattern plays; every preset has the same 32 patterns. Pattern numbers here count from 0.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Block Party",    { { "pattern", 0.0f }, { "tempo", 100.0f }, { "swing", 0.54f }, { "volume", 0.86f } }, {} },
        { "Two Mics",       { { "pattern", 1.0f }, { "tempo", 94.0f }, { "bassTune", -2.0f }, { "bassDecay", 0.7f }, { "snareTune", -1.0f }, { "snareDrive", 0.25f }, { "snarePan", 0.0f }, { "volume", 0.68f } }, {} },
        { "Electro",        { { "pattern", 2.0f }, { "tempo", 118.0f }, { "perc2Tune", 2.0f }, { "perc2Pan", 0.5f }, { "perc1Pan", -0.6f }, { "bassSend", 1.0f }, { "waveAttack", 0.35f }, { "volume", 0.55f } }, {} },
        { "Synth Pop",      { { "pattern", 3.0f }, { "tempo", 126.0f }, { "snareSend", 1.0f }, { "waveSustain", 0.4f }, { "waveAttack", 0.2f }, { "snarePan", 0.0f }, { "hiHatTune", 2.0f }, { "volume", 0.70f } }, {} },
        { "Low And Slow",   { { "pattern", 9.0f }, { "tempo", 82.0f }, { "swing", 0.58f }, { "bassTune", -5.0f }, { "bassDecay", 1.0f }, { "bassDrive", 0.3f }, { "snareTune", -4.0f },
                              { "snarePan", 0.0f }, { "volume", 0.70f } }, {} },
        { "Six Toms",       { { "pattern", 6.0f }, { "tempo", 120.0f }, { "toms1Decay", 1.0f }, { "toms2Decay", 1.0f }, { "toms1Tune", -3.0f }, { "toms2Tune", -3.0f }, { "toms1Pan", -0.7f },
                              { "toms2Pan", 0.7f }, { "volume", 0.46f } }, {} },
        { "Four Bits",      { { "pattern", 12.0f }, { "tempo", 88.0f }, { "bassBits", 5.0f }, { "snareBits", 4.0f }, { "hiHatBits", 4.0f }, { "toms1Bits", 4.0f }, { "toms2Bits", 4.0f },
                              { "cymbalBits", 5.0f }, { "perc1Bits", 4.0f }, { "perc2Bits", 4.0f }, { "bassTune", -3.0f }, { "volume", 0.73f } }, {} },
        { "Filtered Floor", { { "pattern", 4.0f }, { "tempo", 124.0f }, { "filterOn", 1.0f }, { "cutoff", 2400.0f }, { "resonance", 0.5f }, { "hiHatSend", 1.0f }, { "perc2Send", 1.0f },
                              { "toms1Send", 1.0f }, { "volume", 0.72f } }, {} },
    };
    return presets;
}
} // namespace omega::bmx
