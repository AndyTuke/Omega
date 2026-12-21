// Unit tests for the Labyrinth engine: it makes sound, stays finite and bounded, and the patch
// bay's cables and normals change what it does. Plain executable, run by CTest.

#include "Audio/LabyrinthEngine.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <vector>

namespace
{
int failures = 0;
constexpr double rate = 96000.0;

using omega::labyrinth::LabyrinthEngine;
using omega::labyrinth::Settings;

struct Measure
{
    double rms = 0.0;
    float peak = 0.0f;
    bool finite = true;
};

Measure run (LabyrinthEngine& engine, int samples)
{
    Measure m;
    double sum = 0.0;
    for (int i = 0; i < samples; ++i)
    {
        const float x = engine.tick();
        if (! std::isfinite (x))
            m.finite = false;
        m.peak = std::max (m.peak, std::fabs (x));
        sum += (double) x * x;
    }
    m.rms = std::sqrt (sum / samples);
    return m;
}

LabyrinthEngine makeEngine (const Settings& settings)
{
    LabyrinthEngine engine;
    engine.setSettings (settings); // before prepare, so the knob smoothers start at these values
    engine.prepare (rate);
    return engine;
}

void defaultSettingsMakeSound()
{
    auto engine = makeEngine (Settings());
    const auto m = run (engine, (int) rate);
    CHECK (m.finite);
    CHECK (m.rms > 0.01);
    CHECK (m.peak <= 1.0f);
}

void zeroVolumeIsSilent()
{
    Settings s;
    s.knobs[omega::labyrinth::volume] = 0.0f;
    auto engine = makeEngine (s);
    CHECK (run (engine, (int) rate).peak == 0.0f);
}

void withoutAnyTriggerNothingSounds()
{
    Settings s;
    s.autoTrigger = false;
    auto engine = makeEngine (s);
    CHECK (run (engine, (int) rate).peak == 0.0f);
}

void aMidiNoteTriggersTheSound()
{
    Settings s;
    s.autoTrigger = false;
    auto engine = makeEngine (s);
    engine.noteOn (60);
    CHECK (run (engine, (int) rate / 2).rms > 0.01);
}

void everyOrderStaysFiniteAndBoundedAtExtremeSettings()
{
    using namespace omega::labyrinth;
    for (auto order : { Order::parallel, Order::vcwToVcf, Order::vcfToVcw })
    {
        Settings s;
        s.order = order;
        for (int i = 0; i < numKnobs; ++i)
            s.knobs[(size_t) i] = knobSpecs[(size_t) i].max;
        s.knobs[resonance] = 1.0f;
        s.knobs[autoRate] = 16.0f;

        auto engine = makeEngine (s);
        const auto m = run (engine, (int) rate * 2);
        CHECK (m.finite);
        CHECK (m.peak <= 1.0f);
    }
}

void theOrderSwitchChangesTheSound()
{
    using namespace omega::labyrinth;
    Settings parallel, series;
    for (auto* s : { &parallel, &series })
    {
        s->knobs[vcoLvl] = 0.9f;
        s->knobs[vcwFold] = 0.8f;
        s->knobs[blend] = 0.5f;
        s->knobs[vcfCutoff] = 600.0f;
    }
    series.order = Order::vcwToVcf;

    auto a = makeEngine (parallel);
    auto b = makeEngine (series);
    const auto ma = run (a, (int) rate), mb = run (b, (int) rate);
    CHECK (std::fabs (ma.rms - mb.rms) > 0.001);
}

void aCableOverridesANormalAndNormalledAgainRestoresIt()
{
    using namespace omega::labyrinth;
    Settings s;
    s.knobs[vcwEg1Amt] = 1.0f;
    s.knobs[vcoLvl] = 0.9f;

    auto reference = makeEngine (s);
    const auto normalled = run (reference, (int) rate);

    // Tie FOLD to the 0 V rail (choice 1 = 0 V): the envelope no longer folds the wave.
    auto cabled = makeEngine (s);
    cabled.setCable (LabyrinthEngine::inFold, 1);
    cabled.endCableChanges();
    const auto open = run (cabled, (int) rate);
    CHECK (std::fabs (open.rms - normalled.rms) > 0.001);

    cabled.setCable (LabyrinthEngine::inFold, 0);
    cabled.endCableChanges();
    run (cabled, 10);
    CHECK (cabled.patchBay().read (LabyrinthEngine::inFold) == cabled.patchBay().readOutput (LabyrinthEngine::outEg1));
}

void theTriggerJackCanBeHeldOffWithAZeroVoltCable()
{
    Settings s; // automatic trigger on
    auto engine = makeEngine (s);
    engine.setCable (LabyrinthEngine::inTrigger, 1); // 0 V rail replaces the trigger bus
    engine.endCableChanges();
    CHECK (run (engine, (int) rate).peak == 0.0f);
}

void clockTwoFollowsClockOneUntilItHasItsOwnCable()
{
    auto engine = makeEngine (Settings());
    run (engine, 5000);
    auto& bay = engine.patchBay();
    CHECK (bay.read (LabyrinthEngine::inClock2) == bay.read (LabyrinthEngine::inClock1));

    engine.setCable (LabyrinthEngine::inClock1, 2); // choice 2 is the +5 V rail
    engine.endCableChanges();
    run (engine, 10);
    CHECK (bay.read (LabyrinthEngine::inClock1) == 5.0f);
    CHECK (bay.read (LabyrinthEngine::inClock2) == 5.0f);
}
} // namespace

int main()
{
    defaultSettingsMakeSound();
    zeroVolumeIsSilent();
    withoutAnyTriggerNothingSounds();
    aMidiNoteTriggersTheSound();
    everyOrderStaysFiniteAndBoundedAtExtremeSettings();
    theOrderSwitchChangesTheSound();
    aCableOverridesANormalAndNormalledAgainRestoresIt();
    theTriggerJackCanBeHeldOffWithAZeroVoltCable();
    clockTwoFollowsClockOneUntilItHasItsOwnCable();

    std::printf (failures == 0 ? "All Labyrinth engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
