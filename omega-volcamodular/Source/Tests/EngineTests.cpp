// Unit tests for the Volca Modular's modules, the way they are joined, its scales and its sequencer. Plain executable, run by CTest.

#include "Audio/VolcaModularEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace
{
int failures = 0;
using namespace omega;
using namespace omega::volcamodular;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double engineRate = rate) : sampleRate (engineRate), engine (std::make_unique<VolcaModularEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.steps.run = settings.steps.hostSync = false;
        update();
    }
    // Before anything is heard the knobs are at once where they are put.
    void update()
    {
        if (! isHeard)
            engine->prepare (sampleRate);
        engine->setSettings (settings);
        if (! isHeard)
            engine->prepare (sampleRate);
    }
    // A cable from an output to an input, by their names.
    void patch (const char* input, const char* output)
    {
        auto& bay = engine->patchBay();
        const int in = bay.findInput (input), out = bay.findOutput (output);
        CHECK (in >= 0 && out >= 0);
        bay.setCable (in, PatchBay::sourceOfOutput (out) + 1);
        bay.resolveIfChanged();
    }
    // What an output does while the engine plays.
    std::vector<float> watch (const char* output, int samples)
    {
        isHeard = true;
        std::vector<float> out ((size_t) samples);
        const int which = engine->patchBay().findOutput (output);
        for (auto& s : out)
        {
            engine->tick();
            s = engine->patchBay().readOutput (which);
        }
        return out;
    }
    std::vector<float> play (int samples)
    {
        isHeard = true;
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    double sampleRate;
    bool isHeard = false;
    std::unique_ptr<VolcaModularEngine> engine;
    Settings settings;
};

float peakOf (const std::vector<float>& s, size_t from = 0)
{
    float m = 0.0f;
    for (size_t i = from; i < s.size(); ++i)
        m = std::max (m, std::fabs (s[i]));
    return m;
}
double rms (const std::vector<float>& s, size_t from, size_t count)
{
    double sum = 0.0;
    for (size_t i = from; i < from + count; ++i)
        sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) count);
}

// The pitch, from the shift at which the sound is most like itself.
double pitchOf (const std::vector<float>& s, size_t from, double low, double high, double sampleRate = rate)
{
    const int window = (int) (0.1 * sampleRate);
    double best = -1.0e9, at = 0.0;
    std::vector<double> like;
    const int first = (int) (sampleRate / high), last = (int) (sampleRate / low);
    for (int lag = first; lag <= last; ++lag)
    {
        double sum = 0.0;
        for (int i = 0; i < window; ++i)
            sum += (double) s[from + (size_t) i] * s[from + (size_t) (i + lag)];
        like.push_back (sum);
        if (sum > best) { best = sum; at = lag; }
    }
    const int i = (int) at - first;
    if (i > 0 && i + 1 < (int) like.size())
        at += 0.5 * (like[(size_t) i - 1] - like[(size_t) i + 1]) / (like[(size_t) i - 1] - 2.0 * like[(size_t) i] + like[(size_t) i + 1]);
    return sampleRate / at;
}
bool near (double a, double b, double cents) { return std::fabs (1200.0 * std::log2 (a / b)) < cents; }

// ---- The source

double hertz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }

void theSourceIsInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const int note : { 36, 57, 72 })
        {
            Rig r (sampleRate);
            r.settings.knobs[fold] = 0.0f;
            r.update();
            r.engine->noteOn (note, 100);
            CHECK (near (pitchOf (r.watch ("carrier", (int) (0.3 * sampleRate)), 4800, hertz (note) * 0.8, hertz (note) * 1.25, sampleRate), hertz (note), 6.0));
        }
    const auto heard = [] (auto&& change, double like = 220.0)
    {
        Rig r;
        r.settings.knobs[fold] = 0.0f;
        change (r.settings);
        r.update();
        r.engine->noteOn (57, 100);
        return pitchOf (r.watch ("carrier", 30000), 4800, like * 0.8, like * 1.25);
    };
    CHECK (near (heard ([] (Settings& s) { s.octave = 1; }, 440.0), 440.0, 6.0) && near (heard ([] (Settings& s) { s.octave = -1; }, 110.0), 110.0, 6.0));
    CHECK (near (heard ([] (Settings& s) { s.knobs[tuning] = 50.0f; }), 220.0 * std::exp2 (50.0 / 1200.0), 4.0));
    CHECK (near (heard ([] (Settings& s) { s.cents[9] = -100.0f; }), hertz (56), 6.0) && near (heard ([] (Settings& s) { s.cents[8] = -100.0f; }), 220.0, 6.0)); // an A's own tuning, not a G sharp's
}

