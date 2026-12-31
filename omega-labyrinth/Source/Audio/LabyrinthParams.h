#pragma once

#include <array>
#include <cstddef>

namespace omega::labyrinth
{
// Every continuous panel control. The engine reads these as plain numbers in the units named
// below; the plugin shell turns the same table into host parameters, so there is one list.
enum Knob : int
{
    vcoFreq, vcoEg1Amt, vcoSeq1Amt,
    modVcoFreq, modVcoEg1Amt, modVcoSeq2Amt, modVcoFmAmt,
    vcoLvl, ringModLvl, modVcoLvl, noiseLvl, noiseTone,
    vcwFold, vcwEg1Amt, vcwSeq1Amt, vcwBias,
    vcfCutoff, vcfEg1Amt, vcfSeq2Amt, resonance, filterMode,
    blend, volume, uMix1Lvl,
    eg1Decay, eg2Decay, egTrigMix,
    tempo, corrupt1, corrupt2, seq1CvRange, seq2CvRange,
    numKnobs
};

enum class Taper { linear, logarithmic };

struct KnobSpec
{
    const char* id;
    const char* name;
    float min, max, defaultValue; // hertz, seconds or a plain 0..1 / -1..1 amount
    Taper taper;
};

inline constexpr std::array<KnobSpec, numKnobs> knobSpecs
{{
    { "vcoFreq",      "VCO Frequency",      20.0f,  5000.0f, 261.63f, Taper::logarithmic },
    { "vcoEg1Amt",    "VCO EG1 Amount",     -1.0f,  1.0f,    0.15f,   Taper::linear },
    { "vcoSeq1Amt",   "VCO SEQ1 Amount",    0.0f,   1.0f,    1.0f,    Taper::linear },
    { "modVcoFreq",   "MOD VCO Frequency",  0.05f,  1300.0f, 3.0f,    Taper::logarithmic },
    { "modVcoEg1Amt", "MOD VCO EG1 Amount", -1.0f,  1.0f,    0.0f,    Taper::linear },
    { "modVcoSeq2Amt","MOD VCO SEQ2 Amount",0.0f,   1.0f,    0.0f,    Taper::linear },
    { "modVcoFmAmt",  "MOD VCO FM Amount",  0.0f,   1.0f,    0.0f,    Taper::linear },
    { "vcoLvl",       "VCO Level",          0.0f,   1.0f,    0.5f,    Taper::linear },
    { "ringModLvl",   "Ring Mod Level",     0.0f,   1.0f,    0.0f,    Taper::linear },
    { "modVcoLvl",    "MOD VCO Level",      0.0f,   1.0f,    0.0f,    Taper::linear },
    { "noiseLvl",     "Noise Level",        0.0f,   1.0f,    0.0f,    Taper::linear },
    { "noiseTone",    "Noise Tone",         0.0f,   1.0f,    0.5f,    Taper::linear },
    { "vcwFold",      "VCW Fold",           0.0f,   1.0f,    0.35f,   Taper::linear },
    { "vcwEg1Amt",    "VCW EG1/CV Amount",  -1.0f,  1.0f,    0.3f,    Taper::linear },
    { "vcwSeq1Amt",   "VCW SEQ1 Amount",    0.0f,   1.0f,    0.0f,    Taper::linear },
    { "vcwBias",      "VCW Bias",           -1.0f,  1.0f,    0.0f,    Taper::linear },
    { "vcfCutoff",    "VCF Cutoff",         20.0f,  20000.0f, 1500.0f, Taper::logarithmic },
    { "vcfEg1Amt",    "VCF EG1/CV Amount",  -1.0f,  1.0f,    0.3f,    Taper::linear },
    { "vcfSeq2Amt",   "VCF SEQ2 Amount",    0.0f,   1.0f,    0.0f,    Taper::linear },
    { "resonance",    "Resonance",          0.0f,   1.0f,    0.25f,   Taper::linear },
    { "filterMode",   "Filter Mode (LP-BP)",0.0f,   1.0f,    0.0f,    Taper::linear },
    { "blend",        "Blend (VCW-VCF)",    0.0f,   1.0f,    0.5f,    Taper::linear },
    { "volume",       "Volume",             0.0f,   1.0f,    0.7f,    Taper::linear },
    { "uMix1Lvl",     "U MIX 1 Level",      0.0f,   1.0f,    0.5f,    Taper::linear },
    { "eg1Decay",     "EG1 Decay",          0.01f,  5.0f,    0.25f,   Taper::logarithmic },
    { "eg2Decay",     "EG2 (VCA) Decay",    0.01f,  5.0f,    0.5f,    Taper::logarithmic },
    { "egTrigMix",    "EG Trig Mix (SEQ1-SEQ2)", 0.0f, 1.0f, 0.5f,    Taper::linear },
    { "tempo",        "Tempo (steps per second)", 0.25f, 30.0f, 5.0f,   Taper::logarithmic },
    { "corrupt1",     "SEQ1 Corrupt",       0.0f,   1.0f,    0.0f,    Taper::linear },
    { "corrupt2",     "SEQ2 Corrupt",       0.0f,   1.0f,    0.0f,    Taper::linear },
    { "seq1CvRange",  "SEQ1 CV Range",      0.0f,   1.0f,    0.25f,   Taper::linear },
    { "seq2CvRange",  "SEQ2 CV Range",      0.0f,   1.0f,    0.25f,   Taper::linear },
}};

// How the two signal paths are arranged (the ORDER switch).
enum class Order { parallel, vcwToVcf, vcfToVcw };

inline constexpr std::array<const char*, 3> orderNames { "Parallel", "VCW > VCF", "VCF > VCW" };

// Everything the engine needs from the panel at one moment.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    Order order = Order::parallel;
    int scale = 2;                      // quantiser mode: an omega::Scale index, 2 is Major
    bool run = true;                    // RUN/STOP: the sequencers follow their clocks
    bool chained = false;               // CHAIN SEQ
    bool triggerButton = false;         // TRIGGER, held
    std::array<bool, 2> bitFlipHeld {}; // BIT FLIP 1 and 2, held
    bool unipolarCv = false;            // global setting: sequencer CV outputs 0 to +5 V instead of +/-5 V
    bool hostSync = false;              // clock from the host's musical position instead of TEMPO
    int hostPulsesPerQuarter = 4;       // steps per quarter note when synced to the host or to MIDI clock
    bool resetRecallsBuffer = false;    // global setting: a pulse in the RESET jack also recalls the saved pattern
    bool drift = true;                  // analogue tuning drift on both oscillators
    bool smooth = true;                 // envelopes with rounded corners (CornerRounder)

    Settings()
    {
        for (int i = 0; i < numKnobs; ++i)
            knobs[(size_t) i] = knobSpecs[(size_t) i].defaultValue;
    }
};

// Momentary panel buttons: each press is one action.
enum class Button { length1, length2, bitShift1, bitShift2, reset, advance, bufferSave, bufferRecall, clear, writeHead1, writeHead2 };
} // namespace omega::labyrinth
