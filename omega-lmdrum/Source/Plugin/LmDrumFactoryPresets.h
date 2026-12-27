#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::lmdrum
{
// Settings of the sound and which pattern plays; every preset has the same 32 patterns. Pattern numbers here count from 0.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Studio Kit",     { { "pattern", 0.0f }, { "tempo", 112.0f }, { "hiHatPan", 0.3f }, { "cabasaPan", -0.6f }, { "hiTomPan", 0.5f }, { "loTomPan", -0.5f },
                              { "ridePan", 0.35f }, { "crashPan", -0.35f }, { "tambourinePan", 0.6f }, { "hiCongaPan", 0.4f }, { "loCongaPan", -0.4f }, { "volume", 0.84f } }, {} },
        { "Purple Funk",    { { "pattern", 2.0f }, { "tempo", 118.0f }, { "swing", 0.54f }, { "snareTune", 0.2f }, { "sidestickPan", 0.4f }, { "cowbellPan", 0.4f },
                              { "clapsPan", -0.3f }, { "drumClock", 29000.0f }, { "clapsSend", 1.0f }, { "snareSend", 1.0f }, { "waveAttack", 0.35f }, { "waveSustain", 0.3f }, { "volume", 0.60f } }, {} },
        { "Slow And Deep",  { { "pattern", 11.0f }, { "tempo", 84.0f }, { "swing", 0.6f }, { "snareTune", 0.12f }, { "drumClock", 24000.0f }, { "bassSend", 1.0f },
                              { "waveSustain", 0.35f }, { "hiHatPan", 0.25f }, { "cowbellPan", -0.5f }, { "volume", 0.70f } }, {} },
        { "Tight And Dry",  { { "pattern", 10.0f }, { "tempo", 132.0f }, { "bassSend", 1.0f }, { "snareSend", 1.0f }, { "hiTomSend", 1.0f }, { "midTomSend", 1.0f },
                              { "loTomSend", 1.0f }, { "waveAttack", 0.5f }, { "waveSustain", -0.7f }, { "hatDecay", 0.12f }, { "tambourinePan", 0.4f }, { "volume", 0.66f } }, {} },
        { "Filtered Top",   { { "pattern", 3.0f }, { "tempo", 124.0f }, { "filterOn", 1.0f }, { "cutoff", 2600.0f }, { "resonance", 0.45f }, { "hiHatSend", 1.0f },
                              { "tambourineSend", 1.0f }, { "clapsSend", 1.0f }, { "cabasaSend", 1.0f }, { "tambourinePan", 0.5f }, { "hiHatPan", -0.2f }, { "volume", 0.95f } }, {} },
        { "Crunched Low",   { { "pattern", 8.0f }, { "tempo", 92.0f }, { "swing", 0.58f }, { "drumClock", 17000.0f }, { "snareTune", 0.05f }, { "hiTomTune", 0.2f },
                              { "midTomTune", 0.12f }, { "loTomTune", 0.06f }, { "hatDecay", 0.6f }, { "volume", 0.73f } }, {} },
    };
    return presets;
}
} // namespace omega::lmdrum