void theModulatorHasItsRatio()
{
    for (const float wanted : { 0.25f, 0.5f, 1.0f, 2.0f, 3.0f, 4.0f })
    {
        CHECK (std::fabs (ratioOf (knobOfRatio (wanted)) - wanted) < 1.0e-4f);
        Rig r;
        r.settings.knobs[ratio] = knobOfRatio (wanted);
        r.update();
        r.engine->noteOn (57, 100);
        const double hz = 220.0 * (double) wanted;
        CHECK (near (pitchOf (r.watch ("modulator", 40000), 4800, hz * 0.8, hz * 1.25), hz, 6.0));
    }
}

double brightness (const std::vector<float>& s, double sampleRate = rate) // what is above 2 kHz, beside it all
{
    tests::ClickFilter filter (sampleRate);
    double high = 0.0, all = 1.0e-12;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const double h = filter.process (s[i]);
        if (i > 4800)
        {
            high += h * h;
            all += (double) s[i] * s[i];
        }
    }
    return std::sqrt (high / all);
}

void foldingAndBendingMakeItBrighter()
{
    const auto play = [] (float foldKnob, float modKnob)
    {
        Rig r;
        r.settings.knobs[fold] = foldKnob;
        r.settings.knobs[modulation] = modKnob;
        r.update();
        r.engine->noteOn (45, 100);
        return r.watch ("carrier", 48000);
    };
    const auto plain = play (0.0f, 0.0f), folded = play (0.8f, 0.0f), bent = play (0.0f, 0.7f);
    std::printf ("  above 2 kHz: plain %.4f, folded %.4f, bent %.4f\n", brightness (plain), brightness (folded), brightness (bent));
    CHECK (brightness (folded) > 4.0 * brightness (plain) && brightness (bent) > 4.0 * brightness (plain));
    CHECK (peakOf (folded) < 5.6f && peakOf (bent) < 5.6f && peakOf (folded) > 4.5f);
}

// ---- The functions

void theFirstFunctionHolds()
{
    Rig r;
    r.settings.knobs[attack] = 0.6f;
    r.settings.knobs[release] = 0.5f;
    r.update();
    const auto rises = (size_t) (attackSeconds (0.6f) * rate), falls = (size_t) (releaseSeconds (0.5f) * rate);
    r.engine->noteOn (60, 100);
    const auto up = r.watch ("ahrOut", (int) (2 * rises));
    CHECK (std::fabs (up[rises / 2] - 2.5f) < 0.1f && up[rises + 20] > 4.99f && up.back() > 4.99f);
    r.engine->noteOff (60);
    int ends = 0;
    std::vector<float> down;
    bool wasHigh = false;
    size_t endsAt = 0;
    for (size_t i = 0; i < 2 * falls; ++i)
    {
        r.engine->tick();
        down.push_back (r.engine->patchBay().readOutput (outHold));
        CHECK (std::fabs (down.back() + r.engine->patchBay().readOutput (outHoldInverted)) < 1.0e-5f);
        const bool high = r.engine->patchBay().readOutput (outHoldEnd) > 2.5f;
        if (high && ! wasHigh)
        {
            ++ends;
            endsAt = i;
        }
        wasHigh = high;
    }
    CHECK (ends == 1 && endsAt > falls * 9 / 10 && endsAt < falls * 11 / 10 && down[falls / 2] < 1.5f && down.back() == 0.0f);
}

