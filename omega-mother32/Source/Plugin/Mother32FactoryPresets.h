#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::mother32
{
// The manual's nine patch sheets. The sheets are drawings with no readable notes, so each patch is
// rebuilt from its name and the standard way of making that sound on this kind of synth: which
// oscillator wave, how the filter and envelope are set, and which cables the sheet implies. Treat
// them as starting points. Each plays the sequencer's built-in bass line unless a key is held.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Octave Bounce Back",
          { { "tempo", 120.0f }, { "frequency", -0.25f }, { "vcoModSource", 0.0f }, { "lfoWave", 1.0f }, { "lfoRate", 4.0f },
            { "vcoModAmount", 0.4f }, { "cutoff", 1200.0f }, { "resonance", 0.25f }, { "decay", 0.4f }, { "vcfModAmount", 0.4f }, { "volume", 0.42f } },
          {} },
        { "Noise Transient",
          { { "mix", 1.0f }, { "cutoff", 3500.0f }, { "resonance", 0.2f }, { "vcfModAmount", 0.8f }, { "attack", 0.001f },
            { "decay", 0.09f }, { "tempo", 100.0f }, { "volume", 0.56f } },
          {} },
        { "Metal Snare",
          { { "vcoWave", 1.0f }, { "mix", 0.55f }, { "frequency", 0.35f }, { "vcfMode", 1.0f }, { "cutoff", 2200.0f },
            { "resonance", 0.55f }, { "vcfModAmount", 0.6f }, { "decay", 0.16f }, { "tempo", 100.0f }, { "volume", 0.44f } },
          { { "vcoLinFm", "NOISE" } } },
        { "Sequencer Bass",
          { { "tempo", 112.0f }, { "cutoff", 380.0f }, { "resonance", 0.5f }, { "vcfModAmount", 0.55f }, { "decay", 0.22f },
            { "glide", 0.06f }, { "pulseWidth", 0.4f }, { "volume", 0.79f } },
          {} },
        { "Resonant High Pass Filter",
          { { "vcfMode", 1.0f }, { "cutoff", 1400.0f }, { "resonance", 0.8f }, { "vcfModSource", 0.0f }, { "vcfModAmount", 0.5f },
            { "lfoRate", 0.8f }, { "vcaMode", 1.0f }, { "tempo", 90.0f }, { "volume", 0.26f } },
          {} },
        { "8-Bit Percussion",
          { { "vcoWave", 1.0f }, { "vcoModSource", 1.0f }, { "vcoModAmount", 0.8f }, { "cutoff", 12000.0f }, { "resonance", 0.1f },
            { "decay", 0.1f }, { "tempo", 140.0f }, { "volume", 0.25f } },
          {} },
        { "'80s Toms",
          { { "mix", 0.0f }, { "frequency", -0.4f }, { "vcoModSource", 1.0f }, { "vcoModAmount", 0.45f }, { "cutoff", 260.0f },
            { "resonance", 0.85f }, { "vcfModAmount", 0.3f }, { "decay", 0.32f }, { "tempo", 96.0f }, { "volume", 0.67f } },
          {} },
        { "Short Brass",
          { { "attack", 0.07f }, { "decay", 0.45f }, { "cutoff", 650.0f }, { "resonance", 0.2f }, { "vcfModAmount", 0.6f },
            { "frequency", 0.0f }, { "tempo", 100.0f }, { "volume", 0.28f } },
          {} },
        { "Filter Kick",
          { { "mix", 0.0f }, { "frequency", -1.0f }, { "cutoff", 70.0f }, { "resonance", 0.9f }, { "vcfModAmount", 0.35f }, { "decay", 0.2f },
            { "attack", 0.001f }, { "tempo", 120.0f }, { "volume", 0.81f } },
          {} },
    };
    return presets;
}
} // namespace omega::mother32
