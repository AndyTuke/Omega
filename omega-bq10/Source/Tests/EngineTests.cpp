// Unit tests for the BQ-10's engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/Bq10Engine.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
using namespace omega::bq10;
constexpr double rate = 96000.0;
int failures = 0;

// Row A climbs a semitone a step from 0 V, row B from an octave, row C in eighths of five volts.
Settings plain (int mode = threeChannel)
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < numColumns; ++i)
    {
        s.knobs[(size_t) (rowA + i)] = note (i);
        s.knobs[(size_t) (rowB + i)] = note (12 + i);
        s.knobs[(size_t) (rowC + i)] = (float) i / 8.0f;
    }
    s.source = StepClock::fromClock;
    s.mode = mode;
    return s;
}

struct Rig
{
    Bq10Engine engine;
    Settings s;
    std::vector<int> notes[2], columns, columnsC;
    bool wasHigh = false;

    explicit Rig (const Settings& settings = plain(), bool start = true) : s (settings)
    {
        engine.prepare (rate);
        apply();
        engine.setRunning (start, true);
    }
    void apply() { engine.setSettings (s); }
    float out (int o) const { return engine.patchBay().readOutput (o); }
    void feed (int in, float volts) { engine.patchBay().setExternal (in, true); engine.patchBay().resolveIfChanged(); engine.patchBay().writeExternal (in, volts); }
    void cable (int in, int output) { engine.patchBay().setCable (in, omega::PatchBay::sourceOfOutput (output) + 1); engine.patchBay().resolveIfChanged(); }
    void run (double seconds)
    {
        for (int n = (int) std::lround (seconds * rate); n > 0; --n)
        {
            const unsigned before[] = { engine.strike (0), engine.strike (1) };
            engine.tick();
            for (int row = 0; row < 2; ++row)
                if (engine.strike (row) != before[row])
                    notes[row].push_back (engine.note (row));
            const bool high = out (outTriggers) > 2.0f;
            if (high && ! wasHigh)
            {
                columns.push_back (engine.column());
                columnsC.push_back ((int) std::lround (out (outC) / 5.0f * 8.0f));
            }
            wasHigh = high;
        }
    }
};

bool startsWith (const std::vector<int>& all, std::initializer_list<int> wanted)
{
    size_t i = 0;
    for (const int w : wanted)
        if (i >= all.size() || all[i++] != w)
            return false;
    return true;
}

// Each way through the rows; note 36 is step 1 of row A, 48 step 1 of row B.
void everyModeGoesItsWay()
{
    Rig three;
    three.run (2.2);
    CHECK (three.notes[0].size() == 18 && startsWith (three.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 36 }));
    CHECK (startsWith (three.notes[1], { 48, 49, 50, 51, 52, 53, 54, 55, 48 }));

    Rig there (plain (continuous));
    there.run (2.2);
    CHECK (startsWith (there.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 48, 49, 50, 51, 52, 53, 54, 55, 36 }) && there.notes[1].empty());
    CHECK (startsWith (there.columnsC, { 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7, 0 }));

    Rig back (plain (continuousReverse));
    back.run (2.2);
    CHECK (startsWith (back.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 55, 54, 53, 52, 51, 50, 49, 48, 36 }));
    CHECK (startsWith (back.columnsC, { 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2 }));

    Rig turns (plain (alternate));
    turns.run (2.2);
    CHECK (startsWith (turns.notes[0], { 36, 48, 37, 49, 38, 50, 39, 51, 40, 52, 41, 53, 42, 54, 43, 55, 36 }));

    Rig once (plain (single));
    once.run (4.0);
    CHECK (once.notes[0].size() == 16 && ! once.engine.isRunning() && once.out (outTriggers) == 0.0f);
    once.engine.pressStart();
    once.run (0.3);
    CHECK (once.notes[0].size() == 19 && once.notes[0][16] == 36);

    Rig any (plain (randomly));
    any.run (8.0);
    int seen[2] {};
    for (const int n : any.notes[0])
        ++seen[n >= 48];
    CHECK (any.notes[0].size() == 64 && seen[0] > 16 && seen[1] > 16);
}

