#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::mc202
{
// Our own settings of its sliders. The notes are the project's, so choosing a sound never changes them. What is not listed
// stands as in a new one.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "First Light", { { "volume", 0.78f } }, {} },
        { "Rubber Bass",
          { { "range", 0.0f }, { "sub", 0.8f }, { "subWave", 2.0f }, { "cutoff", 120.0f }, { "resonance", 0.45f }, { "envDepth", 0.38f }, { "keyFollow", 0.4f }, { "decay", 0.42f }, { "sustain", 0.25f }, { "release", 0.12f }, { "accent", 0.45f }, { "volume", 0.82f } }, {} },
        { "Silver Squelch",
          { { "cutoff", 160.0f }, { "resonance", 0.86f }, { "envDepth", 0.55f }, { "decay", 0.38f }, { "sustain", 0.0f }, { "release", 0.3f }, { "sub", 0.3f }, { "accent", 0.8f }, { "portamento", 0.45f }, { "volume", 0.34f } }, {} },
        { "Hollow Pipe",
          { { "range", 2.0f }, { "saw", 0.0f }, { "pulse", 1.0f }, { "sub", 0.0f }, { "cutoff", 900.0f }, { "resonance", 0.2f }, { "envDepth", 0.15f }, { "attack", 0.25f }, { "sustain", 0.9f }, { "release", 0.3f }, { "lfoRate", 0.62f }, { "lfoDelay", 0.5f }, { "vcoMod", 0.12f }, { "volume", 0.69f } }, {} },
        { "Slow Width",
          { { "saw", 0.0f }, { "pulse", 1.0f }, { "pulseWidth", 0.85f }, { "widthSource", 2.0f }, { "lfoRate", 0.25f }, { "sub", 0.35f }, { "cutoff", 700.0f }, { "envDepth", 0.25f }, { "attack", 0.3f }, { "sustain", 0.85f }, { "release", 0.45f }, { "volume", 0.75f } }, {} },
        { "Two Down",
          { { "range", 1.0f }, { "saw", 0.55f }, { "sub", 1.0f }, { "subWave", 0.0f }, { "cutoff", 220.0f }, { "resonance", 0.3f }, { "envDepth", 0.3f }, { "decay", 0.5f }, { "sustain", 0.4f }, { "volume", 0.89f } }, {} },
        { "Biscuit Tin",
          { { "range", 3.0f }, { "pulse", 0.9f }, { "saw", 0.0f }, { "sub", 0.0f }, { "pulseWidth", 0.9f }, { "widthSource", 0.0f }, { "cutoff", 600.0f }, { "resonance", 0.7f }, { "envDepth", 0.45f }, { "decay", 0.25f }, { "sustain", 0.0f }, { "release", 0.25f }, { "volume", 0.95f } }, {} },
        { "Whistling Kettle",
          { { "range", 1.0f }, { "saw", 0.08f }, { "sub", 0.0f }, { "cutoff", 260.0f }, { "resonance", 1.0f }, { "envDepth", 0.0f }, { "keyFollow", 1.0f }, { "lfoRate", 0.63f }, { "lfoDelay", 0.35f }, { "modDepth", 0.18f }, { "attack", 0.2f }, { "sustain", 1.0f }, { "release", 0.4f }, { "volume", 0.35f } }, {} },
        { "Clockwork",
          { { "range", 2.0f }, { "pulse", 0.6f }, { "saw", 0.6f }, { "cutoff", 1400.0f }, { "resonance", 0.3f }, { "envDepth", 0.2f }, { "decay", 0.2f }, { "sustain", 0.0f }, { "release", 0.15f }, { "ampSource", 1.0f }, { "volume", 0.87f } }, {} },
        { "Open Gate",
          { { "ampSource", 0.0f }, { "range", 0.0f }, { "pulse", 0.7f }, { "saw", 0.8f }, { "sub", 0.6f }, { "cutoff", 90.0f }, { "resonance", 0.6f }, { "envDepth", 0.6f }, { "attack", 0.35f }, { "decay", 0.55f }, { "sustain", 0.2f }, { "volume", 0.76f } }, {} },
        { "Siren On The Hill",
          { { "range", 2.0f }, { "lfoRate", 0.3f }, { "vcoMod", 0.9f }, { "pulse", 0.5f }, { "cutoff", 1200.0f }, { "resonance", 0.5f }, { "modDepth", 0.3f }, { "attack", 0.4f }, { "sustain", 1.0f }, { "release", 0.6f }, { "volume", 0.68f } }, {} },
    };
    return presets;
}
} // namespace omega::mc202
