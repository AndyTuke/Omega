#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::sy1
{
inline constexpr int numChannels = 2, numModes = 6;

// What makes a channel's sound, as OSC MODE is lettered: one oscillator; one bending the other's pitch; both; both, the
// first swept by how hard the hit was; the second mode with noise; noise alone.
enum Mode { modeSingle, modeFm, modeMix, modeHitSweep, modeFmNoise, modeNoise };
enum SweepSwitch { sweepUp, sweepOff, sweepDown };
enum LfoWave { lfoSquare, lfoOff, lfoTriangle };

// One channel's knobs and faders, in the order they repeat in the table below.
enum ChannelKnob { tune, fine, decay, width, sweepSpeed, sweepRange, lfoSpeed, lfoDepth, output, sense, knobsPerChannel };
inline constexpr int numKnobs = numChannels * knobsPerChannel;

constexpr int channelKnob (int channel, ChannelKnob knob) noexcept { return channel * knobsPerChannel + knob; }

using omega::Display;

// Defaults: a tom that falls a little, and a snare drum.
#define OMEGA_SY1_CHANNEL(n, tuneAt, decayAt, widthAt, speedAt, rangeAt)                                                       \
    { "ch." #n ".tune",       "Channel " #n " Tune",        20.0f,   8000.0f,  tuneAt,  true,  Display::hertz },               \
    { "ch." #n ".fine",       "Channel " #n " Fine Tune",   -200.0f, 200.0f,   0.0f,    false, Display::cents },               \
    { "ch." #n ".decay",      "Channel " #n " Decay",       0.006f,  2.5f,     decayAt, true,  Display::seconds },             \
    { "ch." #n ".width",      "Channel " #n " Width",       60.0f,   18000.0f, widthAt, true,  Display::hertz },               \
    { "ch." #n ".sweepSpeed", "Channel " #n " Sweep Speed", 0.0f,    1.0f,     speedAt, false, Display::percent },             \
    { "ch." #n ".sweepRange", "Channel " #n " Sweep Range", 0.0f,    1.0f,     rangeAt, false, Display::percent },             \
    { "ch." #n ".lfoSpeed",   "Channel " #n " LFO Speed",   0.4f,    50.0f,    5.0f,    true,  Display::perSecond },           \
    { "ch." #n ".lfoDepth",   "Channel " #n " LFO Depth",   0.0f,    1.0f,     0.0f,    false, Display::percent },             \
    { "ch." #n ".output",     "Channel " #n " Output",      0.0f,    1.0f,     0.7f,    false, Display::percent },             \
    { "ch." #n ".sense",      "Channel " #n " Sense",       0.0f,    1.0f,     0.5f,    false, Display::percent }

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    OMEGA_SY1_CHANNEL (1, 95.0f, 0.45f, 9000.0f, 0.55f, 0.35f),
    OMEGA_SY1_CHANNEL (2, 190.0f, 0.22f, 12000.0f, 0.7f, 0.2f),
};
#undef OMEGA_SY1_CHANNEL
} // namespace omega::sy1