void steppedModesWaitForStep()
{
    for (const int mode : { stepped, loopReverseStepped })
    {
        Rig r (plain (mode));
        r.run (1.0);
        CHECK (r.notes[0].empty());
        for (int i = 0; i < 9; ++i)
        {
            r.engine.pressStep();
            r.engine.holdStep (true);
            r.run (0.01);
            CHECK (r.out (outTriggers) > 5.0f);
            r.engine.holdStep (false);
            r.run (0.01);
            CHECK (r.out (outTriggers) == 0.0f);
        }
        CHECK (r.notes[0].size() == 9 && r.notes[0][7] == 43 && r.notes[0][8] == (mode == stepped ? 48 : 55));
    }
}

// The makers' way to a shorter sequence: a cable from a step's trigger to RESET TRIG IN. No note of that step is heard.
void aCableShortensIt()
{
    Rig r;
    r.cable (inReset, outStep1 + 5);
    r.run (1.45);
    CHECK (r.notes[0].size() == 12 && startsWith (r.notes[0], { 36, 37, 38, 39, 40, 36, 37, 38, 39, 40, 36, 37 }));

    auto s = plain (alternate);
    Rig two (s);
    two.cable (inReset, outStep1 + 1);
    two.run (0.6);
    CHECK (startsWith (two.notes[0], { 36, 48, 36, 48 }));
}

void voltagesAndTriggers()
{
    auto s = plain();
    s.knobs[rowA] = 1.0f;
    const float wanted[] = { 1.0f, 2.0f, 5.0f, 8.0f };
    for (int range = 0; range < numRanges; ++range)
    {
        s.ranges = { range, range, range };
        Rig r (s);
        r.run (0.01);
        CHECK (r.out (outA) == wanted[range] && r.out (outC) == 0.0f);
    }
    CHECK ([&] { Rig r (s); r.run (0.01); return r.engine.note (0); }() == 36 + 36); // eight volts for hertz: three octaves up from one

    const auto high = [] (float width)
    {
        auto q = plain();
        q.knobs[duty] = width;
        q.triggersAreTen = false;
        Rig r (q);
        int all = 0, second = 0;
        for (int i = 0; i < 96000; ++i)
        {
            r.engine.tick();
            all += r.out (outTriggers) == 5.0f;
            second += r.out (outStep1 + 1) == 5.0f;
        }
        CHECK (std::abs (second - all / 8) <= 8);
        return all / 96000.0;
    };
    CHECK (std::fabs (high (0.1f) - 0.1) < 0.005 && std::fabs (high (0.5f) - 0.5) < 0.005 && std::fabs (high (0.9f) - 0.9) < 0.005);
}

void portamentoGlides()
{
    auto s = plain();
    s.knobs[rowA + 1] = 1.0f;
    s.knobs[portamentoA] = 0.5f;
    Rig r (s);
    r.run (0.125 + 0.05);
    const float some = r.out (outA);
    CHECK (some > 0.4f && some < 1.2f && r.out (outB) == 2.0f * note (13));
    r.run (0.07);
    CHECK (r.out (outA) > some && r.engine.note (0) == -1);
}

void clockAndItsVoltages()
{
    const auto steps = [] (const Settings& s, int input, float volts)
    {
        Rig r (s);
        if (input >= 0)
            r.feed (input, volts);
        r.run (3.0);
        return (int) r.columns.size();
    };
    auto s = plain();
    s.knobs[clockRate] = 60.0f;
    CHECK (std::abs (steps (s, -1, 0.0f) - 12) <= 1 && std::abs (steps (s, inSpeedUp, 1.0f) - 24) <= 1 && std::abs (steps (s, inSpeedDown, 1.0f) - 6) <= 1);
    CHECK (std::abs (steps (s, inSpeed, 0.0f) - 4) <= 1 && std::abs (steps (s, inSpeed, 5.0f) - 100) <= 1);
}

