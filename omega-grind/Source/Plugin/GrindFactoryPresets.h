#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::grind
{
// Our own sounds, across the oscillator's three banks. "pattern" picks one of the eight patterns that come in the first bank
// (GrindSequencer.cpp); unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Ground Down",
          { { "model", 0.0f }, { "range", 1.0f }, { "harmonics", 0.55f }, { "timbre", 0.35f }, { "morph", 0.7f }, { "cutoff", 320.0f }, { "resonance", 0.45f }, { "filterMod", 0.45f },
            { "decay", 0.25f }, { "sustain", 0.25f }, { "pattern", 0.0f }, { "tempo", 118.0f }, { "volume", 0.54f } }, {} },
        { "Folded Steel",
          { { "model", 1.0f }, { "range", 1.0f }, { "harmonics", 0.35f }, { "timbre", 0.25f }, { "morph", 0.4f }, { "timbreAmount", 0.55f }, { "cutoff", 2600.0f }, { "resonance", 0.2f },
            { "vcaMode", 1.0f }, { "gateColour", 0.4f }, { "gateDecay", 0.5f }, { "pattern", 3.0f }, { "tempo", 112.0f }, { "volume", 0.24f } }, { { "timbre", "ENV" } } },
        { "Glass Bells",
          { { "model", 2.0f }, { "range", 3.0f }, { "harmonics", 0.62f }, { "timbre", 0.35f }, { "morph", 0.5f }, { "cutoff", 9000.0f }, { "vcaMode", 1.0f }, { "gateColour", 0.7f },
            { "gateDecay", 0.8f }, { "pattern", 7.0f }, { "tempo", 104.0f }, { "volume", 0.11f } }, {} },
        { "Sand Choir",
          { { "model", 3.0f }, { "range", 2.0f }, { "harmonics", 0.4f }, { "timbre", 0.4f }, { "morph", 0.5f }, { "timbreAmount", 0.35f }, { "lfoRate", 0.18f }, { "cutoff", 2200.0f }, { "attack", 0.25f },
            { "decay", 1.0f }, { "sustain", 0.9f }, { "pattern", 1.0f }, { "tempo", 90.0f }, { "volume", 0.18f } }, { { "timbre", "LFO TRI" } } },
        { "Slow Chords",
          { { "model", 5.0f }, { "range", 2.0f }, { "harmonics", 0.3f }, { "timbre", 0.3f }, { "morph", 0.35f }, { "morphAmount", 0.4f }, { "lfoRate", 0.12f }, { "cutoff", 1800.0f }, { "resonance", 0.15f },
            { "filterMod", 0.15f }, { "attack", 0.08f }, { "decay", 1.2f }, { "sustain", 0.7f }, { "pattern", 1.0f }, { "tempo", 84.0f }, { "volume", 0.19f } }, { { "morph", "LFO TRI" } } },
        { "Broken Speech",
          { { "model", 6.0f }, { "range", 1.0f }, { "harmonics", 0.25f }, { "timbre", 0.5f }, { "morph", 0.3f }, { "morphAmount", 0.7f }, { "lfoRate", 0.6f }, { "cutoff", 6000.0f }, { "decay", 0.3f },
            { "sustain", 0.7f }, { "pattern", 3.0f }, { "tempo", 100.0f }, { "volume", 0.69f } }, { { "morph", "LFO TRI" } } },
        { "Wire And Wood",
          { { "model", 7.0f }, { "range", 2.0f }, { "harmonics", 0.4f }, { "timbre", 0.7f }, { "morph", 0.85f }, { "cutoff", 9000.0f }, { "vcaMode", 2.0f }, { "pattern", 2.0f }, { "tempo", 116.0f },
            { "volume", 0.13f } }, {} },
        { "Eight Wide",
          { { "model", 8.0f }, { "range", 2.0f }, { "harmonics", 0.45f }, { "timbre", 0.5f }, { "morph", 0.5f }, { "cutoff", 900.0f }, { "resonance", 0.25f }, { "filterMod", 0.5f }, { "decay", 0.35f },
            { "sustain", 0.4f }, { "pattern", 2.0f }, { "tempo", 128.0f }, { "volume", 0.34f } }, {} },
        { "Struck Bowls",
          { { "model", 13.0f }, { "range", 2.0f }, { "harmonics", 0.35f }, { "timbre", 0.5f }, { "morph", 0.75f }, { "cutoff", 9000.0f }, { "vcaMode", 2.0f }, { "pattern", 7.0f }, { "tempo", 88.0f },
            { "volume", 0.09f } }, {} },
        { "Iron Foot",
          { { "model", 15.0f }, { "range", 1.0f }, { "harmonics", 0.35f }, { "timbre", 0.4f }, { "morph", 0.55f }, { "cutoff", 9000.0f }, { "vcaMode", 2.0f }, { "pattern", 4.0f }, { "tempo", 126.0f },
            { "volume", 0.45f } }, {} },
        { "Back Wall",
          { { "model", 16.0f }, { "range", 2.0f }, { "harmonics", 0.55f }, { "timbre", 0.5f }, { "morph", 0.5f }, { "cutoff", 12000.0f }, { "vcaMode", 2.0f }, { "pattern", 5.0f }, { "tempo", 126.0f },
            { "volume", 0.32f } }, {} },
        { "Tin Ticks",
          { { "model", 17.0f }, { "range", 3.0f }, { "harmonics", 0.6f }, { "timbre", 0.6f }, { "morph", 0.35f }, { "cutoff", 16000.0f }, { "vcaMode", 2.0f }, { "pattern", 6.0f }, { "tempo", 126.0f },
            { "volume", 0.29f } }, {} },
        { "Six Hands",
          { { "model", 22.0f }, { "range", 2.0f }, { "harmonics", 0.3f }, { "timbre", 0.5f }, { "morph", 0.5f }, { "cutoff", 10000.0f }, { "sustain", 0.8f }, { "decay", 1.0f }, { "pattern", 2.0f },
            { "tempo", 108.0f }, { "volume", 0.15f } }, {} },
        { "Old Strings",
          { { "model", 26.0f }, { "range", 2.0f }, { "harmonics", 0.3f }, { "timbre", 0.6f }, { "morph", 0.5f }, { "cutoff", 4000.0f }, { "attack", 0.3f }, { "decay", 1.5f }, { "sustain", 1.0f },
            { "pattern", 1.0f }, { "tempo", 80.0f }, { "volume", 0.29f } }, {} },
        { "Pocket Money",
          { { "model", 27.0f }, { "range", 2.0f }, { "harmonics", 0.5f }, { "timbre", 0.5f }, { "morph", 0.4f }, { "cutoff", 14000.0f }, { "decay", 0.2f }, { "sustain", 0.4f }, { "pattern", 2.0f },
            { "tempo", 140.0f }, { "volume", 0.26f } }, {} },
    };
    return presets;
}
} // namespace omega::grind
