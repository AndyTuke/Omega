#pragma once

#include <Plugin/DrumMachineInfo.h>
#include <Plugin/KnobSpec.h>

namespace omega::bmx
{
// The voice cards, one behind each fader. A card plays one sound at a time.
enum Card { bassCard, snareCard, hatCard, toms1Card, toms2Card, cymbalCard, perc1Card, perc2Card, numCards };

// The pads: three to a card, from the top of the panel to the bottom.
enum Voice
{
    bass1, bass2, bass3, snare1, snare2, snare3, closedHat, accentHat, openHat, tom1, tom2, tom3, tom4, tom5, tom6,
    ride1, ride2, crash, tambourine1, tambourine2, rimshot, shaker1, shaker2, claps,
    numVoices
};
constexpr int padsPerCard = 3;
constexpr Card cardOf (int voice) noexcept { return (Card) (voice / padsPerCard); }
constexpr int rowOf (int voice) noexcept { return voice % padsPerCard; }
static_assert (numVoices == numCards * padsPerCard);

// The knobs: eight of each of these, so firstPan + card is that card's pan, and then the ones the machine has once.
inline constexpr int firstLevel = 0, firstPan = numCards, firstTune = 2 * numCards, firstDecay = 3 * numCards, firstBits = 4 * numCards,
                     firstDrive = 5 * numCards;
enum Knob
{
    volume = 6 * numCards, tempo, swing, clickLevel, attack, sustain, cutoff, resonance,
    numKnobs
};

using omega::Display;

// Faders and pans begin at the original's balance and places, decays at its own capacitors (docs/bmx/design.md).
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "bassLevel",     "Bass Level",       0.0f,   1.0f,   0.75f,  false, Display::percent },
    { "snareLevel",    "Snare Level",      0.0f,   1.0f,   0.75f,  false, Display::percent },
    { "hiHatLevel",    "Hi-Hat Level",     0.0f,   1.0f,   0.6f,   false, Display::percent },
    { "toms1Level",    "Toms 1-3 Level",   0.0f,   1.0f,   0.7f,   false, Display::percent },
    { "toms2Level",    "Toms 4-6 Level",   0.0f,   1.0f,   0.7f,   false, Display::percent },
    { "cymbalLevel",   "Cymbal Level",     0.0f,   1.0f,   0.65f,  false, Display::percent },
    { "perc1Level",    "Perc 1 Level",     0.0f,   1.0f,   0.65f,  false, Display::percent },
    { "perc2Level",    "Perc 2 Level",     0.0f,   1.0f,   0.7f,   false, Display::percent },
    { "bassPan",       "Bass Pan",        -1.0f,   1.0f,   0.0f,   false, Display::bipolarPercent },
    { "snarePan",      "Snare Pan",       -1.0f,   1.0f,  -0.5f,   false, Display::bipolarPercent },
    { "hiHatPan",      "Hi-Hat Pan",      -1.0f,   1.0f,   0.5f,   false, Display::bipolarPercent },
    { "toms1Pan",      "Toms 1-3 Pan",    -1.0f,   1.0f,  -0.9f,   false, Display::bipolarPercent },
    { "toms2Pan",      "Toms 4-6 Pan",    -1.0f,   1.0f,   0.9f,   false, Display::bipolarPercent },
    { "cymbalPan",     "Cymbal Pan",      -1.0f,   1.0f,  -0.5f,   false, Display::bipolarPercent },
    { "perc1Pan",      "Perc 1 Pan",      -1.0f,   1.0f,  -0.9f,   false, Display::bipolarPercent },
    { "perc2Pan",      "Perc 2 Pan",      -1.0f,   1.0f,   0.9f,   false, Display::bipolarPercent },
    { "bassTune",      "Bass Tune",      -24.0f,  24.0f,   0.0f,   false, Display::plain }, // semitones
    { "snareTune",     "Snare Tune",     -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "hiHatTune",     "Hi-Hat Tune",    -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "toms1Tune",     "Toms 1-3 Tune",  -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "toms2Tune",     "Toms 4-6 Tune",  -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "cymbalTune",    "Cymbal Tune",    -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "perc1Tune",     "Perc 1 Tune",    -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "perc2Tune",     "Perc 2 Tune",    -24.0f,  24.0f,   0.0f,   false, Display::plain },
    { "bassDecay",     "Bass Decay",       0.0f,   1.0f,   0.508f, false, Display::percent }, // 100 %: to the end of the recording
    { "snareDecay",    "Snare Decay",      0.0f,   1.0f,   1.0f,   false, Display::percent },
    { "hiHatDecay",    "Hi-Hat Decay",     0.0f,   1.0f,   0.434f, false, Display::percent }, // of the closed and accented ones
    { "toms1Decay",    "Toms 1-3 Decay",   0.0f,   1.0f,   0.639f, false, Display::percent },
    { "toms2Decay",    "Toms 4-6 Decay",   0.0f,   1.0f,   0.639f, false, Display::percent },
    { "cymbalDecay",   "Cymbal Decay",     0.0f,   1.0f,   1.0f,   false, Display::percent },
    { "perc1Decay",    "Perc 1 Decay",     0.0f,   1.0f,   1.0f,   false, Display::percent },
    { "perc2Decay",    "Perc 2 Decay",     0.0f,   1.0f,   1.0f,   false, Display::percent },
    { "bassBits",      "Bass Bits",        1.0f,  12.0f,  12.0f,   false, Display::plain }, // 12: as the converter gives it
    { "snareBits",     "Snare Bits",       1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "hiHatBits",     "Hi-Hat Bits",      1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "toms1Bits",     "Toms 1-3 Bits",    1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "toms2Bits",     "Toms 4-6 Bits",    1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "cymbalBits",    "Cymbal Bits",      1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "perc1Bits",     "Perc 1 Bits",      1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "perc2Bits",     "Perc 2 Bits",      1.0f,  12.0f,  12.0f,   false, Display::plain },
    { "bassDrive",     "Bass Drive",       0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "snareDrive",    "Snare Drive",      0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "hiHatDrive",    "Hi-Hat Drive",     0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "toms1Drive",    "Toms 1-3 Drive",   0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "toms2Drive",    "Toms 4-6 Drive",   0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "cymbalDrive",   "Cymbal Drive",     0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "perc1Drive",    "Perc 1 Drive",     0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "perc2Drive",    "Perc 2 Drive",     0.0f,   1.0f,   0.0f,   false, Display::percent },
    { "volume",        "Volume",           0.0f,   1.0f,   0.7f,   false, Display::percent },
    { "tempo",         "Tempo",           25.0f, 250.0f, 110.0f,   false, Display::bpm },
    { "swing",         "Swing",            0.5f,   0.75f,  0.5f,   false, Display::percent }, // where the second of each pair of steps falls: 50 % is straight
    { "clickLevel",    "Metronome Level",  0.0f,   1.0f,   0.5f,   false, Display::percent },
    { "waveAttack",    "Wave Attack",     -1.0f,   1.0f,   0.0f,   false, Display::bipolarPercent },
    { "waveSustain",   "Wave Sustain",    -1.0f,   1.0f,   0.0f,   false, Display::bipolarPercent },
    { "cutoff",        "Filter Cutoff",   30.0f, 18000.0f, 18000.0f, true, Display::hertz },
    { "resonance",     "Filter Resonance", 0.0f,   1.0f,   0.0f,   false, Display::percent },
};

inline constexpr omega::DrumChannel cardNames[numCards] = {
    { "bass", "Bass" }, { "snare", "Snare" }, { "hiHat", "Hi-Hat" }, { "toms1", "Toms 1-3" }, { "toms2", "Toms 4-6" }, { "cymbal", "Cymbal" },
    { "perc1", "Perc 1" }, { "perc2", "Perc 2" } };
inline constexpr const char* voiceNames[numVoices] = {
    "Bass 1", "Bass 2", "Bass 3", "Snare 1", "Snare 2", "Snare 3", "Closed Hat", "Accent Hat", "Open Hat", "Tom 1", "Tom 2", "Tom 3", "Tom 4", "Tom 5",
    "Tom 6", "Ride 1", "Ride 2", "Crash", "Tambourine 1", "Tambourine 2", "Rimshot", "Shaker 1", "Shaker 2", "Claps" };
inline constexpr omega::DrumMachineInfo machineInfo { voiceNames, numVoices, cardNames, numCards, bass3 };

// What an ASSIGNABLE VOICE CONTROL turns: the ends of the knobs' ids, in the order its key goes through them.
inline constexpr const char* assignable[] = { "Tune", "Decay", "Bits", "Drive" };
} // namespace omega::bmx
