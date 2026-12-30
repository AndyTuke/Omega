// Unit tests for the AB-16's engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/Ab16Engine.h"

#include <Tests/TestSupport.h>

#include <bit>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
using namespace omega::ab16;
constexpr double rate = 96000.0;
constexpr float semitone = 1.0f / 12.0f;
int failures = 0;

// Row A climbs a semitone a step from 0 V, row B from an octave; eight steps a second by its own clock.
Settings plain (int mode = parallel)
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (int i = 0; i < numColumns; ++i)
    {
        s.knobs[(size_t) i] = (float) i / 24.0f;
        s.knobs[(size_t) (numColumns + i)] = (float) (12 + i) / 24.0f;
    }
    s.tempoFromSong = false;
    s.mode = mode;
    return s;
}

struct Rig
{
    Ab16Engine engine;
    Settings s;
    std::vector<int> notes[2], steps; // steps: the first lit step at each pulse out of SYNC OUT
    std::vector<double> lengths;      // of the gates at GATE A, in steps of an eighth of a second
    bool syncWas = false;
    int gateFor = 0;

    explicit Rig (const Settings& settings = plain(), bool start = true) : s (settings)
    {
        engine.prepare (rate);
        apply();
        engine.setRunning (start, true);
    }
    void apply() { engine.setSettings (s); }
    float out (int o) const { return engine.patchBay().readOutput (o); }
    void feed (float volts) { engine.patchBay().setExternal (inSync, true); engine.patchBay().resolveIfChanged(); engine.patchBay().writeExternal (inSync, volts); }
    void run (double seconds)
    {
        for (int n = (int) std::lround (seconds * rate); n > 0; --n)
        {
            const unsigned before[] = { engine.strike (0), engine.strike (1) };
            engine.tick();
            for (int row = 0; row < 2; ++row)
                if (engine.strike (row) != before[row])
                    notes[row].push_back (engine.note (row));
            const bool sync = out (outSync) > 2.0f, gate = out (outGateA) > 5.0f;
            if (sync && ! syncWas)
                steps.push_back (std::countr_zero (engine.litSteps()));
            syncWas = sync;
            if (gate)
                ++gateFor;
            else if (gateFor > 0)
                lengths.push_back (std::exchange (gateFor, 0) / rate * 8.0);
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
bool isNear (float a, float b, float by = 0.001f) { return std::fabs (a - b) < by; }

// Each way through the rows; note 36 is step 1 of row A, 48 step 1 of row B.
void everyModeGoesItsWay()
{
    Rig both;
    both.run (2.2);
    CHECK (both.notes[0].size() == 18 && startsWith (both.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 36 }));
    CHECK (startsWith (both.notes[1], { 48, 49, 50, 51, 52, 53, 54, 55, 48 }));

    Rig zigzag (plain (alternate));
    zigzag.run (2.2);
    CHECK (startsWith (zigzag.notes[0], { 36, 48, 37, 49, 38, 50, 39, 51, 40, 52, 41, 53, 42, 54, 43, 55, 36 }) && zigzag.notes[1].empty());

    Rig line (plain (order));
    line.run (2.2);
    CHECK (startsWith (line.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 48, 49, 50, 51, 52, 53, 54, 55, 36 }) && line.notes[1].empty());

    Rig back (plain (turn)); // the last one plays once, and so does the first
    back.run (2.2);
    CHECK (startsWith (back.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 42, 41, 40, 39, 38, 37, 36, 37 }));
    CHECK (startsWith (back.notes[1], { 48, 49, 50, 51, 52, 53, 54, 55, 54, 53 }));

    for (const int mode : { cvDuty, cvSlide })
    {
        Rig one (plain (mode));
        one.run (1.2);
        CHECK (startsWith (one.notes[0], { 36, 37, 38, 39, 40, 41, 42, 43, 36 }) && one.notes[1].empty());
    }

    for (const auto& [mode, count] : { std::pair { (int) dutyRandom, 8 }, { (int) randomly, 16 } })
    {
        Rig dice (plain (mode));
        dice.run (25.0);
        unsigned seen = 0;
        int asWritten = 0;
        for (size_t i = 0; i < dice.steps.size(); ++i)
        {
            seen |= 1u << dice.steps[i];
            asWritten += dice.steps[i] == (int) i % count;
        }
        CHECK (seen == (1u << count) - 1u && asWritten < (int) dice.steps.size() / 3); // all of them turn up, in no order
        Rig again (plain (mode));
        again.run (25.0);
        CHECK (again.steps == dice.steps); // and the same ones the next time
    }
}