void theSecondGoesRoundByItself()
{
    Rig r;
    r.settings.knobs[riseTime] = 0.3f;
    r.settings.knobs[shape] = 0.25f;
    r.update();
    CHECK (peakOf (r.watch ("riseOut", 9600)) == 0.0f); // nothing starts it
    r.patch ("trigger", "riseEnd");
    const auto s = r.watch ("riseOut", (int) rate);
    int tops = 0;
    size_t lastTop = 0, gap = 0;
    for (size_t i = 1; i + 1 < s.size(); ++i)
        if (s[i] > 4.9f && s[i - 1] <= 4.9f)
        {
            ++tops;
            gap = i - lastTop;
            lastTop = i;
        }
    const double wanted = cycleSeconds (0.3f) * rate;
    std::printf ("  round by itself: %d tops in a second, %zu samples apart for %.0f\n", tops, gap, wanted);
    CHECK (tops > 10 && std::fabs ((double) gap - wanted) < 0.03 * wanted);

    // SHAPE: how soon it is at its top.
    const auto top = [] (float shapeKnob)
    {
        Rig q;
        q.settings.knobs[riseTime] = 0.5f;
        q.settings.knobs[shape] = shapeKnob;
        q.update();
        q.patch ("trigger", "gateOut");
        q.engine->noteOn (60, 100);
        const auto w = q.watch ("riseOut", (int) (1.2 * cycleSeconds (0.5f) * rate));
        return (double) (std::max_element (w.begin(), w.end()) - w.begin()) / (cycleSeconds (0.5f) * rate);
    };
    CHECK (top (0.0f) < 0.03 && std::fabs (top (0.5f) - 0.5) < 0.03 && top (1.0f) > 0.95);
}

// ---- The other modules

void theGatesOpenTheSound()
{
    const auto play = [] (float cutoffKnob, bool isOpen)
    {
        Rig r;
        r.settings.knobs[cutoffOne] = cutoffKnob;
        r.settings.knobs[fold] = 0.7f;
        r.update();
        if (isOpen)
            r.engine->noteOn (45, 100);
        return r.watch ("lpg1Out", 48000);
    };
    const auto wide = play (1.0f, true), narrow = play (0.2f, true);
    CHECK (peakOf (play (1.0f, false)) < 1.0e-4f && peakOf (wide) > 2.0f && brightness (narrow) < 0.2 * brightness (wide));
    // Half open is duller as well as quieter.
    Rig r;
    r.settings.knobs[fold] = 0.7f;
    r.settings.knobs[cutoffOne] = 1.0f;
    r.settings.knobs[scaling] = 0.25f; // the sum's a is empty and its b 5 V: a steady 1.25 V
    r.update();
    r.patch ("lpg1Level", "sum");
    const auto half = r.watch ("lpg1Out", 48000);
    CHECK (peakOf (half) > 0.05f && peakOf (half) < 0.5f * peakOf (wide) && brightness (half) < 0.7 * brightness (wide));
}

void theSumsAddUp()
{
    for (const float c : { 0.0f, 0.4f, 1.0f })
    {
        Rig r;
        r.settings.knobs[scaling] = c;
        r.update();
        r.patch ("a", "pitchOut");
        r.engine->noteOn (48, 100); // -1 V
        CHECK (std::fabs (r.watch ("sum", 200).back() - (-1.0f + 5.0f * c)) < 1.0e-3f && std::fabs (r.watch ("difference", 200).back() - (-1.0f - 5.0f * c)) < 1.0e-3f);
    }
    Rig r;
    r.patch ("split1", "pitchOut");
    r.engine->noteOn (72, 100);
    CHECK (std::fabs (r.watch ("split1a", 10).back() - 1.0f) < 1.0e-4f && std::fabs (r.watch ("split1b", 10).back() - 1.0f) < 1.0e-4f && r.watch ("split2a", 10).back() == 0.0f);
}

