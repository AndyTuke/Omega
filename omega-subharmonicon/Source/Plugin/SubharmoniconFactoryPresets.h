#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::subharmonicon
{
// The manual's ten patch sheets. The drawings of the sheets were not machine-readable, so each
// patch is rebuilt from the notes printed beside it and the manual's own descriptions: which
// oscillators are tuned to what, which rhythm generators drive which sequencer, how long the filter
// sweeps. The sheets say their sequencer pitches are "suggestions"; so are these.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    // A semitone as a step knob position, for the default +/-2 octave range of the sequencers.
    static const auto st = [] (int semitones) { return (float) semitones / 24.0f; };
    // The rhythm knobs divide by 17 minus their value (clockwise is /1): give the division.
    static const auto div = [] (int n) { return (float) (17 - n); };

    static const std::vector<omega::FactoryPreset> presets
    {
        { "Aquatic Chords",
          { { "tempo", 2.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "vco1Sub1", 2.0f }, { "vco1Sub2", 3.0f },
            { "vco2Sub1", 4.0f }, { "vco2Sub2", 5.0f }, { "cutoff", 1800.0f }, { "resonance", 0.3f }, { "vcfEgAmt", 0.5f },
            { "vcfAttack", 0.15f }, { "vcfDecay", 1.2f }, { "vcaAttack", 0.02f }, { "vcaDecay", 1.8f },
            { "rhythm1", div (4) }, { "rhythm2", div (6) }, { "rhythm3", div (3) }, { "rhythm4", div (8) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (3) }, { "seq1Step3", st (7) }, { "seq1Step4", st (5) },
            { "seq2Step1", st (0) }, { "seq2Step2", st (-5) }, { "seq2Step3", st (2) }, { "seq2Step4", st (-3) }, { "volume", 0.63f } },
          {} },
        { "Mellow Harmonies",
          { { "tempo", 1.5f }, { "wave1", 2.0f }, { "wave2", 2.0f }, { "quantize", 4.0f }, { "cutoff", 900.0f },
            { "resonance", 0.15f }, { "vcfEgAmt", 0.3f }, { "vcfAttack", 0.4f }, { "vcfDecay", 2.0f }, { "vcaAttack", 0.1f },
            { "vcaDecay", 2.5f }, { "vco1Sub1", 2.0f }, { "vco1Sub2", 4.0f }, { "vco2Sub1", 3.0f }, { "vco2Sub2", 6.0f },
            { "rhythm1", div (3) }, { "rhythm2", div (5) }, { "rhythm3", div (4) }, { "rhythm4", div (7) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (4) }, { "seq1Step3", st (7) }, { "seq1Step4", st (9) },
            { "seq2Step1", st (0) }, { "seq2Step2", st (2) }, { "seq2Step3", st (5) }, { "seq2Step4", st (4) }, { "volume", 0.41f } },
          {} },
        { "Slip & Fall",
          { { "tempo", 3.0f }, { "quantize", 0.0f }, { "seq1Sub1", 1.0f }, { "seq2Sub2", 1.0f }, { "wave1", 2.0f },
            { "cutoff", 2500.0f }, { "vcfEgAmt", 0.4f }, { "vcfDecay", 0.5f }, { "vcaDecay", 0.7f }, { "vco1Sub1", 4.0f },
            { "vco2Sub2", 6.0f }, { "vco1Sub1Level", 0.7f }, { "vco2Sub2Level", 0.6f },
            { "rhythm1", div (2) }, { "rhythm2", div (3) }, { "rhythm3", div (5) }, { "rhythm4", div (4) },
            { "seq1Step1", 0.0f }, { "seq1Step2", -0.3f }, { "seq1Step3", -0.6f }, { "seq1Step4", -0.9f },
            { "seq2Step1", 0.0f }, { "seq2Step2", 0.25f }, { "seq2Step3", -0.4f }, { "seq2Step4", 0.6f }, { "volume", 0.52f } },
          {} },
        { "Point Zero",
          { { "tempo", 0.8f }, { "quantize", 3.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "vco1Sub1", 2.0f },
            { "vco1Sub2", 3.0f }, { "vco2Sub1", 2.0f }, { "vco2Sub2", 3.0f }, { "vcfAttack", 3.0f }, { "vcfDecay", 4.0f },
            { "vcaAttack", 1.5f }, { "vcaDecay", 5.0f }, { "cutoff", 400.0f }, { "vcfEgAmt", 0.8f }, { "resonance", 0.35f },
            { "rhythm1", div (6) }, { "rhythm2", div (9) }, { "rhythm3", div (5) }, { "rhythm4", div (7) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (7) }, { "seq1Step3", st (0) }, { "seq1Step4", st (5) },
            { "seq2Step1", st (-12) }, { "seq2Step2", st (-5) }, { "seq2Step3", st (-12) }, { "seq2Step4", st (-7) }, { "volume", 0.77f } },
          {} },
        { "Three Hands On The Wheel",
          { { "tempo", 4.0f }, { "xorLogic", 1.0f }, { "rhythm1Seq2", 1.0f }, { "rhythm2Seq2", 1.0f }, { "rhythm3Seq1", 1.0f },
            { "rhythm4Seq1", 1.0f }, { "wave1", 0.0f }, { "wave2", 2.0f }, { "cutoff", 1500.0f }, { "vcfEgAmt", 0.45f },
            { "vcfDecay", 0.3f }, { "vcaDecay", 0.4f }, { "resonance", 0.4f },
            { "rhythm1", div (3) }, { "rhythm2", div (4) }, { "rhythm3", div (5) }, { "rhythm4", div (2) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (5) }, { "seq1Step3", st (7) }, { "seq1Step4", st (12) },
            { "seq2Step1", st (0) }, { "seq2Step2", st (3) }, { "seq2Step3", st (7) }, { "seq2Step4", st (10) }, { "volume", 0.58f } },
          {} },
        { "Bateria",
          { { "tempo", 3.0f }, { "wave1", 0.0f }, { "vco1Level", 0.3f }, { "vco1Sub1Level", 0.0f }, { "vco1Sub2Level", 0.0f },
            { "vco2Level", 0.0f }, { "vco2Sub1Level", 0.0f }, { "vco2Sub2Level", 0.0f }, { "cutoff", 60.0f },
            { "resonance", 0.85f }, { "vcfEgAmt", 0.7f }, { "vcfAttack", 0.001f }, { "vcfDecay", 0.18f }, { "vcaAttack", 0.001f },
            { "vcaDecay", 0.35f }, { "rhythm1", div (4) }, { "rhythm2", div (8) }, { "rhythm3", div (6) }, { "rhythm4", div (3) },
            { "rhythm1Seq1", 1.0f }, { "rhythm2Seq1", 1.0f }, { "rhythm3Seq1", 0.0f }, { "rhythm4Seq1", 0.0f }, { "volume", 0.78f } },
          {} },
        { "Spiral Ways",
          { { "tempo", 1.0f }, { "wave1", 1.0f }, { "wave2", 1.0f }, { "vco1Sub1", 3.0f }, { "vco1Sub2", 4.0f },
            { "vco2Sub1", 2.0f }, { "vco2Sub2", 5.0f }, { "vcfAttack", 4.0f }, { "vcfDecay", 3.0f }, { "vcaAttack", 0.8f },
            { "vcaDecay", 3.0f }, { "cutoff", 500.0f }, { "vcfEgAmt", 0.7f }, { "resonance", 0.3f },
            { "rhythm1", div (4) }, { "rhythm2", div (3) }, { "rhythm3", div (5) }, { "rhythm4", div (2) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (2) }, { "seq1Step3", st (4) }, { "seq1Step4", st (7) },
            { "seq2Step1", st (0) }, { "seq2Step2", st (-3) }, { "seq2Step3", st (-5) }, { "seq2Step4", st (2) }, { "volume", 0.63f } },
          {} },
        { "Star-Gate",
          { { "tempo", 6.0f }, { "vco1Freq", 1760.0f }, { "vco2Freq", 2093.0f }, { "wave1", 2.0f }, { "wave2", 2.0f },
            { "rhythm2Seq2", 1.0f }, { "rhythm3Seq2", 1.0f }, { "rhythm4Seq2", 1.0f }, { "cutoff", 5000.0f }, { "resonance", 0.45f },
            { "vcfEgAmt", 0.3f }, { "vcfDecay", 0.3f }, { "vcaDecay", 0.25f }, { "vco1Sub1", 2.0f }, { "vco1Sub2", 4.0f },
            { "vco2Sub1", 3.0f }, { "vco2Sub2", 5.0f },
            { "rhythm1", div (3) }, { "rhythm2", div (5) }, { "rhythm3", div (7) }, { "rhythm4", div (4) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (4) }, { "seq1Step3", st (9) }, { "seq1Step4", st (7) },
            { "seq2Step1", st (2) }, { "seq2Step2", st (7) }, { "seq2Step3", st (11) }, { "seq2Step4", st (5) }, { "volume", 0.55f } },
          {} },
        { "Poly Rock",
          { { "tempo", 5.0f }, { "wave1", 0.0f }, { "wave2", 0.0f }, { "vco1Sub1", 2.0f }, { "vco1Sub2", 3.0f },
            { "vco2Sub1", 4.0f }, { "vco2Sub2", 6.0f }, { "cutoff", 2200.0f }, { "resonance", 0.3f }, { "vcfEgAmt", 0.4f },
            { "vcfDecay", 0.25f }, { "vcaDecay", 0.35f },
            { "rhythm1", div (2) }, { "rhythm2", div (4) }, { "rhythm3", div (3) }, { "rhythm4", div (6) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (0) }, { "seq1Step3", st (5) }, { "seq1Step4", st (7) },
            { "seq2Step1", st (-12) }, { "seq2Step2", st (-12) }, { "seq2Step3", st (-7) }, { "seq2Step4", st (-5) }, { "volume", 0.52f } },
          { { "vca", "CLOCK" } } },
        { "Cloud Path",
          { { "tempo", 1.2f }, { "wave1", 1.0f }, { "wave2", 2.0f }, { "vcaAttack", 0.6f }, { "vcaDecay", 6.0f },
            { "vcfAttack", 1.2f }, { "vcfDecay", 5.0f }, { "cutoff", 700.0f }, { "vcfEgAmt", 0.5f }, { "resonance", 0.25f },
            { "vco1Sub1", 2.0f }, { "vco1Sub2", 3.0f }, { "vco2Sub1", 2.0f }, { "vco2Sub2", 4.0f },
            { "rhythm3Seq1", 1.0f }, { "rhythm3Seq2", 0.0f },
            { "rhythm1", div (6) }, { "rhythm2", div (8) }, { "rhythm3", div (3) }, { "rhythm4", div (5) },
            { "seq1Step1", st (0) }, { "seq1Step2", st (7) }, { "seq1Step3", st (4) }, { "seq1Step4", st (9) },
            { "seq2Step1", st (-12) }, { "seq2Step2", st (-8) }, { "seq2Step3", st (-5) }, { "seq2Step4", st (-3) }, { "volume", 0.55f } },
          {} },
    };
    return presets;
}
} // namespace omega::subharmonicon