// A single line comes out of both pairs of sockets, each in its own range; side by side each row has its own.
void oneLineReachesBothPairs()
{
    auto s = plain (order);
    s.ranges = { volt1, volts5 };
    s.behaviours = { linear, linear };
    s.knobs[0] = 0.5f;
    Rig r (s);
    r.run (0.03);
    CHECK (isNear (r.out (outCvA), 0.5f) && isNear (r.out (outCvB), 2.5f));
    CHECK (r.out (outGateA) == 10.0f && r.out (outGateB) == 10.0f);
}

void stepsAreLeftOutAndRest()
{
    auto s = plain();
    s.active = 0xffff & ~0b10000010u;  // A2 and A8 are out: row A is six long, row B still eight
    s.gates = 0xffff & ~(1u << 2);     // A3 rests
    Rig r (s);
    r.run (2.2);
    CHECK (startsWith (r.notes[0], { 36, 39, 40, 41, 42, 36, 39 }) && startsWith (r.notes[1], { 48, 49, 50, 51, 52, 53, 54, 55, 48 }));

    Rig rest (s); // while a step rests, the voltage of the last one stands
    rest.run (0.125 + 0.03);
    CHECK (rest.out (outGateA) == 0.0f && isNear (rest.out (outCvA), 0.0f) && isNear (rest.out (outCvB), 13.0f * semitone));

    s = plain();
    s.active = 0;
    Rig none (s);
    none.run (1.0);
    CHECK (none.notes[0].empty() && none.notes[1].empty());

    s = plain (turn);
    s.active = 0xff00 | 0b00011100u; // it turns round at the last one that is in
    Rig turning (s);
    turning.run (1.2);
    CHECK (startsWith (turning.notes[0], { 38, 39, 40, 39, 38, 39 }));
}

void gatesAreAsLongAsTheyAreSet()
{
    auto s = plain();
    s.knobs[duty] = 0.25f;
    Rig r (s);
    r.run (1.1);
    CHECK (! r.lengths.empty());
    for (const double l : r.lengths)
        CHECK (std::fabs (l - 0.25) < 0.01);

    s = plain (cvDuty); // row B's knobs set each one
    for (int i = 0; i < numColumns; ++i)
        s.knobs[(size_t) (numColumns + i)] = (float) i / 7.0f;
    Rig each (s);
    each.run (1.1);
    CHECK (each.lengths.size() >= 8);
    for (size_t i = 0; i < 8 && i < each.lengths.size(); ++i)
        CHECK (std::fabs (each.lengths[i] - (0.05 + 0.9 * (double) i / 7.0)) < 0.01);

    s.gateIsPositive = false;
    Rig down (s);
    down.engine.setRunning (false, true);
    down.run (0.01);
    CHECK (down.out (outGateA) == 10.0f); // at rest it stands high
}

// A step that slides reaches the next one's voltage half a step late; the others jump. In the slide mode row B's knobs say
// how much of the step it takes.
void slidesReachTheNextStep()
{
    auto s = plain();
    s.behaviours = { linear, linear };
    s.knobs[1] = 1.0f; // 0 V, then 2 V, then 2 semitones
    s.slides = 1;
    Rig r (s);
    r.run (0.125 * 1.25);
    CHECK (isNear (r.out (outCvA), 2.0f * 0.25f / 0.49f, 0.02f));
    r.run (0.125 * 0.5);
    CHECK (isNear (r.out (outCvA), 2.0f));
    r.run (0.125 * 0.3);
    CHECK (isNear (r.out (outCvA), 2.0f * semitone)); // step 2 does not slide

    s = plain (cvSlide);
    s.behaviours = { linear, linear };
    s.knobs[1] = 1.0f;
    s.knobs[8] = 1.0f;
    s.knobs[9] = 0.0f;
    Rig whole (s);
    float before = 0.0f, steepest = 0.0f;
    whole.run (0.125);
    for (int i = 0; i < 11; ++i)
    {
        whole.run (0.0113);
        steepest = std::max (steepest, whole.out (outCvA) - before);
        before = whole.out (outCvA);
    }
    CHECK (steepest < 0.25f && before > 1.9f);
    whole.run (0.01);
    CHECK (isNear (whole.out (outCvA), 2.0f * semitone));
}

