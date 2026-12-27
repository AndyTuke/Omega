// Unit tests for the 1601's engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/Seq1601Engine.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
using namespace omega::seq1601;
constexpr double rate = 96000.0;
int failures = 0;

Settings plain()
{
    Settings s;
    for (size_t i = 0; i < s.sliders.size(); ++i)
        s.sliders[i] = i < numSteps ? (float) i / 24.0f : sliderSpecs[i].defaultValue; // a semitone more each step
    s.gates.fill (bus1);
    s.source = fromClock;
    return s;
}

struct Rig
{
    Seq1601Engine engine;
    Settings s;
    std::vector<int> visited, second, notes;
    std::vector<int> when;
    int now = 0;

    explicit Rig (const Settings& settings = plain(), bool start = true) : s (settings)
    {
        engine.prepare (rate);
        apply();
        engine.setRunning (start, true);
    }
    void apply() { engine.setSettings (s); }
    float out (int o) const { return engine.patchBay().readOutput (o); }
    void feed (int in, float volts) { engine.patchBay().setExternal (in, true); engine.patchBay().resolveIfChanged(); engine.patchBay().writeExternal (in, volts); }
    void run (double seconds)
    {
        for (int n = (int) std::lround (seconds * rate); n > 0; --n, ++now)
        {
            const auto strikes = engine.strike (0);
            const bool wasHigh = high;
            engine.tick();
            high = engine.clockIsHigh();
            if (high && ! wasHigh)
            {
                visited.push_back (engine.position (0));
                second.push_back (engine.position (1));
                when.push_back (now);
            }
            if (engine.strike (0) != strikes)
                notes.push_back (engine.note (0));
        }
    }
    bool high = false;
};

void runsThroughSixteenStepsInTime()
{
    Rig r;
    r.run (2.2); // 120 beats a minute, four steps to a beat: eight a second
    CHECK (r.visited.size() == 18);
    for (size_t i = 0; i < r.visited.size(); ++i)
    {
        CHECK (r.visited[i] == (int) i % 16 && r.notes[i] == 36 + (int) i % 16);
        CHECK (std::abs (r.when[i] - (int) i * 12000) <= 2);
    }
    CHECK (r.out (outSeqB) == 0.0f);
}

void twoRowsOfEight()
{
    auto s = plain();
    s.rows = twoEights;
    Rig r (s);
    r.run (1.15);
    CHECK (r.visited.size() == 10);
    for (size_t i = 0; i < r.visited.size(); ++i)
        CHECK (r.visited[i] == (int) i % 8 && r.second[i] == (int) i % 8);
    CHECK (std::fabs (r.out (outQuantB) - 9.0f / 12.0f) < 1.0e-4f && r.engine.note (0) != r.engine.note (1)); // step 10 of row B
}

// The clock at its narrowest and widest, and driven by gate bus 1, as it is without a cable.
void theClockCanBeDriven()
{
    auto s = plain();
    const auto high = [] (const Settings& settings, float pwm)
    {
        Rig r (settings);
        r.feed (inPwm, pwm);
        int n = 0;
        for (int i = 0; i < 96000; ++i)
        {
            r.engine.tick();
            n += r.out (outClock) > 5.0f;
        }
        return n / 96000.0;
    };
    CHECK (std::fabs (high (s, 0.0f) - 0.5) < 0.01 && std::fabs (high (s, 3.0f) - 0.8) < 0.01 && std::fabs (high (s, 10.0f) - 0.95) < 0.01);

    s.sliders[clockFm] = 1.0f;
    s.gates = {};
    s.gates[0] = bus1; // only the first step is quick: a quarter as long
    Rig r (s);
    r.run (2.0);
    CHECK (std::abs (r.when[1] - r.when[0] - 3000) <= 4 && std::abs (r.when[2] - r.when[1] - 12000) <= 4);
}

void busThreeSkipsAndResets()
{
    auto s = plain();
    s.gates[2] = s.gates[3] = s.gates[5] = bus3;
    s.busThree = busSkips;
    Rig r (s);
    r.run (1.9);
    const int skipped[] = { 0, 1, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 4 };
    CHECK (r.visited.size() == 16);
    for (size_t i = 0; i < std::min<size_t> (16, r.visited.size()); ++i)
        CHECK (r.visited[i] == skipped[i]);

    s.busThree = busResets; // each row for itself, so they part
    s.rows = twoEights;
    s.gates.fill (bus1);
    s.gates[3] = s.gates[8 + 5] = bus3;
    Rig two (s);
    two.run (2.0);
    for (size_t i = 0; i < two.visited.size(); ++i)
        CHECK (two.visited[i] == (int) i % 3 && two.second[i] == (int) i % 5);

    s.gates.fill (bus3); // nowhere to go: it stays, and does not hang
    for (const int action : { busSkips, busResets })
    {
        s.busThree = action;
        Rig none (s);
        none.run (1.0);
        CHECK (none.engine.position (0) == 0);
    }
}

