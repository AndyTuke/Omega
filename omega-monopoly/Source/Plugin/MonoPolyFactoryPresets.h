#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::monopoly
{
// Our own sounds, each built on what this synth is known for: four oscillators on one key, four different ones taking turns
// in an arpeggio, and slaves synched to or bent by a master. The arpeggios wait for a key. Unlisted controls are at their
// first settings; Chord Memory starts from a minor seventh.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Four Strong",
          { { "detune", 0.28f }, { "octave4", 0.0f }, { "cutoff", 900.0f }, { "envAmount", 0.4f }, { "filterDecay", 0.9f }, { "ampSustain", 0.9f }, { "volume", 0.36f } }, {} },
        { "Sub Floor",
          { { "octave1", 0.0f }, { "octave2", 0.0f }, { "wave1", 3.0f }, { "wave3", 0.0f }, { "level3", 0.9f }, { "level4", 0.0f }, { "detune", 0.12f }, { "cutoff", 180.0f },
            { "resonance", 0.3f }, { "envAmount", 0.42f }, { "filterDecay", 0.28f }, { "filterSustain", 0.1f }, { "ampDecay", 0.7f }, { "ampSustain", 0.7f }, { "ampRelease", 0.1f }, { "volume", 0.44f } }, {} },
        { "Round Robin",
          { { "keyAssign", 3.0f }, { "arpMode", 1.0f }, { "arpRange", 1.0f }, { "wave1", 1.0f }, { "wave2", 3.0f }, { "pulseWidth", 0.5f }, { "wave3", 0.0f }, { "level3", 1.0f }, { "wave4", 3.0f },
            { "octave4", 2.0f }, { "octave2", 0.0f }, { "cutoff", 1500.0f }, { "resonance", 0.4f }, { "envAmount", 0.35f }, { "filterDecay", 0.25f }, { "filterSustain", 0.1f }, { "ampDecay", 0.4f },
            { "ampSustain", 0.4f }, { "ampRelease", 0.2f }, { "mg2Rate", 7.0f }, { "volume", 0.59f } }, {} },
        { "Four Hands",
          { { "keyAssign", 3.0f }, { "detune", 0.0f }, { "wave1", 2.0f }, { "wave2", 2.0f }, { "wave3", 2.0f }, { "wave4", 2.0f }, { "mg2Rate", 0.6f }, { "pwmAmount", 0.6f }, { "cutoff", 1700.0f },
            { "envAmount", 0.2f }, { "ampAttack", 0.08f }, { "ampSustain", 1.0f }, { "ampRelease", 0.8f }, { "volume", 0.27f } }, {} },
        { "Minor Machine",
          { { "keyAssign", 0.0f }, { "detune", 0.05f }, { "cutoff", 700.0f }, { "resonance", 0.35f }, { "envAmount", 0.45f }, { "filterDecay", 0.3f }, { "filterSustain", 0.1f }, { "ampDecay", 0.5f },
            { "ampSustain", 0.3f }, { "ampRelease", 0.3f }, { "volume", 0.69f } }, {} },
        { "Tearing Sync",
          { { "effects", 1.0f }, { "modMode", 2.0f }, { "freqMod", 0.72f }, { "freqModSource", 1.0f }, { "tune2", 5.0f }, { "tune3", 7.0f }, { "tune4", 10.0f }, { "level1", 0.3f }, { "cutoff", 4500.0f },
            { "envAmount", 0.15f }, { "filterDecay", 1.6f }, { "filterSustain", 0.15f }, { "ampSustain", 0.9f }, { "portamento", 0.15f }, { "volume", 0.33f } }, {} },
        { "Struck Metal",
          { { "effects", 1.0f }, { "modMode", 0.0f }, { "crossMod", 0.75f }, { "freqMod", 0.0f }, { "wave1", 0.0f }, { "wave2", 0.0f }, { "wave3", 0.0f }, { "wave4", 0.0f }, { "tune2", 4.3f }, { "tune3", -3.7f },
            { "octave4", 3.0f }, { "level1", 0.0f }, { "cutoff", 5000.0f }, { "ampDecay", 2.2f }, { "ampSustain", 0.0f }, { "ampRelease", 1.8f }, { "volume", 0.62f } }, {} },
        { "Paired Growl",
          { { "effects", 1.0f }, { "modMode", 1.0f }, { "modPairs", 0.0f }, { "keyAssign", 2.0f }, { "crossMod", 0.4f }, { "freqMod", 0.35f }, { "freqModSource", 0.0f }, { "mg1Rate", 0.4f }, { "octave1", 0.0f },
            { "octave3", 0.0f }, { "cutoff", 1200.0f }, { "resonance", 0.3f }, { "ampSustain", 1.0f }, { "volume", 0.37f } }, {} },
        { "Glass Brass",
          { { "detune", 0.2f }, { "octave3", 2.0f }, { "level3", 0.5f }, { "cutoff", 380.0f }, { "resonance", 0.12f }, { "envAmount", 0.5f }, { "filterAttack", 0.09f }, { "filterDecay", 0.9f }, { "filterSustain", 0.5f },
            { "ampAttack", 0.03f }, { "ampSustain", 0.95f }, { "ampRelease", 0.3f }, { "volume", 0.35f } }, {} },
        { "Octave Ladder",
          { { "arpMode", 1.0f }, { "arpRange", 2.0f }, { "arpOrder", 0.0f }, { "detune", 0.18f }, { "cutoff", 600.0f }, { "resonance", 0.5f }, { "envAmount", 0.42f }, { "filterDecay", 0.18f }, { "filterSustain", 0.05f },
            { "ampDecay", 0.3f }, { "ampSustain", 0.4f }, { "ampRelease", 0.12f }, { "mg2Rate", 8.0f }, { "volume", 0.53f } }, {} },
        { "Upside Down",
          { { "envAmount", -0.45f }, { "cutoff", 5000.0f }, { "filterDecay", 0.7f }, { "filterSustain", 0.0f }, { "resonance", 0.4f }, { "detune", 0.25f }, { "wave2", 2.0f }, { "wave4", 2.0f }, { "ampSustain", 0.9f }, { "volume", 0.38f } }, {} },
        { "Far Wind",
          { { "level1", 0.0f }, { "level2", 0.0f }, { "level3", 0.0f }, { "level4", 0.0f }, { "noiseLevel", 1.0f }, { "cutoff", 800.0f }, { "resonance", 0.75f }, { "envAmount", 0.0f }, { "mg1To", 0.0f }, { "mg1Rate", 0.15f },
            { "modWheel", 0.8f }, { "mg1Amount", 0.7f }, { "ampAttack", 0.6f }, { "ampSustain", 1.0f }, { "ampRelease", 2.5f }, { "volume", 0.94f } }, {} },
    };
    return presets;
}
} // namespace omega::monopoly