void rangesScalesAndTranspositionSetTheVolts()
{
    const auto at = [] (float knob, int range, int behaviour, int by, unsigned own = 1u)
    {
        auto s = plain();
        s.knobs[0] = knob;
        s.ranges[0] = range;
        s.behaviours[0] = behaviour;
        s.transpose[0] = by;
        s.scales[2] = own;
        Rig r (s);
        r.run (0.02);
        return r.out (outCvA);
    };
    CHECK (isNear (at (1.0f, volt1, linear, 0), 1.0f) && isNear (at (1.0f, volts2, linear, 0), 2.0f) && isNear (at (1.0f, volts5, linear, 0), 5.0f) && isNear (at (1.0f, hertzPerVolt, linear, 0), 8.0f));
    CHECK (isNear (at (0.02f, volts5, linear, 0), 0.1f) && isNear (at (0.02f, volts5, chroma, 0), semitone));
    CHECK (isNear (at (4.2f * semitone, volt1, minor, 0), 5.0f * semitone) && isNear (at (3.8f * semitone, volt1, minor, 0), 3.0f * semitone));
    CHECK (isNear (at (3.8f * semitone, volt1, major, 0), 4.0f * semitone));
    CHECK (isNear (at (0.4f, volts2, custom1 + 2, 0), 1.0f)); // only the root is in it
    CHECK (isNear (at (0.5f, volts2, chroma, 7), 1.0f + 7.0f * semitone) && isNear (at (0.5f, volts2, chroma, -5), 1.0f - 5.0f * semitone));
    CHECK (isNear (at (0.5f, hertzPerVolt, chroma, 12), 8.0f, 0.01f)); // an octave is twice the volts there
}

// Two pulses' worth of steps, or one; upside down too.
void syncInTakesTheClockOver()
{
    for (const bool up : { true, false })
        for (const int speeds : { (int) sixteenth, numStepLengths + sixteenth })
        {
            auto s = plain();
            s.speeds = speeds;
            s.syncIsPositive = up;
            Rig r (s);
            r.feed (up ? 0.0f : 5.0f);
            r.apply();
            r.run (0.5);
            CHECK (r.notes[0].empty()); // no pulse, no step
            for (int i = 0; i < 8; ++i)
            {
                r.feed (up ? 5.0f : 0.0f);
                r.run (0.02);
                r.feed (up ? 0.0f : 5.0f);
                r.run (0.18);
            }
            const int wanted = speeds < numStepLengths ? 15 : 8; // the first pulse has nothing before it to halve
            CHECK ((int) r.notes[0].size() == wanted);
        }
}

void syncOutMarksEveryStep()
{
    Rig r;
    r.run (1.0);
    CHECK (r.steps.size() == 8);
    int high = 0;
    for (int i = 0; i < 12000; ++i)
    {
        r.engine.tick();
        high += r.out (outSync) == 5.0f;
    }
    CHECK (std::abs (high - 1440) < 5); // 15 ms
}

void keepsItsPlaceInTheSong()
{
    for (int mode = 0; mode < numModes; ++mode)
    {
        auto s = plain (mode);
        s.tempoFromSong = true;
        const auto play = [&s] (double from, double seconds)
        {
            Rig r (s);
            r.run (0.0);
            for (int block = 0; block < (int) std::lround (seconds * 100.0); ++block)
            {
                r.engine.setHostTransport (from + block * 0.02, 120.0, true);
                r.run (0.01);
            }
            return r.notes[0];
        };
        const auto whole = play (0.0, 6.0), late = play (8.0, 2.0); // eight steps a second at 120
        CHECK (whole.size() == 48 && late.size() == 16);
        for (size_t i = 0; i < late.size() && i + 32 < whole.size(); ++i)
            CHECK (whole[i + 32] == late[i]);
    }
}

