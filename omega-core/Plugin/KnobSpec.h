#pragma once

namespace omega
{
// How a knob's value reads in the host's parameter list. One decimal at most, never raw floats.
enum class Display
{
    percent,         // 0..1 shown as 0%..100%
    bipolarPercent,  // -1..1 shown as -100%..+100% (centre detent is 0%)
    hertz,           // Hz or kHz
    seconds,         // ms or s
    perSecond,       // steps or cycles per second
    bpm,             // beats per minute
    cents,           // +/- cents
    plain,           // a number with one decimal (octaves, volts)
    integer,         // a whole number (a divider 1..16)
    divisionReversed // a knob that divides by 17 minus its value: clockwise is 1 (the Subharmonicon's rhythm knobs)
};

// One panel knob: the single table both the engine and the host's parameter list are built from.
struct KnobSpec
{
    const char* id;
    const char* name;
    float min, max, defaultValue;
    bool logarithmic;
    Display display;
    float step = 0.0f;   // above 0: the knob only takes whole multiples of this (a stepped divider)
};
} // namespace omega
