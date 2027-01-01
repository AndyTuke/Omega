#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::dfam
{
// The manual's ten patch sheets. The drawings of the sheets were not machine-readable, so each patch
// is rebuilt from the notes printed beside it and from the manual's own descriptions of the technique
// (pages 33 to 37): which jack feeds which, and what the sequencer's knobs are doing. They are
// starting points in the spirit of the sheets, not copies of the original knob positions.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    // A semitone as a pitch knob voltage.
    static const auto st = [] (int semitones) { return (float) semitones / 12.0f; };

    static const std::vector<omega::FactoryPreset> presets
    {
        { "Music Box",
          { { "tempo", 5.0f }, { "vco1Freq", 262.0f }, { "vco2Freq", 523.0f }, { "vco1Level", 0.7f }, { "vco2Level", 0.4f },
            { "vcaDecay", 0.5f }, { "vcfDecay", 0.35f }, { "cutoff", 5000.0f }, { "vcfEgAmt", 0.2f }, { "resonance", 0.1f },
            { "fmAmt", 0.2f }, { "pitch1", st (0) }, { "pitch2", st (4) }, { "pitch3", st (7) }, { "pitch4", st (12) },
            { "pitch5", st (9) }, { "pitch6", st (7) }, { "pitch7", st (4) }, { "pitch8", st (2) }, { "volume", 0.18f } },
          {} },
        { "Quick Hats",
          { { "tempo", 8.0f }, { "vco1Level", 0.0f }, { "vco2Level", 0.0f }, { "noiseLevel", 1.0f }, { "vcfMode", 1.0f },
            { "cutoff", 5500.0f }, { "resonance", 0.5f }, { "vcfEgAmt", 0.4f }, { "vcfDecay", 0.06f }, { "vcaDecay", 0.1f },
            { "pitch1", -1.5f }, { "pitch2", -3.0f }, { "pitch3", 0.0f }, { "pitch4", -3.0f }, { "pitch5", -1.5f },
            { "pitch6", -3.0f }, { "pitch7", 1.5f }, { "pitch8", -3.0f },
            { "velocity1", 5.0f }, { "velocity2", 3.5f }, { "velocity3", 4.5f }, { "velocity4", 3.0f }, { "velocity5", 5.0f },
            { "velocity6", 3.5f }, { "velocity7", 5.0f }, { "velocity8", 4.0f }, { "volume", 0.42f } },
          { { "vcaDecay", "PITCH" } } },
        { "FM Toys",
          { { "tempo", 5.0f }, { "vco1Level", 0.6f }, { "vco2Level", 0.0f }, { "vco2Freq", 220.0f }, { "noiseVcfMod", 0.6f },
            { "cutoff", 800.0f }, { "resonance", 0.4f }, { "vcfEgAmt", 0.2f }, { "vcaDecay", 0.35f },
            { "pitch1", st (0) }, { "pitch2", st (3) }, { "pitch3", st (7) }, { "pitch4", st (5) },
            { "pitch5", st (0) }, { "pitch6", st (10) }, { "pitch7", st (7) }, { "pitch8", st (3) }, { "volume", 0.63f } },
          { { "vcfMod", "VCO 2" } } },
        { "Sequenced Bass",
          { { "tempo", 6.0f }, { "vco1Freq", 55.0f }, { "vco2Freq", 55.0f }, { "vco1Wave", 1.0f }, { "vco2Wave", 1.0f },
            { "vco1Level", 0.7f }, { "vco2Level", 0.6f }, { "vcaAttack", 1.0f }, { "cutoff", 400.0f }, { "resonance", 0.35f },
            { "vcfEgAmt", 0.5f }, { "vcfDecay", 0.2f }, { "vcaDecay", 0.35f },
            { "pitch1", st (0) }, { "pitch2", st (0) }, { "pitch3", st (3) }, { "pitch4", st (0) },
            { "pitch5", st (-5) }, { "pitch6", st (0) }, { "pitch7", st (2) }, { "pitch8", st (-3) }, { "volume", 0.17f } },
          {} },
        { "Kick Snare FM Osc 2",
          { { "tempo", 7.0f }, { "vco1Freq", 48.0f }, { "vco1EgAmt", 0.9f }, { "vcoDecay", 0.12f }, { "vco1Level", 0.9f },
            { "vco2Level", 0.0f }, { "noiseLevel", 0.0f }, { "seqPitchMod", 2.0f }, { "vcaDecay", 0.2f }, { "vcfEgAmt", 0.0f },
            { "cutoff", 3000.0f }, { "pitch1", -5.0f }, { "pitch2", -5.0f }, { "pitch3", 2.0f }, { "pitch4", -5.0f },
            { "pitch5", -5.0f }, { "pitch6", -5.0f }, { "pitch7", 3.0f }, { "pitch8", -5.0f },
            { "velocity1", 5.0f }, { "velocity2", 0.0f }, { "velocity3", 4.0f }, { "velocity4", 2.0f }, { "velocity5", 5.0f },
            { "velocity6", 0.0f }, { "velocity7", 4.0f }, { "velocity8", 2.5f }, { "volume", 0.40f } },
          { { "noiseLevel", "PITCH" } } },
        { "Filter As An Oscillator",
          { { "tempo", 5.0f }, { "vco1Level", 0.0f }, { "vco2Level", 0.3f }, { "noiseLevel", 0.1f }, { "seqPitchMod", 1.0f },
            { "cutoff", 300.0f }, { "resonance", 1.0f }, { "noiseVcfMod", 0.8f }, { "vcfEgAmt", 0.0f }, { "vcaDecay", 0.5f },
            { "pitch1", st (0) }, { "pitch2", st (7) }, { "pitch3", st (12) }, { "pitch4", st (5) },
            { "pitch5", st (-5) }, { "pitch6", st (3) }, { "pitch7", st (10) }, { "pitch8", st (7) }, { "volume", 0.38f } },
          { { "vcfMod", "PITCH" } } },
        { "Insane Toms",
          { { "tempo", 3.0f }, { "vco1Freq", 80.0f }, { "vco1EgAmt", 0.7f }, { "vcoDecay", 0.15f }, { "vco1Level", 0.9f },
            { "vco2Freq", 6.0f }, { "vco2Level", 0.0f }, { "vcaDecay", 0.3f }, { "cutoff", 2500.0f }, { "vcfEgAmt", 0.0f },
            { "pitch1", 0.0f }, { "pitch2", 2.0f }, { "pitch3", -1.0f }, { "pitch4", 1.0f },
            { "pitch5", -2.0f }, { "pitch6", 0.5f }, { "pitch7", 2.5f }, { "pitch8", -1.5f }, { "volume", 0.21f } },
          { { "trigger", "VCO 2" }, { "vcaDecay", "PITCH" } } },
        { "Swing Time", // by a cable into TEMPO, which only its own clock listens to; so does the next
          { { "hostSync", 0.0f }, { "tempo", 3.0f }, { "vco1Freq", 110.0f }, { "vco1EgAmt", 0.5f }, { "vcoDecay", 0.1f }, { "seqPitchMod", 1.0f },
            { "vcaDecay", 0.25f }, { "pitch1", 1.0f }, { "pitch2", 0.0f }, { "pitch3", 1.0f }, { "pitch4", -1.0f },
            { "pitch5", 1.5f }, { "pitch6", 0.0f }, { "pitch7", 0.5f }, { "pitch8", -1.5f }, { "volume", 0.47f } },
          { { "tempo", "PITCH" } } },
        { "Sequencer As An Oscillator",
          { { "hostSync", 0.0f }, { "tempo", 30.0f }, { "vco1Freq", 60.0f }, { "vco1Level", 0.8f }, { "vco2Level", 0.3f }, { "seqPitchMod", 1.0f },
            { "vcaDecay", 2.0f }, { "vcfDecay", 2.0f }, { "cutoff", 4000.0f }, { "vcfEgAmt", 0.0f },
            { "pitch1", 0.0f }, { "pitch2", 2.0f }, { "pitch3", -2.0f }, { "pitch4", 1.0f },
            { "pitch5", -1.0f }, { "pitch6", 3.0f }, { "pitch7", -3.0f }, { "pitch8", 0.5f }, { "volume", 0.23f } },
          { { "tempo", "VCO 1" } } },
        { "Talking Drum",
          { { "tempo", 4.0f }, { "vco1Freq", 70.0f }, { "vco1EgAmt", 0.6f }, { "vcoDecay", 0.12f }, { "vco2Freq", 140.0f },
            { "vco2Level", 0.0f }, { "noiseVcfMod", 0.7f }, { "resonance", 0.1f }, { "cutoff", 400.0f }, { "vcfEgAmt", 0.2f },
            { "vcaDecay", 0.4f }, { "pitch1", 0.0f }, { "pitch2", 1.0f }, { "pitch3", -1.0f }, { "pitch4", 0.5f },
            { "pitch5", 0.0f }, { "pitch6", 1.5f }, { "pitch7", -0.5f }, { "pitch8", 2.0f }, { "volume", 0.26f } },
          { { "vcfMod", "VCO 2" } } },
    };
    return presets;
}
} // namespace omega::dfam