void gatesAndNotes()
{
    auto s = plain();
    s.gates[1] = bus2;
    s.gates[2] = bus3;
    Rig r (s);
    int highs[3] {};
    for (int i = 0; i < 36000; ++i) // three steps
    {
        r.engine.tick();
        const int step = i / 12000;
        for (int b = 0; b < 3; ++b)
            highs[b] += r.out (outBus1 + b) > 5.0f && b == step;
    }
    for (const int h : highs)
        CHECK (h > 11990);
    Rig n (s);
    n.run (0.6);
    CHECK (n.notes.size() == 3 && n.notes[0] == 36 && n.notes[1] == 39); // steps 2 and 3 are off bus 1

    n.engine.setRunning (false, true);
    n.run (0.01);
    CHECK (n.out (outBus1) == 0.0f && n.out (outClockedGate) == 0.0f && n.engine.note (0) == -1); // stopped, nothing hangs
}

void quantizesAndTransposes()
{
    auto s = plain();
    s.sliders[0] = 0.51f; // 12.24 semitones
    Rig r (s);
    r.run (0.001);
    CHECK (std::fabs (r.out (outQuantA) - 1.0f) < 1.0e-5f && std::fabs (r.out (outSeqA) - 2.55f) < 1.0e-4f);
    r.feed (inCv, 5.0f / 12.0f);
    r.run (0.001);
    CHECK (std::fabs (r.out (outQuantA) - 17.0f / 12.0f) < 1.0e-5f && r.engine.note (0) == 53);
    r.feed (inA, 9.0f); // from outside, held within two octaves
    r.run (0.001);
    CHECK (std::fabs (r.out (outQuantA) - 2.0f - 5.0f / 12.0f) < 1.0e-5f);
}

void theSocketsAndButtonsWork()
{
    Rig r (plain(), false);
    r.run (0.3);
    CHECK (r.visited.empty() && r.engine.position (0) == 0);
    for (int i = 0; i < 3; ++i)
        r.engine.pressStep(), r.engine.holdStep (true), r.run (0.01);
    CHECK (r.engine.position (0) == 2 && r.out (outClockedGate) > 5.0f && r.notes.size() == 3); // the first press plays step 1
    r.engine.holdStep (false);
    r.run (0.01);
    CHECK (r.out (outClockedGate) == 0.0f);
    r.engine.pressReset();
    r.run (0.01);
    CHECK (r.engine.position (0) == 0);

    const auto pulse = [&r] (int in) { r.feed (in, 5.0f); r.run (0.01); r.feed (in, 0.0f); r.run (0.01); };
    pulse (inStart);
    CHECK (r.engine.isRunning() && r.visited.size() == 1);
    pulse (inStop);
    CHECK (! r.engine.isRunning());
    pulse (inStartStop);
    CHECK (r.engine.isRunning());
    pulse (inStartStop);
    CHECK (! r.engine.isRunning());

    r.s.startIsGate = true;
    r.apply();
    r.feed (inStart, 5.0f);
    r.run (0.1);
    CHECK (r.engine.isRunning());
    r.feed (inStart, 0.0f);
    r.run (0.1);
    CHECK (! r.engine.isRunning());
    r.s.startHeld = true;
    r.apply();
    r.run (0.01);
    CHECK (r.engine.isRunning());

    r.engine.setPedal (true);
    r.feed (inMultiple, 3.0f);
    r.run (0.01);
    CHECK (r.out (outMidiSwitch) > 5.0f && r.out (outMultiple1) == 3.0f && r.out (outMultiple3) == 3.0f);
}

