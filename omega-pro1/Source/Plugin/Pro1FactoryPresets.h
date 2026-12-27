#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::pro1
{
// Our own sounds, each built on what this synth is known for: hard sync swept by the filter's envelope, oscillator B used
// to modulate, and a filter that whistles. None turns the sequencer on, so none starts playing by itself; the arpeggios
// wait for a key. Unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Fat Bass",
          { { "oscAOctave", 1.0f }, { "oscBOctave", 1.0f }, { "oscBPulse", 1.0f }, { "oscBSaw", 0.0f }, { "oscBLevel", 0.7f }, { "cutoff", 260.0f },
            { "resonance", 0.25f }, { "envAmount", 0.45f }, { "filterDecay", 0.35f }, { "filterSustain", 0.15f }, { "ampDecay", 0.9f },
            { "ampSustain", 0.7f }, { "ampRelease", 0.12f }, { "volume", 0.53f } }, {} },
        { "Sync Lead",
          { { "oscSync", 1.0f }, { "oscAFrequency", 5.0f }, { "oscAOctave", 3.0f }, { "filEnvAmount", 0.45f }, { "envRoute", 0.0f }, { "lfoAmount", 0.12f },
            { "oscAFrequencyMod", 0.0f }, { "cutoff", 5000.0f }, { "envAmount", 0.2f }, { "filterAttack", 0.02f }, { "filterDecay", 1.4f },
            { "filterSustain", 0.2f }, { "ampSustain", 0.9f }, { "glide", 0.15f }, { "volume", 0.44f } }, {} },
        { "Rubber Bass",
          { { "oscAOctave", 1.0f }, { "oscASaw", 0.0f }, { "oscAPulse", 1.0f }, { "oscAWidth", 0.3f }, { "cutoff", 140.0f }, { "resonance", 0.6f },
            { "envAmount", 0.5f }, { "filterDecay", 0.18f }, { "filterSustain", 0.0f }, { "filterRelease", 0.15f }, { "ampDecay", 0.5f },
            { "ampSustain", 0.35f }, { "ampRelease", 0.1f }, { "retrigger", 1.0f }, { "volume", 0.63f } }, {} },
        { "Soft Brass",
          { { "oscBLevel", 0.75f }, { "cutoff", 420.0f }, { "resonance", 0.1f }, { "envAmount", 0.45f }, { "filterAttack", 0.09f }, { "filterDecay", 0.8f },
            { "filterSustain", 0.55f }, { "ampAttack", 0.04f }, { "ampSustain", 0.9f }, { "ampRelease", 0.25f }, { "volume", 0.37f } }, {} },
        { "Two-Hand Fifths",
          { { "poly", 1.0f }, { "oscBLevel", 0.8f }, { "oscAPulse", 1.0f }, { "oscASaw", 0.0f }, { "oscBPulse", 1.0f }, { "oscBSaw", 0.0f }, { "oscAWidth", 0.35f },
            { "oscBWidth", 0.4f }, { "cutoff", 1800.0f }, { "envAmount", 0.3f }, { "filterDecay", 0.7f }, { "volume", 0.32f } }, {} },
        { "Slow Width",
          { { "oscASaw", 0.0f }, { "oscAPulse", 1.0f }, { "lfoRate", 0.7f }, { "lfoAmount", 0.6f }, { "lfoRoute", 0.0f }, { "oscAWidthMod", 0.0f },
            { "oscAFrequencyMod", 1.0f }, { "oscBFrequencyMod", 1.0f }, { "oscBLevel", 0.6f }, { "cutoff", 2400.0f }, { "ampAttack", 0.12f },
            { "ampRelease", 0.6f }, { "ampSustain", 1.0f }, { "volume", 0.35f } }, {} },
        { "Clang",
          { { "oscBAmount", 0.55f }, { "oscBRoute", 0.0f }, { "oscAFrequencyMod", 0.0f }, { "oscBFrequencyMod", 1.0f }, { "oscBFrequency", 4.4f }, { "oscBOctave", 3.0f },
            { "oscBTriangle", 1.0f }, { "oscBSaw", 0.0f }, { "cutoff", 6000.0f }, { "envAmount", 0.3f }, { "filterDecay", 0.9f }, { "ampDecay", 1.6f },
            { "ampSustain", 0.0f }, { "ampRelease", 1.2f }, { "volume", 0.80f } }, {} },
        { "Whistler",
          { { "oscALevel", 0.0f }, { "noiseLevel", 0.06f }, { "cutoff", 520.0f }, { "resonance", 1.0f }, { "keyboardAmount", 1.0f }, { "envAmount", 0.0f },
            { "lfoAmount", 0.07f }, { "lfoRoute", 0.0f }, { "filterMod", 0.0f }, { "lfoRate", 5.5f }, { "glide", 0.35f }, { "ampAttack", 0.05f },
            { "ampSustain", 1.0f }, { "volume", 0.39f } }, {} },
        { "Up The Stairs",
          { { "arpeggio", 2.0f }, { "oscBLevel", 0.7f }, { "oscBOctave", 1.0f }, { "cutoff", 700.0f }, { "resonance", 0.45f }, { "envAmount", 0.45f },
            { "filterDecay", 0.2f }, { "filterSustain", 0.1f }, { "ampDecay", 0.35f }, { "ampSustain", 0.4f }, { "ampRelease", 0.12f }, { "volume", 0.64f } }, {} },
        { "Repeater",
          { { "repeat", 1.0f }, { "lfoRate", 7.0f }, { "oscAPulse", 1.0f }, { "oscASaw", 0.0f }, { "oscAWidth", 0.2f }, { "cutoff", 1100.0f }, { "resonance", 0.5f },
            { "envAmount", 0.4f }, { "filterDecay", 0.1f }, { "filterSustain", 0.0f }, { "ampDecay", 0.12f }, { "ampSustain", 0.0f }, { "volume", 0.85f } }, {} },
        { "Wind",
          { { "oscALevel", 0.0f }, { "noiseLevel", 1.0f }, { "cutoff", 850.0f }, { "resonance", 0.6f }, { "envAmount", 0.0f }, { "lfoAmount", 0.35f },
            { "lfoRoute", 0.0f }, { "filterMod", 0.0f }, { "lfoRate", 0.17f }, { "ampAttack", 0.5f }, { "ampSustain", 1.0f }, { "ampRelease", 2.5f }, { "volume", 1.00f } }, {} },
        { "Zap",
          { { "filEnvAmount", 1.0f }, { "envRoute", 0.0f }, { "oscAFrequencyMod", 0.0f }, { "oscAOctave", 1.0f }, { "cutoff", 900.0f }, { "resonance", 0.35f },
            { "envAmount", 0.8f }, { "filterDecay", 0.25f }, { "filterSustain", 0.0f }, { "ampDecay", 0.7f }, { "ampSustain", 0.0f }, { "volume", 0.99f } }, {} },
    };
    return presets;
}
} // namespace omega::pro1