void theWoggleHolds()
{
    Rig r;
    r.settings.knobs[riseTime] = 0.45f;
    r.update();
    r.patch ("trigger", "riseEnd");
    r.patch ("hold", "riseEnd");
    int changes = 0;
    float before = 0.0f, low = 0.0f, high = 0.0f, fastest = 0.0f, smoothBefore = 0.0f;
    for (int i = 0; i < 4 * (int) rate; ++i)
    {
        r.engine->tick();
        const float s = r.engine->steppedVolts(), g = r.engine->smoothVolts();
        changes += s != before ? 1 : 0;
        before = s;
        fastest = std::max (fastest, std::fabs (g - smoothBefore));
        smoothBefore = g;
        low = std::min (low, s);
        high = std::max (high, s);
    }
    const double wanted = 4.0 / cycleSeconds (0.45f);
    std::printf ("  woggle: %d values where %.0f triggers come, from %.1f to %.1f V\n", changes, wanted, (double) low, (double) high);
    CHECK (std::fabs (changes - wanted) < 0.05 * wanted + 2.0 && low < -1.5f && high > 1.5f && low >= -5.0f && high <= 5.0f && fastest < 0.05f);
}

void theRoomGoesOn()
{
    const auto tail = [] (float amount)
    {
        Rig r;
        r.settings.knobs[space] = amount;
        r.settings.knobs[release] = 0.0f;
        r.update();
        r.engine->noteOn (57, 100);
        r.play (24000);
        r.engine->noteOff (57);
        return rms (r.play (24000), 4800, 9600);
    };
    const auto during = [] (float amount)
    {
        Rig r;
        r.settings.knobs[space] = amount;
        r.update();
        r.engine->noteOn (57, 100);
        return rms (r.play (24000), 12000, 9600);
    };
    std::printf ("  the room: a note %.3f dry, %.3f in it; 50 ms after it %.5f, without %.5f\n", during (0.0f), during (1.0f), tail (1.0f), tail (0.0f));
    CHECK (during (1.0f) < 2.0 * during (0.0f) && during (1.0f) > 0.3 * during (0.0f));
    CHECK (tail (1.0f) > 0.003 && tail (0.0f) < 1.0e-4);
}

// ---- The keys

void theKeysHaveScales()
{
    CHECK (noteOfScaleKey (0, 3, 0) == 33 && noteOfScaleKey (0, 7, 15) == 48); // no scale: up by semitones from A1
    const int major[16] = { 31, 33, 35, 36, 38, 40, 41, 43, 45, 47, 48, 50, 52, 53, 55, 57 }; // C on the fourth key
    for (int k = 0; k < 16; ++k)
    {
        CHECK (noteOfScaleKey (2, 3, k) == major[k]);
        CHECK (noteOfScaleKey (reverseScale, 3, k) == 36 + 3 - k);
    }
    for (int s = 0; s < numKeyScales; ++s)
        for (int t = 0; t < 12; ++t)
            CHECK (s == 0 || noteOfScaleKey (s, t, tonicKey) == lowestTonic + t);
}

// ---- The sequencer

// The steps a second of play comes to, from the pitches at its pin: the steps are a run of semitones.
std::vector<int> stepsHeard (StepOrder order, int length, int howMany, std::initializer_list<int> leftOut = {})
{
    Rig r;
    auto& steps = r.engine->sequencer();
    steps.setLength (0, length);
    for (int i = 0; i < length; ++i)
    {
        StepNote n;
        n.note = 36 + i;
        n.velocity = 100;
        r.engine->notes().setNote (0, 0, i, n);
        steps.setHit (0, 0, i, true);
    }
    for (const int s : leftOut)
        steps.setSkipped (0, s, true);
    r.settings.steps.run = true;
    r.settings.steps.order = order;
    r.settings.knobs[tempo] = 240.0f;
    r.engine->setSettings (r.settings);
    std::vector<int> out;
    bool wasHigh = false;
    for (int i = 0; i < 2 * (int) rate * howMany && (int) out.size() < howMany; ++i)
    {
        r.engine->tick();
        const bool high = r.engine->patchBay().readOutput (outGate) > 2.5f;
        if (high && ! wasHigh)
            out.push_back ((int) std::lround (12.0f * r.engine->patchBay().readOutput (outPitch)) + 24);
        wasHigh = high;
    }
    return out;
}