void theAmplifiersAndProcessors()
{
    auto s = plain();
    s.reversed = { false, true };
    Rig r (s, false);
    r.run (0.001);
    CHECK (r.out (outProcessor1) == 0.0f && r.out (outProcessor2) == 15.0f && r.out (outSum) == 0.0f);
    r.feed (inProcessor1, 2.6f);
    r.feed (inProcessor2, 2.6f);
    r.run (0.001);
    CHECK (r.out (outProcessor1) == 15.0f && r.out (outProcessor2) == 0.0f);

    // Hertz for a volt to octaves for a volt and back again, at the knobs' middles.
    for (const float volts : { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f })
    {
        r.feed (inLog, volts);
        r.run (0.001);
        const float octaves = r.out (outLog);
        CHECK (std::fabs (octaves - std::log2 (volts)) < 1.0e-4f);
        r.feed (inAntilog, octaves);
        r.run (0.001);
        CHECK (std::fabs (r.out (outAntilog) - volts) < 1.0e-3f);
    }

    r.s.knobs[addLevel1] = 0.6f;
    r.s.knobs[addLevel2] = 0.2f;
    r.apply();
    r.run (0.001);
    CHECK (std::fabs (r.out (outSum) - 2.0f) < 1.0e-4f); // 3 up, 1 down
    r.feed (inAdd2, 5.0f);
    r.run (0.001);
    CHECK (std::fabs (r.out (outSum) - 4.0f) < 1.0e-4f);
}

void followsTheSong()
{
    for (const int mode : { threeChannel, continuousReverse, alternate, randomly })
        for (const bool shorter : { false, true })
        {
            const auto from = [mode, shorter] (double ppq, double seconds)
            {
                auto s = plain (mode);
                s.source = StepClock::fromSong;
                Rig r (s, false);
                if (shorter && mode != randomly)
                    r.cable (inReset, outStep1 + 5);
                r.engine.setHostTransport (ppq, 120.0, false);
                r.engine.setRunning (true, false);
                r.run (0.01);
                for (int block = 0; block < (int) (seconds * 200.0); ++block)
                {
                    r.engine.setRunning (r.engine.isSwitchedOn(), true);
                    r.engine.setHostTransport (ppq, 120.0, true);
                    r.run (0.005);
                    ppq += 0.01;
                }
                return r.notes[0];
            };
            const auto whole = from (0.0, 5.0), middle = from (5.0, 2.0);
            CHECK (whole.size() == 40 && middle.size() == 16);
            for (size_t i = 0; i < middle.size() && i + 20 < whole.size(); ++i)
                CHECK (middle[i] == whole[i + 20]);
        }
}

// Every control at random for a while.
void survivesAnything()
{
    std::uint32_t seed = 11;
    const auto roll = [&seed] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (double) seed / 4294967296.0; };
    Rig r;
    for (int go = 0; go < 400; ++go)
    {
        for (size_t i = 0; i < r.s.knobs.size(); ++i)
            r.s.knobs[i] = knobSpecs[i].min + (float) roll() * (knobSpecs[i].max - knobSpecs[i].min);
        for (auto& v : r.s.ranges)
            v = (int) (roll() * 4.0);
        r.s.mode = (int) (roll() * 8.0);
        r.s.source = (int) (roll() * 4.0);
        r.s.divider = (int) (roll() * 4.0);
        r.apply();
        if (roll() < 0.2)
            r.engine.pressStart();
        for (int in = 0; in < numInputs; ++in)
            r.feed (in, (float) (roll() * 24.0 - 12.0));
        r.run (0.02);
        for (int o = 0; o < numOutputs; ++o)
            CHECK (std::isfinite (r.out (o)) && std::fabs (r.out (o)) <= 15.0f);
        CHECK (r.engine.column() >= 0 && r.engine.column() < numColumns);
    }
}
} // namespace

int main()
{
    for (auto* test : { everyModeGoesItsWay, steppedModesWaitForStep, aCableShortensIt, voltagesAndTriggers, portamentoGlides, clockAndItsVoltages,
                        theAmplifiersAndProcessors, followsTheSong, survivesAnything })
        test();
    std::printf (failures == 0 ? "All BQ-10 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
