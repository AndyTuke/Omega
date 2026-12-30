#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::tb303
{
// Our own settings of its knobs, each with one of our own patterns to hear it by; the patterns themselves are the project's,
// so choosing a sound never changes one. Unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Out of the Box",
          { { "pattern", 0.0f }, { "cutoff", 0.5f }, { "resonance", 0.5f }, { "envelope", 0.5f }, { "decay", 0.5f }, { "accent", 0.5f }, { "volume", 0.59f } }, {} },
        { "Warehouse",
          { { "pattern", 2.0f }, { "cutoff", 0.45f }, { "resonance", 0.95f }, { "envelope", 0.7f }, { "decay", 0.55f }, { "accent", 0.9f }, { "tempo", 126.0f }, { "volume", 0.48f } }, {} },
        { "Hollow Square",
          { { "pattern", 8.0f }, { "waveform", 1.0f }, { "cutoff", 0.55f }, { "resonance", 0.6f }, { "envelope", 0.55f }, { "decay", 0.45f }, { "accent", 0.6f }, { "volume", 0.70f } }, {} },
        { "Bass Player Wanted",
          { { "pattern", 9.0f }, { "cutoff", 0.62f }, { "resonance", 0.1f }, { "envelope", 0.45f }, { "decay", 0.5f }, { "accent", 0.3f }, { "tempo", 112.0f }, { "volume", 0.51f } }, {} },
        { "Climbing Accents",
          { { "pattern", 4.0f }, { "cutoff", 0.35f }, { "resonance", 0.9f }, { "envelope", 0.5f }, { "decay", 0.3f }, { "accent", 1.0f }, { "tempo", 130.0f }, { "volume", 0.49f } }, {} },
        { "Square Bubbles",
          { { "pattern", 6.0f }, { "waveform", 1.0f }, { "cutoff", 0.4f }, { "resonance", 0.98f }, { "envelope", 0.8f }, { "decay", 0.35f }, { "accent", 0.8f }, { "tempo", 124.0f }, { "volume", 0.54f } }, {} },
        { "Long Goodbye",
          { { "pattern", 12.0f }, { "cutoff", 0.3f }, { "resonance", 0.85f }, { "envelope", 0.95f }, { "decay", 1.0f }, { "accent", 0.6f }, { "tempo", 118.0f }, { "volume", 0.56f } }, {} },
        { "Flat Battery",
          { { "pattern", 13.0f }, { "waveform", 1.0f }, { "cutoff", 0.2f }, { "resonance", 0.35f }, { "envelope", 0.25f }, { "decay", 0.3f }, { "accent", 0.4f }, { "tune", -5.0f }, { "volume", 0.94f } }, {} },
        { "Three in the Morning",
          { { "group", 2.0f }, { "pattern", 0.0f }, { "cutoff", 0.48f }, { "resonance", 0.88f }, { "envelope", 0.6f }, { "decay", 0.4f }, { "accent", 0.75f }, { "tempo", 136.0f }, { "volume", 0.50f } }, {} },
        { "Wide Open",
          { { "pattern", 1.0f }, { "cutoff", 1.0f }, { "resonance", 0.8f }, { "envelope", 0.4f }, { "decay", 0.5f }, { "accent", 0.7f }, { "tempo", 128.0f }, { "volume", 0.61f } }, {} },
    };
    return presets;
}
} // namespace omega::tb303