void stepsComeInOrder()
{
    CHECK ((stepsHeard (StepOrder::forward, 4, 9) == std::vector { 0, 1, 2, 3, 0, 1, 2, 3, 0 }));
    CHECK ((stepsHeard (StepOrder::bounce, 4, 12) == std::vector { 0, 1, 2, 3, 3, 2, 1, 0, 0, 1, 2, 3 }));
    CHECK ((stepsHeard (StepOrder::bounce, 5, 8, { 1 }) == std::vector { 0, 2, 3, 4, 4, 3, 2, 0 }));
    const auto wandering = stepsHeard (StepOrder::wander, 64, 60);
    std::array<int, 4> kinds {};
    for (size_t i = 1; i < wandering.size(); ++i)
    {
        const int by = (wandering[i] - wandering[i - 1] + 65) % 64; // 0: one back
        CHECK (by >= 0 && by <= 3);
        ++kinds[(size_t) std::clamp (by, 0, 3)];
    }
    std::printf ("  wandering: %d back, %d again, %d on, %d on by two\n", kinds[0], kinds[1], kinds[2], kinds[3]);
    for (const int k : kinds)
        CHECK (k > 0);
}

void gatesCount()
{
    Rig r;
    auto& steps = r.engine->sequencer();
    for (int i = 0; i < 16; ++i)
    {
        StepNote n;
        n.note = 48;
        n.velocity = 100;
        r.engine->notes().setNote (0, 0, i, n);
        steps.setHit (0, 0, i, i % 4 != 3);
    }
    r.settings.steps.run = true;
    r.settings.longGates = true;
    r.engine->setSettings (r.settings);
    std::array<int, 4> counts {};
    std::array<bool, 4> was {};
    const auto measure = [&] (int samples)
    {
        int up = 0;
        for (int i = 0; i < samples; ++i)
        {
            r.engine->tick();
            const int outs[] = { outGate, outHalf, outThird, outFourth };
            for (size_t o = 0; o < was.size(); ++o)
            {
                const bool high = r.engine->patchBay().readOutput (outs[o]) > 2.5f;
                counts[o] += high && ! was[o] ? 1 : 0;
                was[o] = high;
                up += o == 0 && high ? 1 : 0;
            }
        }
        return up;
    };
    const int all = (int) (4.0 * rate), longOnes = measure (all); // 32 steps of 120 to the minute
    std::printf ("  gates %d, /2 %d, /3 %d, /4 %d\n", counts[0], counts[1], counts[2], counts[3]);
    CHECK (counts[0] == 24 && counts[1] == 12 && counts[2] == 8 && counts[3] == 6);
    r.settings.longGates = false;
    r.engine->setSettings (r.settings);
    CHECK (measure (all) < longOnes / 3);
}

void aVoltageMovesTheTempo()
{
    const auto gates = [] (bool isCabled)
    {
        Rig r;
        for (int i = 0; i < 16; ++i)
        {
            StepNote n;
            n.note = 48;
            n.velocity = 100;
            r.engine->notes().setNote (0, 0, i, n);
            r.engine->sequencer().setHit (0, 0, i, true);
        }
        r.settings.steps.run = true;
        r.settings.knobs[scaling] = 1.0f;
        if (isCabled)
            r.patch ("clock", "sum");
        r.engine->setSettings (r.settings);
        int n = 0;
        float before = 0.0f;
        for (const float v : r.watch ("gateOut", (int) (15 * rate)))
        {
            n += v > 2.5f && before <= 2.5f ? 1 : 0;
            before = v;
        }
        return n;
    };
    const int plain = gates (false), pushed = gates (true);
    std::printf ("  steps in 15 seconds: %d, and %d with 5 V at the clock's pin\n", plain, pushed);
    CHECK (std::abs (plain - 120) <= 1 && std::abs (pushed - 140) <= 1); // 120 and 140 to the minute
}

