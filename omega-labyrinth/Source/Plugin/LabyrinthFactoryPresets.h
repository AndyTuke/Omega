#pragma once

#include <array>
#include <vector>

namespace omega::labyrinth
{
// The twelve example patches from the original's manual (pages 48 to 53), as factory presets.
// Knob positions are read off the manual's drawings as a fraction of the knob's travel (0 fully
// anticlockwise, 0.5 straight up, 1 fully clockwise), so they are close, not exact. Anything a
// preset does not name stays as Init has it.
struct FactoryPreset
{
    struct Knob { const char* id; float travel; };
    struct Cable { const char* input; const char* output; }; // input id, output jack label

    const char* name;
    int scale;                              // index into the quantiser's scale list
    int order;                              // 0 parallel, 1 VCW > VCF, 2 VCF > VCW
    std::array<const char*, 2> bits;        // "1" = bit on, step 1 first; a drawing with no bits
                                            // lit and no CORRUPT keeps the factory pattern instead
    std::array<int, 2> lengths;
    bool chained;
    std::vector<Knob> knobs;
    std::vector<Cable> cables;
};

inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets {
    { "A Simple Start", 12, 0, { "00111010", "01111010" }, { 8, 8 }, false,
      { { "vcoFreq", 0.480f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.500f }, { "modVcoEg1Amt", 0.500f }, { "modVcoSeq2Amt", 0.0f }, { "vcoLvl", 1.0f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 0.500f }, { "modVcoLvl", 0.0f }, { "vcwFold", 0.290f }, { "vcwEg1Amt", 0.500f }, { "vcwSeq1Amt", 1.0f }, { "vcfCutoff", 1.0f }, { "vcfEg1Amt", 0.500f }, { "vcfSeq2Amt", 0.0f }, { "tempo", 0.650f }, { "corrupt1", 0.0f }, { "corrupt2", 0.0f }, { "vcwBias", 0.0f }, { "blend", 0.500f }, { "volume", 0.780f }, { "resonance", 0.0f }, { "filterMode", 0.0f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 1.0f }, { "seq2CvRange", 0.0f }, { "egTrigMix", 0.500f }, { "eg1Decay", 0.170f }, { "eg2Decay", 0.170f } },
      {  } },
    { "Lost In The Labyrinth", 11, 1, { "10110101", "00000010" }, { 8, 8 }, false,
      { { "vcoFreq", 0.510f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.290f }, { "modVcoEg1Amt", 0.500f }, { "modVcoSeq2Amt", 0.0f }, { "vcoLvl", 0.780f }, { "noiseLvl", 0.330f }, { "ringModLvl", 0.0f }, { "noiseTone", 0.130f }, { "modVcoLvl", 0.320f }, { "vcwFold", 0.130f }, { "vcwEg1Amt", 0.420f }, { "vcwSeq1Amt", 0.0f }, { "vcfCutoff", 0.390f }, { "vcfEg1Amt", 0.500f }, { "vcfSeq2Amt", 1.0f }, { "tempo", 0.650f }, { "corrupt1", 0.320f }, { "corrupt2", 0.330f }, { "vcwBias", 0.680f }, { "blend", 1.0f }, { "volume", 0.780f }, { "resonance", 0.750f }, { "filterMode", 0.930f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 0.630f }, { "seq2CvRange", 0.610f }, { "egTrigMix", 0.630f }, { "eg1Decay", 0.360f }, { "eg2Decay", 0.500f } },
      { { "bitFlip2", "SEQ1 TRIG" } } },
    { "Dry Brushes", 12, 0, { "01011011", "01000101" }, { 8, 8 }, false,
      { { "vcoFreq", 0.500f }, { "vcoEg1Amt", 0.430f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.610f }, { "modVcoEg1Amt", 0.410f }, { "modVcoSeq2Amt", 0.500f }, { "vcoLvl", 1.0f }, { "noiseLvl", 0.770f }, { "ringModLvl", 0.0f }, { "noiseTone", 1.0f }, { "modVcoLvl", 1.0f }, { "vcwFold", 0.430f }, { "vcwEg1Amt", 0.390f }, { "vcwSeq1Amt", 0.0f }, { "vcfCutoff", 0.0f }, { "vcfEg1Amt", 1.0f }, { "vcfSeq2Amt", 0.590f }, { "tempo", 0.750f }, { "corrupt1", 1.0f }, { "corrupt2", 1.0f }, { "vcwBias", 0.500f }, { "blend", 0.500f }, { "volume", 0.640f }, { "resonance", 0.0f }, { "filterMode", 0.0f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 0.380f }, { "seq2CvRange", 0.770f }, { "egTrigMix", 0.390f }, { "eg1Decay", 0.330f }, { "eg2Decay", 0.170f } },
      { { "vcwIn", "M VCO" }, { "blend", "EG1" } } },
    { "Celestial Conversations", 14, 1, { "00000000", "00000000" }, { 8, 8 }, false,
      { { "vcoFreq", 0.740f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.500f }, { "modVcoEg1Amt", 0.500f }, { "modVcoSeq2Amt", 0.400f }, { "vcoLvl", 0.870f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.630f }, { "noiseTone", 0.0f }, { "modVcoLvl", 0.550f }, { "vcwFold", 0.500f }, { "vcwEg1Amt", 0.630f }, { "vcwSeq1Amt", 0.630f }, { "vcfCutoff", 0.180f }, { "vcfEg1Amt", 1.0f }, { "vcfSeq2Amt", 1.0f }, { "tempo", 0.420f }, { "corrupt1", 1.0f }, { "corrupt2", 1.0f }, { "vcwBias", 0.180f }, { "blend", 0.150f }, { "volume", 0.0f }, { "resonance", 0.590f }, { "filterMode", 0.500f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 1.0f }, { "seq2CvRange", 0.500f }, { "egTrigMix", 0.790f }, { "eg1Decay", 0.300f }, { "eg2Decay", 0.630f } },
      { { "blend", "EG2" }, { "uMix1", "M VCO" }, { "vcwVcaCv", "U MIX 1+2" }, { "bitFlip1", "EG1" } } },
    { "Spiral Enigma", 0, 1, { "10110100", "01101000" }, { 8, 8 }, false,
      { { "vcoFreq", 0.740f }, { "vcoEg1Amt", 1.0f }, { "vcoSeq1Amt", 0.360f }, { "modVcoFmAmt", 1.0f }, { "modVcoFreq", 0.670f }, { "modVcoEg1Amt", 1.0f }, { "modVcoSeq2Amt", 0.0f }, { "vcoLvl", 0.870f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 0.0f }, { "modVcoLvl", 1.0f }, { "vcwFold", 0.390f }, { "vcwEg1Amt", 0.630f }, { "vcwSeq1Amt", 0.330f }, { "vcfCutoff", 0.270f }, { "vcfEg1Amt", 1.0f }, { "vcfSeq2Amt", 1.0f }, { "tempo", 0.0f }, { "corrupt1", 1.0f }, { "corrupt2", 0.500f }, { "vcwBias", 0.230f }, { "blend", 0.500f }, { "volume", 0.690f }, { "resonance", 1.0f }, { "filterMode", 0.500f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 1.0f }, { "seq2CvRange", 0.500f }, { "egTrigMix", 0.590f }, { "eg1Decay", 0.630f }, { "eg2Decay", 1.0f } },
      { { "vco1VOct", "EG1" }, { "modVco1VOct", "M VCO" }, { "vcwIn", "MIXER" } } },
    { "Swirling Magenta", 8, 2, { "11010000", "10011000" }, { 8, 8 }, false,
      { { "vcoFreq", 0.500f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.100f }, { "modVcoEg1Amt", 0.570f }, { "modVcoSeq2Amt", 0.760f }, { "vcoLvl", 1.0f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 0.0f }, { "modVcoLvl", 1.0f }, { "vcwFold", 0.390f }, { "vcwEg1Amt", 0.500f }, { "vcwSeq1Amt", 0.330f }, { "vcfCutoff", 0.090f }, { "vcfEg1Amt", 0.630f }, { "vcfSeq2Amt", 0.0f }, { "tempo", 0.670f }, { "corrupt1", 0.500f }, { "corrupt2", 0.620f }, { "vcwBias", 0.0f }, { "blend", 0.500f }, { "volume", 1.0f }, { "resonance", 0.380f }, { "filterMode", 0.590f }, { "uMix1Lvl", 0.500f }, { "seq1CvRange", 0.330f }, { "seq2CvRange", 0.0f }, { "egTrigMix", 0.500f }, { "eg1Decay", 0.630f }, { "eg2Decay", 0.630f } },
      { { "uMix2", "M VCO" }, { "vcwIn", "U MIX 1+2" }, { "uMix1", "MIXER" }, { "trigger", "EG2" }, { "bitFlip1", "SEQ2 TRIG" } } },
    { "New Frontiers", 3, 1, { "01100101", "10000100" }, { 8, 8 }, false,
      { { "vcoFreq", 0.610f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 0.0f }, { "modVcoFmAmt", 0.080f }, { "modVcoFreq", 0.100f }, { "modVcoEg1Amt", 0.500f }, { "modVcoSeq2Amt", 0.330f }, { "vcoLvl", 1.0f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 1.0f }, { "modVcoLvl", 1.0f }, { "vcwFold", 0.300f }, { "vcwEg1Amt", 0.170f }, { "vcwSeq1Amt", 0.330f }, { "vcfCutoff", 0.0f }, { "vcfEg1Amt", 1.0f }, { "vcfSeq2Amt", 0.630f }, { "tempo", 0.740f }, { "corrupt1", 0.330f }, { "corrupt2", 1.0f }, { "vcwBias", 0.570f }, { "blend", 0.500f }, { "volume", 0.690f }, { "resonance", 0.0f }, { "filterMode", 0.380f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 0.840f }, { "seq2CvRange", 0.770f }, { "egTrigMix", 0.520f }, { "eg1Decay", 0.330f }, { "eg2Decay", 0.330f } },
      { { "fold", "M VCO" }, { "vcwIn", "MIXER" }, { "bitFlip1", "SEQ2 TRIG" } } },
    { "Syndrums", 2, 2, { "11010000", "01100101" }, { 8, 8 }, false,
      { { "vcoFreq", 0.500f }, { "vcoEg1Amt", 0.0f }, { "vcoSeq1Amt", 0.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.740f }, { "modVcoEg1Amt", 0.630f }, { "modVcoSeq2Amt", 0.0f }, { "vcoLvl", 1.0f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 1.0f }, { "modVcoLvl", 1.0f }, { "vcwFold", 0.090f }, { "vcwEg1Amt", 0.630f }, { "vcwSeq1Amt", 0.0f }, { "vcfCutoff", 0.0f }, { "vcfEg1Amt", 0.770f }, { "vcfSeq2Amt", 1.0f }, { "tempo", 0.740f }, { "corrupt1", 0.330f }, { "corrupt2", 1.0f }, { "vcwBias", 0.0f }, { "blend", 0.580f }, { "volume", 1.0f }, { "resonance", 1.0f }, { "filterMode", 0.380f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 0.0f }, { "seq2CvRange", 0.320f }, { "egTrigMix", 0.590f }, { "eg1Decay", 0.630f }, { "eg2Decay", 0.320f } },
      { { "vcwIn", "M VCO" }, { "fold", "CLOCK" } } },
    { "Telemechanical Birds", 2, 1, { "00000000", "00000000" }, { 8, 8 }, false,
      { { "vcoFreq", 0.860f }, { "vcoEg1Amt", 0.350f }, { "vcoSeq1Amt", 0.190f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.500f }, { "modVcoEg1Amt", 0.590f }, { "modVcoSeq2Amt", 1.0f }, { "vcoLvl", 0.500f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.170f }, { "noiseTone", 0.500f }, { "modVcoLvl", 0.0f }, { "vcwFold", 0.590f }, { "vcwEg1Amt", 0.170f }, { "vcwSeq1Amt", 0.0f }, { "vcfCutoff", 0.790f }, { "vcfEg1Amt", 0.330f }, { "vcfSeq2Amt", 0.170f }, { "tempo", 0.500f }, { "corrupt1", 1.0f }, { "corrupt2", 1.0f }, { "vcwBias", 0.500f }, { "blend", 1.0f }, { "volume", 0.770f }, { "resonance", 0.590f }, { "filterMode", 1.0f }, { "uMix1Lvl", 0.790f }, { "seq1CvRange", 0.500f }, { "seq2CvRange", 0.500f }, { "egTrigMix", 0.500f }, { "eg1Decay", 0.230f }, { "eg2Decay", 0.500f } },
      { { "vco1VOct", "U MIX 1+2" }, { "clock1", "M VCO" }, { "vcwVcaCv", "MIXER" } } },
    { "Where You Lead Kicks Follow", 2, 0, { "00000000", "10000000" }, { 8, 4 }, false,
      { { "vcoFreq", 0.750f }, { "vcoEg1Amt", 0.580f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.620f }, { "modVcoEg1Amt", 0.590f }, { "modVcoSeq2Amt", 1.0f }, { "vcoLvl", 0.500f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.770f }, { "noiseTone", 0.500f }, { "modVcoLvl", 0.0f }, { "vcwFold", 0.790f }, { "vcwEg1Amt", 0.600f }, { "vcwSeq1Amt", 0.0f }, { "vcfCutoff", 0.180f }, { "vcfEg1Amt", 0.590f }, { "vcfSeq2Amt", 0.0f }, { "tempo", 0.790f }, { "corrupt1", 1.0f }, { "corrupt2", 0.0f }, { "vcwBias", 0.790f }, { "blend", 0.590f }, { "volume", 0.790f }, { "resonance", 0.780f }, { "filterMode", 0.0f }, { "uMix1Lvl", 1.0f }, { "seq1CvRange", 0.500f }, { "seq2CvRange", 0.500f }, { "egTrigMix", 1.0f }, { "eg1Decay", 0.250f }, { "eg2Decay", 0.240f } },
      { { "vcfIn", "M VCO" }, { "vcfVcaCv", "EG1" }, { "eg2Trig", "SEQ1 TRIG" } } },
    { "Twinkle Toes", 2, 0, { "10101010", "01111010" }, { 8, 7 }, false,
      { { "vcoFreq", 0.550f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.953f }, { "modVcoEg1Amt", 0.500f }, { "modVcoSeq2Amt", 1.0f }, { "vcoLvl", 0.500f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 0.500f }, { "modVcoLvl", 0.0f }, { "vcwFold", 0.130f }, { "vcwEg1Amt", 0.500f }, { "vcwSeq1Amt", 0.0f }, { "vcfCutoff", 0.330f }, { "vcfEg1Amt", 0.550f }, { "vcfSeq2Amt", 1.0f }, { "tempo", 0.650f }, { "corrupt1", 0.0f }, { "corrupt2", 1.0f }, { "vcwBias", 0.500f }, { "blend", 0.720f }, { "volume", 0.780f }, { "resonance", 0.230f }, { "filterMode", 1.0f }, { "uMix1Lvl", 0.0f }, { "seq1CvRange", 0.410f }, { "seq2CvRange", 0.410f }, { "egTrigMix", 0.0f }, { "eg1Decay", 0.640f }, { "eg2Decay", 0.630f } },
      { { "vcfIn", "M VCO" }, { "vcwVcaCv", "EG1" }, { "cutoff", "EG2" }, { "eg2Trig", "SEQ2 TRIG" }, { "clock2", "SEQ1 TRIG" } } },
    { "The Ooze", 2, 1, { "00111010", "01111010" }, { 8, 8 }, true,
      { { "vcoFreq", 0.500f }, { "vcoEg1Amt", 0.500f }, { "vcoSeq1Amt", 1.0f }, { "modVcoFmAmt", 0.0f }, { "modVcoFreq", 0.230f }, { "modVcoEg1Amt", 0.500f }, { "modVcoSeq2Amt", 0.0f }, { "vcoLvl", 1.0f }, { "noiseLvl", 0.0f }, { "ringModLvl", 0.0f }, { "noiseTone", 0.0f }, { "modVcoLvl", 0.240f }, { "vcwFold", 0.450f }, { "vcwEg1Amt", 0.500f }, { "vcwSeq1Amt", 1.0f }, { "vcfCutoff", 0.120f }, { "vcfEg1Amt", 0.630f }, { "vcfSeq2Amt", 1.0f }, { "tempo", 0.780f }, { "corrupt1", 1.0f }, { "corrupt2", 0.0f }, { "vcwBias", 0.500f }, { "blend", 0.740f }, { "volume", 0.790f }, { "resonance", 0.780f }, { "filterMode", 0.550f }, { "uMix1Lvl", 0.070f }, { "seq1CvRange", 1.0f }, { "seq2CvRange", 1.0f }, { "egTrigMix", 0.0f }, { "eg1Decay", 0.350f }, { "eg2Decay", 0.630f } },
      { { "vco1VOct", "U MIX 1+2" }, { "modVco1VOct", "NOISE" }, { "blend", "SEQ2 CV" }, { "uMix1", "M VCO" }, { "bitFlip2", "SEQ1 TRIG" } } },
    };
    return presets;
}
} // namespace omega::labyrinth