void followsPulses()
{
    // Pulses at SYNC IN, for each setting of SYNC DIVIDER: eight steps in a second.
    const struct { int divider; double pulses; } rates[] = { { perStep, 8.0 }, { perQuarter2, 4.0 }, { perQuarter24, 48.0 }, { perQuarter48, 96.0 } };
    for (const auto& q : rates)
    {
        auto s = plain();
        s.source = fromTrigger;
        s.divider = q.divider;
        Rig r (s);
        r.feed (inSync, 0.0f);
        const int period = (int) std::lround (rate / q.pulses);
        for (int i = 0; i < (int) (2.0 * rate); ++i)
        {
            r.engine.patchBay().writeExternal (inSync, i % period < period / 2 ? 5.0f : 0.0f);
            r.run (1.0 / rate);
        }
        CHECK (std::abs ((int) r.visited.size() - 16) <= 1);
        if (std::abs ((int) r.visited.size() - 16) > 1)
            std::printf ("  divider %d: %d steps\n", q.divider, (int) r.visited.size());
    }

    // Its own SYNC OUT drives another in step.
    for (const int divider : { perStep, perQuarter2, perQuarter24, perQuarter48 })
    {
        auto s = plain();
        s.divider = divider;
        Rig master (s);
        s.source = fromTrigger;
        Rig slave (s);
        slave.feed (inSync, 0.0f);
        for (int i = 0; i < (int) (2.0 * rate); ++i)
        {
            master.run (1.0 / rate);
            slave.engine.patchBay().writeExternal (inSync, master.out (outSync));
            slave.run (1.0 / rate);
        }
        CHECK (std::abs ((int) master.visited.size() - (int) slave.visited.size()) <= 1);
    }
}

void followsMidiClock()
{
    auto s = plain();
    s.source = fromMidi;
    Rig r (s);
    r.run (0.5);
    CHECK (r.visited.empty());
    for (int i = 0; i < 96; ++i) // four beats
    {
        r.engine.midiClockPulse();
        r.run (1.0 / 48.0);
    }
    CHECK (r.visited.size() == 16);
}

void followsTheSong()
{
    for (const bool random : { false, true })
    {
        auto s = plain();
        s.source = fromSong;
        s.random = random;
        s.busThree = busSkips;
        s.gates[4] = bus3; // fifteen steps
        const auto from = [&s] (double ppq, double seconds)
        {
            Rig r (s, false);
            r.engine.setHostTransport (ppq, 120.0, false);
            r.engine.setRunning (true, false);
            r.run (0.01);
            CHECK (r.visited.empty());
            for (int block = 0; block < (int) (seconds * 200.0); ++block)
            {
                r.engine.setRunning (r.engine.isSwitchedOn(), true);
                r.engine.setHostTransport (ppq, 120.0, true);
                r.run (0.005);
                ppq += 0.01;
            }
            return r.visited;
        };
        const auto whole = from (0.0, 5.0), middle = from (5.0, 2.0);
        CHECK (whole.size() == 40 && middle.size() == 16);
        for (size_t i = 0; i < middle.size() && i + 20 < whole.size(); ++i)
            CHECK (middle[i] == whole[i + 20]);
        if (! random)
            CHECK (whole[0] == 0 && whole[4] == 5 && whole[15] == 0);
        else
            CHECK (whole[0] != whole[1] || whole[1] != whole[2] || whole[2] != whole[3]);
    }
}

// Every control at random for a while: volts within bounds, places on the panel, no notes left when it stops.
void survivesAnything()
{
    std::uint32_t seed = 7;
    const auto roll = [&seed] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (double) seed / 4294967296.0; };
    Rig r;
    for (int go = 0; go < 400; ++go)
    {
        for (auto& v : r.s.sliders)
            v = (float) roll();
        r.s.sliders[clockRate] = 30.0f + 270.0f * (float) roll();
        for (auto& g : r.s.gates)
            g = (int) (roll() * 3.0);
        r.s.rows = roll() < 0.5;
        r.s.random = roll() < 0.3;
        r.s.busThree = (int) (roll() * 3.0);
        r.s.source = (int) (roll() * 4.0);
        r.s.divider = (int) (roll() * 4.0);
        r.s.startIsGate = roll() < 0.2;
        r.s.startHeld = roll() < 0.5;
        r.apply();
        for (int in = 0; in < numInputs; ++in)
            r.feed (in, (float) (roll() * 24.0 - 12.0));
        r.run (0.02);
        for (int o = 0; o < numOutputs; ++o)
            CHECK (std::isfinite (r.out (o)) && std::fabs (r.out (o)) <= 14.1f);
        CHECK (r.engine.position (0) >= 0 && r.engine.position (0) < 16 && r.engine.position (1) >= 0 && r.engine.position (1) < 8);
    }
}
} // namespace

int main()
{
    for (auto* test : { runsThroughSixteenStepsInTime, twoRowsOfEight, theClockCanBeDriven, busThreeSkipsAndResets, gatesAndNotes, quantizesAndTransposes,
                        theSocketsAndButtonsWork, followsPulses, followsMidiClock, followsTheSong, survivesAnything })
        test();
    std::printf (failures == 0 ? "All 1601 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
