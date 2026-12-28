#include "Audio/Effects/InsertTypes.h"

#include "Audio/Effects/BitCrusher.h"
#include "Audio/Effects/CombFilter.h"
#include "Audio/Effects/Compressor.h"
#include "Audio/Effects/Equaliser.h"
#include "Audio/Effects/Folder.h"
#include "Audio/Effects/FrequencyShifter.h"
#include "Audio/Effects/Limiter.h"
#include "Audio/Effects/NoiseGate.h"
#include "Audio/Effects/Overdrive.h"
#include "Audio/Effects/RingModulator.h"
#include "Audio/Effects/SweepFilter.h"
#include "Audio/Effects/TapeSaturation.h"
#include "Audio/Effects/Tremolo.h"
#include "Audio/Effects/VowelFilter.h"

namespace omega
{
namespace
{
constexpr const char* filterKinds[] = { "low-pass", "band-pass", "high-pass" };
constexpr InsertKnob mix { "MIX", "Mix", "%", 0, 100, 50, 100 };
constexpr InsertKnob tone { "TONE", "Tone", "Hz", 200, 20000, 3000, 20000 };
constexpr InsertKnob level { "LEVEL", "Level", "dB", -24, 12, -6, 0 };
constexpr InsertKnob drive (float standard) { return { "DRIVE", "Drive", "", 0, 100, 50, standard }; }

constexpr InsertType types[numInsertTypes] = {
    { "None", "INSERT" },
    { "Equaliser", "EQ", InsertType::level, false,
      { { "LOW", "Low", "dB", -18, 18, 0, 0 }, { "MID", "Middle", "dB", -18, 18, 0, 0 }, { "FREQ", "Middle Frequency", "Hz", 200, 8000, 1200, 1200 }, { "HIGH", "High", "dB", -18, 18, 0, 0 } } },
    { "Compressor", "COMPRESSOR", InsertType::level, false,
      { { "THRESH", "Threshold", "dB", -40, 0, -20, -18 }, { "ATTACK", "Attack", "ms", 0.1f, 100, 10, 10 }, { "REL", "Release", "ms", 20, 2000, 200, 150 }, { "GAIN", "Gain", "dB", -12, 24, 6, 0 } } },
    { "Gate", "GATE", InsertType::level, false,
      { { "THRESH", "Threshold", "dB", -80, 0, -40, -40 }, { "RANGE", "Range", "dB", -80, 0, -40, -60 }, { "ATTACK", "Attack", "ms", 0.3f, 50, 5, 1 }, { "REL", "Release", "ms", 5, 2000, 150, 150 } } },
    { "Limiter", "LIMITER", InsertType::level, true,
      { { "GAIN", "Gain", "dB", 0, 24, 12, 0 }, { "CEIL", "Ceiling", "dB", -24, 0, -12, -0.3f }, { "REL", "Release", "ms", 20, 2000, 200, 100 } } },
    { "Overdrive", "OVERDRIVE", InsertType::colour, false, { drive (35), { "BIAS", "Bias", "%", 0, 100, 50, 30 }, tone, level } },
    { "Tape", "TAPE", InsertType::colour, false, { drive (30), { "BUMP", "Head Bump", "%", 0, 100, 50, 30 }, tone, level } },
    { "Wavefolder", "FOLDER", InsertType::colour, false, { drive (30), tone, { "LEVEL", "Level", "dB", -24, 12, -6, -6 }, mix } },
    { "Bit Crusher", "CRUSHER", InsertType::colour, false,
      { { "BITS", "Bits", "", 1, 16, 8.5f, 8 }, { "RATE", "Rate", "Hz", 200, 48000, 8000, 12000 }, tone, mix } },
    { "Tremolo", "TREMOLO", InsertType::movement, false,
      { { "RATE", "Rate", "Hz", 0.05f, 20, 3, 4 }, { "DEPTH", "Depth", "%", 0, 100, 50, 60 }, { "PHASE", "Left to Right", "deg", 0, 180, 90, 0 }, { "SHAPE", "Shape", "%", 0, 100, 50, 0 } } },
    { "Ring Modulator", "RING MOD", InsertType::pitch, false, { { "FREQ", "Frequency", "Hz", 1, 5000, 400, 220 }, { "MIX", "Mix", "%", 0, 100, 50, 50 } } },
    { "Frequency Shifter", "SHIFTER", InsertType::pitch, false,
      { { "SHIFT", "Shift", "Hz", -1000, 1000, 0, 60 }, { "FINE", "Fine", "Hz", -20, 20, 0, 0 }, { "FEEDB", "Feedback", "%", 0, 80, 40, 0 }, { "MIX", "Mix", "%", 0, 100, 50, 50 } } },
    { "Comb Filter", "COMB", InsertType::pitch, false,
      { { "FREQ", "Frequency", "Hz", 20, 5000, 300, 220 }, { "FEEDB", "Feedback", "%", -95, 95, 0, 70 }, { "DAMP", "Damping", "%", 0, 100, 50, 30 }, { "MIX", "Mix", "%", 0, 100, 50, 50 } } },
    { "Vowel Filter", "VOWEL", InsertType::movement, false,
      { { "VOWEL", "Vowel", "%", 0, 100, 50, 0 }, { "SIZE", "Mouth", "semitones", -12, 12, 0, 0 }, { "SHARP", "Sharpness", "%", 0, 100, 50, 40 }, mix } },
    { "Filter", "FILTER", InsertType::movement, false,
      { { "FREQ", "Frequency", "Hz", 20, 20000, 800, 2000 }, { "RESO", "Resonance", "%", 0, 100, 50, 20 }, { "KIND", "Kind", "", 0, 2, 1, 0, filterKinds } } },
};
} // namespace

const InsertType& insertType (int number) noexcept { return types[number > 0 && number < numInsertTypes ? number : 0]; }

std::unique_ptr<InsertEffect> makeInsert (int number)
{
    switch ((Insert) number)
    {
        case Insert::equaliser: return std::make_unique<Equaliser>();
        case Insert::compressor: return std::make_unique<Compressor>();
        case Insert::gate: return std::make_unique<NoiseGate>();
        case Insert::limiter: return std::make_unique<Limiter>();
        case Insert::overdrive: return std::make_unique<Overdrive>();
        case Insert::tape: return std::make_unique<TapeSaturation>();
        case Insert::folder: return std::make_unique<Folder>();
        case Insert::crusher: return std::make_unique<BitCrusher>();
        case Insert::tremolo: return std::make_unique<Tremolo>();
        case Insert::ringModulator: return std::make_unique<RingModulator>();
        case Insert::shifter: return std::make_unique<FrequencyShifter>();
        case Insert::comb: return std::make_unique<CombFilter>();
        case Insert::vowel: return std::make_unique<VowelFilter>();
        case Insert::filter: return std::make_unique<SweepFilter>();
        default: return nullptr;
    }
}
} // namespace omega
