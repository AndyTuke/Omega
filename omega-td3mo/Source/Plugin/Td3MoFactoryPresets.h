#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::td3mo
{
// Our own sounds for what this one adds: the sub oscillator, longer slides, the three sweeps and the filter's shaking. Each
// comes with one of our own patterns; choosing a sound never changes one. Unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Modded Squelch",
          { { "pattern", 0.0f }, { "cutoff", 0.36f }, { "resonance", 0.78f }, { "envelope", 0.6f }, { "decayNormal", 0.6f }, { "decayAccent", 0.3f }, { "accent", 0.8f },
            { "subOn", 1.0f }, { "volume", 0.65f } }, {} },
        { "Sub Marine",
          { { "pattern", 9.0f }, { "cutoff", 0.3f }, { "resonance", 0.35f }, { "envelope", 0.3f }, { "subOn", 1.0f }, { "subLevel", 2.0f }, { "accent", 0.5f }, { "volume", 0.65f } }, {} },
        { "Slow Motion Slides",
          { { "pattern", 10.0f }, { "cutoff", 0.38f }, { "resonance", 0.75f }, { "envelope", 0.55f }, { "slideTime", 0.6f }, { "decay", 0.6f }, { "accent", 0.7f }, { "volume", 0.60f } }, {} },
        { "Overcooked",
          { { "pattern", 2.0f }, { "cutoff", 0.33f }, { "resonance", 0.85f }, { "envelope", 0.65f }, { "overdrive", 0.8f }, { "muffler", 1.0f }, { "accent", 0.85f }, { "volume", 0.26f } }, {} },
        { "Shaken Filter",
          { { "pattern", 6.0f }, { "cutoff", 0.45f }, { "resonance", 0.7f }, { "envelope", 0.45f }, { "filterFm", 0.55f }, { "accent", 0.6f }, { "volume", 0.64f } }, {} },
        { "Rising Accents",
          { { "pattern", 11.0f }, { "cutoff", 0.25f }, { "resonance", 0.8f }, { "envelope", 0.5f }, { "sweepSpeed", 0.0f }, { "accent", 1.0f }, { "decayAccent", 0.6f },
            { "volume", 0.45f } }, {} },
        { "High Ring",
          { { "pattern", 4.0f }, { "cutoff", 0.3f }, { "resonance", 0.95f }, { "envelope", 0.7f }, { "accentSweep", 1.0f }, { "accent", 0.9f }, { "volume", 0.46f } }, {} },
        { "Soft Shoes",
          { { "pattern", 8.0f }, { "waveform", 0.0f }, { "cutoff", 0.4f }, { "resonance", 0.3f }, { "envelope", 0.3f }, { "softAttack", 0.7f }, { "accent", 0.5f }, { "muffler", 1.0f },
            { "volume", 0.76f } }, {} },
        { "Only the Sub",
          { { "pattern", 13.0f }, { "waveform", 1.0f }, { "subOn", 1.0f }, { "subLevel", 2.0f }, { "cutoff", 0.42f }, { "resonance", 0.4f }, { "envelope", 0.4f }, { "volume", 0.84f } }, {} },
        { "Keyboard Player",
          { { "pattern", 5.0f }, { "tracking", 0.8f }, { "cutoff", 0.34f }, { "resonance", 0.72f }, { "envelope", 0.55f }, { "accent", 0.7f }, { "volume", 0.67f } }, {} },
        { "Everything Loud",
          { { "pattern", 1.0f }, { "accentAll", 1.0f }, { "overdrive", 0.5f }, { "cutoff", 0.32f }, { "resonance", 0.8f }, { "envelope", 0.6f }, { "accent", 0.7f }, { "subOn", 1.0f },
            { "subLevel", 0.0f }, { "volume", 0.35f } }, {} },
        { "Triplet Rubber",
          { { "group", 2.0f }, { "pattern", 1.0f }, { "waveform", 0.0f }, { "cutoff", 0.33f }, { "resonance", 0.7f }, { "envelope", 0.55f }, { "slideTime", 0.25f },
            { "tempo", 136.0f }, { "volume", 0.71f } }, {} },
    };
    return presets;
}
} // namespace omega::td3mo
