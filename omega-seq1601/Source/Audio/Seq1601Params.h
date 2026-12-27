#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::seq1601
{
inline constexpr int numSteps = 16, rowLength = 8;

// Every slider, in one table the engine and the host's parameter list are both built from.
enum Slider { step1, clockRate = step1 + numSteps, clockFm, pulseWidth, numSliders };

using omega::Display;
constexpr omega::KnobSpec stepSpec (const char* id, const char* name, float at) { return { id, name, 0.0f, 1.0f, at, false, Display::percent }; }
inline constexpr omega::KnobSpec sliderSpecs[numSliders] =
{
    stepSpec ("step1", "Step 1", 0.0f),          stepSpec ("step2", "Step 2", 0.5f),          stepSpec ("step3", "Step 3", 0.125f),
    stepSpec ("step4", "Step 4", 0.2917f),       stepSpec ("step5", "Step 5", 0.0f),          stepSpec ("step6", "Step 6", 0.625f),
    stepSpec ("step7", "Step 7", 0.4167f),       stepSpec ("step8", "Step 8", 0.2917f),       stepSpec ("step9", "Step 9", 0.0f),
    stepSpec ("step10", "Step 10", 0.5f),        stepSpec ("step11", "Step 11", 0.125f),      stepSpec ("step12", "Step 12", 0.2917f),
    stepSpec ("step13", "Step 13", 0.4167f),     stepSpec ("step14", "Step 14", 0.2917f),     stepSpec ("step15", "Step 15", 0.125f),
    stepSpec ("step16", "Step 16", 0.0833f),
    { "clockRate", "Clock Frequency", 30.0f, 300.0f, 120.0f, true, Display::plain }, // beats a minute, four steps to each
    stepSpec ("clockFm", "Clock FM", 0.0f),
    { "pulseWidth", "Pulse Width", 0.05f, 0.95f, 0.5f, false, Display::percent },
};

// The switches, each choice in the order of its places: from the left, or from the bottom.
enum Row { sixteen, twoEights };
enum GateBus { bus3, bus2, bus1, numBusses };
enum BusThree { busResets, busOff, busSkips };
enum Source { fromClock, fromSong, fromMidi, fromTrigger };
enum Divider { perStep, perQuarter2, perQuarter24, perQuarter48 };
} // namespace omega::seq1601