void stepJumpGoesThereAtOnce()
{
    Rig r (plain (order));
    r.run (0.3); // the third step
    r.engine.jumpTo (12);
    r.run (0.02);
    CHECK (r.notes[0].back() == 52 && r.engine.litSteps() == 1u << 12);
    r.run (0.2);
    CHECK (r.notes[0].back() == 54 || r.notes[0].back() == 53);

    Rig still (plain (order), false);
    still.engine.jumpTo (9);
    still.run (0.3);
    CHECK (still.engine.isSwitchedOn() && startsWith (still.notes[0], { 49, 50, 51 }));

    Rig waiting (plain(), false); // the song stands still: it sounds while the key is down
    waiting.engine.setRunning (true, false);
    waiting.engine.jumpTo (3);
    waiting.run (0.5);
    CHECK (waiting.notes[0] == std::vector { 39 } && waiting.notes[1] == std::vector { 51 } && waiting.out (outGateA) == 10.0f);
    waiting.engine.releaseStep();
    waiting.run (0.1);
    CHECK (waiting.out (outGateA) == 0.0f && waiting.engine.note (0) == -1);
}

void turnsNotesIntoVoltsWhileItStands()
{
    Rig r (plain(), false);
    r.engine.noteOn (0, 60);
    r.engine.noteOn (1, 48);
    r.run (0.01);
    CHECK (isNear (r.out (outCvA), 2.0f) && isNear (r.out (outCvB), 1.0f) && r.out (outGateA) == 10.0f && r.notes[0].empty());
    r.engine.noteOn (0, 72); // the last one pressed counts, and the first again when it is let go
    r.run (0.01);
    CHECK (isNear (r.out (outCvA), 3.0f));
    r.engine.noteOff (0, 72);
    r.run (0.01);
    CHECK (isNear (r.out (outCvA), 2.0f));
    r.engine.noteOff (0, 60);
    r.run (0.01);
    CHECK (r.out (outGateA) == 0.0f && isNear (r.out (outCvA), 2.0f));
    r.engine.setRunning (true, true); // running, it plays its own steps
    r.engine.noteOn (0, 72);
    r.run (0.05);
    CHECK (isNear (r.out (outCvA), 0.0f));
}

// Any settings, changed while it plays: the volts stay within reach, and a step is always lit.
void survivesAnything()
{
    unsigned seed = 7;
    const auto dice = [&seed] (int count) { seed = seed * 1664525u + 1013904223u; return (int) ((seed >> 8) % (unsigned) count); };
    Rig r;
    bool good = true;
    for (int round = 0; round < 2000; ++round)
    {
        auto& s = r.s;
        s.mode = dice (numModes);
        s.speeds = dice (numSpeeds);
        s.active = (unsigned) dice (0x10000);
        s.gates = (unsigned) dice (0x10000);
        s.slides = (unsigned) dice (0x10000);
        s.knobs[(size_t) dice (stepCount)] = (float) dice (101) / 100.0f;
        s.knobs[speed] = (float) (30 + dice (271));
        for (size_t row = 0; row < numRows; ++row)
        {
            s.ranges[row] = dice (numRanges);
            s.behaviours[row] = dice (numBehaviours);
            s.transpose[row] = dice (24) - 12;
        }
        r.apply();
        if (dice (4) == 0)
            r.engine.jumpTo (dice (stepCount));
        if (dice (10) == 0)
            r.engine.pressStart();
        r.run (0.005);
        for (const int o : { (int) outCvA, (int) outCvB })
            good = good && std::isfinite (r.out (o)) && r.out (o) > -1.1f && r.out (o) < 16.1f;
        good = good && (r.engine.litSteps() & 0xffff) != 0 && r.engine.litSteps() < 0x10000;
    }
    CHECK (good);
}
} // namespace

int main()
{
    everyModeGoesItsWay();
    oneLineReachesBothPairs();
    stepsAreLeftOutAndRest();
    gatesAreAsLongAsTheyAreSet();
    slidesReachTheNextStep();
    rangesScalesAndTranspositionSetTheVolts();
    syncInTakesTheClockOver();
    syncOutMarksEveryStep();
    keepsItsPlaceInTheSong();
    stepJumpGoesThereAtOnce();
    turnsNotesIntoVoltsWhileItStands();
    survivesAnything();
    std::printf (failures == 0 ? "All AB-16 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
