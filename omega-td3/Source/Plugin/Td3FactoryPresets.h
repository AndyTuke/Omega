#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::td3
{
// Our own sounds, each with one of our own patterns to hear it by; the patterns themselves are the project's, so choosing a
// sound never changes one. Unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Squelch One",
          { { "pattern", 0.0f }, { "cutoff", 0.38f }, { "resonance", 0.75f }, { "envelope", 0.55f }, { "decay", 0.4f }, { "accent", 0.7f }, { "volume", 0.56f } }, {} },
        { "Rubber Bass",
          { { "pattern", 9.0f }, { "cutoff", 0.42f }, { "resonance", 0.25f }, { "envelope", 0.3f }, { "decay", 0.3f }, { "accent", 0.4f }, { "volume", 0.61f } }, {} },
        { "Acid Rain",
          { { "pattern", 2.0f }, { "cutoff", 0.3f }, { "resonance", 0.92f }, { "envelope", 0.7f }, { "decay", 0.55f }, { "accent", 0.85f }, { "volume", 0.50f } }, {} },
        { "Hollow Walk",
          { { "pattern", 8.0f }, { "waveform", 1.0f }, { "cutoff", 0.36f }, { "resonance", 0.45f }, { "envelope", 0.35f }, { "decay", 0.35f }, { "accent", 0.5f }, { "volume", 0.72f } }, {} },
        { "Pedal Down",
          { { "pattern", 1.0f }, { "cutoff", 0.4f }, { "resonance", 0.8f }, { "envelope", 0.6f }, { "decay", 0.45f }, { "accent", 0.8f }, { "distortionOn", 1.0f },
            { "distortion", 0.6f }, { "tone", 0.55f }, { "level", 0.5f }, { "volume", 0.23f } }, {} },
        { "Burnt Square",
          { { "pattern", 11.0f }, { "waveform", 1.0f }, { "cutoff", 0.34f }, { "resonance", 0.7f }, { "envelope", 0.55f }, { "decay", 0.5f }, { "accent", 0.75f },
            { "distortionOn", 1.0f }, { "distortion", 0.85f }, { "tone", 0.4f }, { "level", 0.45f }, { "volume", 0.22f } }, {} },
        { "Triplet Trouble",
          { { "group", 2.0f }, { "pattern", 0.0f }, { "cutoff", 0.35f }, { "resonance", 0.8f }, { "envelope", 0.6f }, { "decay", 0.35f }, { "accent", 0.7f }, { "tempo", 138.0f },
            { "volume", 0.52f } }, {} },
        { "Long Tail",
          { { "pattern", 12.0f }, { "cutoff", 0.28f }, { "resonance", 0.7f }, { "envelope", 0.8f }, { "decay", 0.95f }, { "accent", 0.6f }, { "tempo", 118.0f }, { "volume", 0.57f } }, {} },
        { "Whistler",
          { { "pattern", 6.0f }, { "cutoff", 0.6f }, { "resonance", 1.0f }, { "envelope", 0.35f }, { "decay", 0.5f }, { "accent", 0.6f }, { "volume", 0.51f } }, {} },
        { "Under the Floor",
          { { "pattern", 13.0f }, { "waveform", 1.0f }, { "cutoff", 0.22f }, { "resonance", 0.2f }, { "envelope", 0.2f }, { "decay", 0.3f }, { "accent", 0.3f }, { "tune", -5.0f },
            { "volume", 0.90f } }, {} },
        { "Up and Away",
          { { "pattern", 4.0f }, { "cutoff", 0.45f }, { "resonance", 0.85f }, { "envelope", 0.65f }, { "decay", 0.25f }, { "accent", 1.0f }, { "tempo", 132.0f }, { "volume", 0.50f } }, {} },
        { "Four in a Chain",
          { { "pattern", 0.0f }, { "patternLast", 4.0f }, { "cutoff", 0.36f }, { "resonance", 0.78f }, { "envelope", 0.6f }, { "decay", 0.42f }, { "accent", 0.75f }, { "volume", 0.56f } }, {} },
    };
    return presets;
}
} // namespace omega::td3
