#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::rs9
{
// Which pattern plays, how fast, and the tracks' notes; every preset has the same 32 patterns. Pattern numbers here count
// from 0.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Four To Go",       { { "pattern", 0.0f }, { "tempo", 126.0f } }, {} },
        // C1 and D1 are the two channels of a Syncussion.
        { "Two Voices",       { { "pattern", 1.0f }, { "tempo", 118.0f } }, {} },
        // C1 to D#1 are the four channels of an SDS-3.
        { "Four Toms",        { { "pattern", 2.0f }, { "tempo", 112.0f }, { "note2", 37.0f }, { "note3", 38.0f }, { "note4", 39.0f } }, {} },
        { "Disco Fall",       { { "pattern", 3.0f }, { "tempo", 122.0f } }, {} },
        { "Electro Corner",   { { "pattern", 4.0f }, { "tempo", 114.0f } }, {} },
        { "Half Time",        { { "pattern", 5.0f }, { "tempo", 140.0f } }, {} },
        { "Threes And Fours", { { "pattern", 6.0f }, { "tempo", 124.0f } }, {} },
        { "Dice Box",         { { "pattern", 7.0f }, { "tempo", 120.0f }, { "chance", 0.45f } }, {} },
        { "Swung Sixes",      { { "pattern", 8.0f }, { "tempo", 96.0f } }, {} },
        { "Slow Waltz",       { { "pattern", 9.0f }, { "tempo", 84.0f } }, {} },
        { "Broken Up",        { { "pattern", 10.0f }, { "tempo", 168.0f }, { "flam", 14.0f } }, {} },
        { "Slow Sweep",       { { "pattern", 11.0f }, { "tempo", 100.0f }, { "swing", 0.56f } }, {} },
    };
    return presets;
}
} // namespace omega::rs9