void knobsAreRecorded()
{
    Rig r;
    r.engine->motionSequencer().motion().setMove (0, 0, cutoffOne, 2, motionOf (0.1f));
    r.engine->sequencer().setLength (0, 4);
    r.settings.steps.run = true;
    r.settings.knobs[fold] = 0.8f;
    for (int i = 0; i < 4; ++i)
    {
        StepNote n;
        n.note = 45;
        n.velocity = 100;
        n.length = StepNote::partsOfStep;
        r.engine->notes().setNote (0, 0, i, n);
        r.engine->sequencer().setHit (0, 0, i, true);
    }
    r.engine->setSettings (r.settings);
    const auto s = r.watch ("lpg1Out", 48000);
    const auto part = [&] (size_t step) { return std::vector<float> (s.begin() + (std::ptrdiff_t) (step * 12000), s.begin() + (std::ptrdiff_t) (step * 12000 + 11000)); };
    CHECK (brightness (part (2)) < 0.3 * brightness (part (1)));
}

// ---- Clicks and bounds

double clickOf (Rig& r, const std::function<void (int)>& happens)
{
    int n = 0;
    return tests::retriggerClickDb (rate, [&] { r.isHeard = true; return (double) r.engine->tick(); }, [&] { happens (n++); });
}

void nothingClicks()
{
    const auto dark = [] (Rig& r)
    {
        r.settings.knobs[fold] = 0.0f;
        r.settings.knobs[space] = 0.0f;
        r.settings.knobs[cutoffOne] = 0.3f;
        r.settings.knobs[release] = 0.6f;
        r.update();
    };
    {
        Rig r;
        dark (r);
        const double click = clickOf (r, [&] (int n) { if (n > 0) r.engine->noteOff (36); r.engine->noteOn (36, 100); });
        std::printf ("  a new note over an old one: %.1f dB\n", click);
        CHECK (click < -45.0);
    }
    for (int k = 0; k < numKnobs; ++k)
    {
        if (k == tempo)
            continue;
        Rig r;
        dark (r);
        r.engine->noteOn (36, 100);
        const auto& spec = knobSpecs[k];
        const float most = k == fold || k == modulation ? 0.15f : k == cutoffOne ? 0.5f : spec.max; // more would be bright by itself
        const double click = clickOf (r, [&] (int n) { r.settings.knobs[(size_t) k] = n % 2 == 0 ? spec.min : most; r.engine->setSettings (r.settings); });
        std::printf ("  %s: %.1f dB\n", spec.id, click);
        CHECK (click < -40.0);
    }
}

void itStaysInBounds()
{
    for (const double sampleRate : { 88200.0, 192000.0 })
    {
        Rig r (sampleRate);
        for (int k = 0; k < numKnobs; ++k)
            r.settings.knobs[(size_t) k] = knobSpecs[k].max;
        r.update();
        // Everything into everything, and round again.
        const char* cables[][2] = { { "mod", "spaceOut" }, { "fold", "lpg2Out" }, { "ratio", "carrier" }, { "pitch", "lpg1Out" }, { "trigger", "riseEnd" }, { "hold", "modulator" }, { "sample", "spaceOut" },
                                    { "lpg2", "spaceOut" }, { "lpg2Level", "riseOut" }, { "a", "difference" }, { "b", "sum" }, { "amount", "smooth" }, { "time", "stepped" }, { "attack", "sum" } };
        for (const auto& c : cables)
            r.patch (c[0], c[1]);
        r.engine->noteOn (96, 127);
        const auto s = r.play ((int) sampleRate);
        CHECK (peakOf (s) <= 1.0f && peakOf (s) > 0.001f);
        for (const float v : s)
            if (! std::isfinite (v))
            {
                CHECK (false);
                break;
            }
    }
}
} // namespace

int main()
{
    theSourceIsInTune();
    theModulatorHasItsRatio();
    foldingAndBendingMakeItBrighter();
    theFirstFunctionHolds();
    theSecondGoesRoundByItself();
    theGatesOpenTheSound();
    theSumsAddUp();
    theWoggleHolds();
    theRoomGoesOn();
    theKeysHaveScales();
    stepsComeInOrder();
    gatesCount();
    aVoltageMovesTheTempo();
    knobsAreRecorded();
    nothingClicks();
    itStaysInBounds();
    if (failures == 0)
        std::printf ("All Volca Modular engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
