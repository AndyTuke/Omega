// Unit tests for the Mini Pops 7's sound and timing. Plain executable, run by CTest.
// With a folder as argument it also writes each instrument and rhythm there as raw 32-bit float samples, to look at or hear.

#include "Audio/MiniPopsEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <atomic>
#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::atomic<int> failures { 0 }; // the tests run side by side

using namespace omega::minipops7;
constexpr double rate = 96000.0;

Settings still()
{
    Settings s;
    for (int i = 0; i < numKnobs; ++i)
        s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
    s.run = false;
    s.hostSync = false;
    return s;
}

std::unique_ptr<MiniPopsEngine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<MiniPopsEngine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (MiniPopsEngine& e, int samples)
{
    std::vector<float> out ((size_t) samples);
    for (auto& v : out)
        v = e.tick();
    return out;
}

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float v : s)
        m = std::max (m, std::fabs (v));
    return m;
}

double power (const std::vector<float>& s, double hz, double sampleRate, size_t from)
{
    const double c = 2.0 * std::cos (6.283185307179586 * hz / sampleRate); // Goertzel's way: one frequency, no sines
    double a = 0.0, b = 0.0;
    for (size_t i = from; i < s.size(); ++i)
    {
        const double n = s[i] + c * a - b;
        b = a;
        a = n;
    }
    return a * a + b * b - c * a * b;
}

double strongest (const std::vector<float>& s, double low, double high, double sampleRate, size_t from = 0)
{
    double best = 0.0, at = 0.0;
    for (double hz = low; hz < high; hz *= 1.004)
        if (const double p = power (s, hz, sampleRate, from); p > best)
        {
            best = p;
            at = hz;
        }
    return at;
}

struct Tuned { int voice; double hz; };
const Tuned tuned[] = { { bassDrum, 65 }, { conga, 195 }, { lowBongo, 400 }, { highBongo, 600 }, { rimshot, 860 }, { claves, 2200 }, { cowbell, 860 } };

void everyRingIsInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const auto& t : tuned)
        {
            auto e = make (still(), sampleRate);
            e->hit (t.voice, 1.0f);
            const double heard = strongest (render (*e, (int) (0.4 * sampleRate)), t.hz * 0.6, t.hz * 1.6, sampleRate);
            if (std::fabs (heard / t.hz - 1.0) > 0.05)
                std::printf ("  %s: %.0f Hz, wanted %.0f\n", instruments[0].name, heard, t.hz);
            CHECK (std::fabs (heard / t.hz - 1.0) < 0.05);
        }
}

void everyVoiceSoundsAndStops()
{
    for (int v = 0; v < numVoices; ++v)
    {
        auto e = make (still());
        CHECK (peak (render (*e, 9600)) == 0.0f); // silent until struck
        e->hit (v, 1.0f);
        const auto s = render (*e, (int) (3.0 * rate));
        double sum = 0.0;
        for (const float x : s)
            sum += (double) x * x;
        const float tail = peak ({ s.end() - 9600, s.end() });
        std::printf ("  voice %2d: peak %.3f, energy %.1f, tail %.6f\n", v, (double) peak (s), sum, (double) tail);
        CHECK (peak (s) > 0.08f && peak (s) < 0.95f);
        CHECK (tail < 1.0e-4f);

        // A softer hit is quieter.
        auto soft = make (still());
        soft->hit (v, 0.3f);
        CHECK (peak (render (*soft, (int) rate)) < 0.6f * peak (s));
    }
}

// The same loudness whatever rate the host runs at.
void noiseDoesNotDependOnTheRate()
{
    for (const int v : { (int) cymbal1, (int) snare2, (int) hiHat })
    {
        const auto level = [v] (double sampleRate)
        {
            double sum = 0.0;
            for (int go = 0; go < 6; ++go)
            {
                auto e = make (still(), sampleRate);
                render (*e, 977 * go);
                e->hit (v, 1.0f);
                for (const float x : render (*e, (int) (0.5 * sampleRate)))
                    sum += (double) x * x / sampleRate;
            }
            return 10.0 * std::log10 (sum);
        };
        const double difference = level (192000.0) - level (88200.0);
        CHECK (std::fabs (difference) < 1.5);
    }
}

void hitsOverASoundingDrumDoNotClick()
{
    for (const int v : { (int) bassDrum, (int) conga, (int) lowBongo })
    {
        auto e = make (still());
        const double db = omega::tests::retriggerClickDb (rate, [&] { return e->tick(); }, [&] { e->hit (v, 1.0f); });
        std::printf ("  retrigger voice %d: %.1f dB\n", v, db);
        CHECK (db < -45.0);
    }
}

// Every knob and switch thrown from end to end while a low note rings.
void nothingClicksWhenMoved()
{
    const auto clickWith = [] (const std::function<void (Settings&, bool)>& move, bool pedal)
    {
        auto s = still();
        s.distortionOn = pedal;
        s.knobs[distortion] = 0.0f;
        s.knobs[tone] = 800.0f;
        auto e = make (s);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, loud = 1.0e-9;
        for (int go = 0; go < 14; ++go)
        {
            e->hit (bassDrum, 1.0f);
            for (int i = 0; i < 14000; ++i)
            {
                if (i == 1500 + 131 * go)
                {
                    move (s, go % 2 == 0);
                    e->setSettings (s);
                }
                const double x = e->tick();
                loud = std::max (loud, std::fabs (x));
                click = std::max (click, std::fabs (filter.process (x)));
            }
        }
        return 20.0 * std::log10 (click / loud);
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        if (k == distortion) // full drive is bright by itself
            continue;
        const double db = clickWith ([k] (Settings& s, bool up) { s.knobs[(size_t) k] = up ? knobSpecs[k].max : knobSpecs[k].min; }, k == tone || k == distortionLevel);
        if (db > -40.0)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < -40.0);
    }
    const double db = clickWith ([] (Settings& s, bool up) { s.distortionOn = up; }, false);
    std::printf ("  distortion switch: %.1f dB\n", db);
    CHECK (db < -40.0);
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 64; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = ((corner * 2654435761u) >> (k + 3)) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        s.distortionOn = (corner & 1) != 0;
        s.otherSnare = (corner & 2) != 0;
        auto e = make (s);
        bool good = true;
        for (int i = 0; i < 24000; ++i)
        {
            if (i % 1500 == 0)
                for (int v = 0; v < numVoices; ++v)
                    e->hit (v, 1.0f);
            const float x = e->tick();
            good = good && std::isfinite (x) && std::fabs (x) <= 1.0f;
        }
        CHECK (good);
    }
}

// ---- Time

// Which voices sound on each step: read from the sequencer's own hits through the voices' starts.
struct Heard { int sample; int voice; };

std::vector<Heard> listen (MiniPopsEngine& e, int samples, const std::function<void (int)>& eachBlock = {}, int blockSize = 512)
{
    std::vector<Heard> heard;
    std::array<int, numVoices> quiet;
    quiet.fill (1 << 20);
    for (int i = 0; i < samples; ++i)
    {
        if (eachBlock && i % blockSize == 0)
            eachBlock (i);
        e.tick();
        for (const int v : { (int) claves, (int) rimshot })  // the two shortest rings: silent again long before the next step
        {
            const bool sounds = std::fabs (e.voiceValue (v)) > 1.0e-3f;
            if (sounds && quiet[(size_t) v] > 1500)
                heard.push_back ({ i, v });
            quiet[(size_t) v] = sounds ? 0 : quiet[(size_t) v] + 1;
        }
    }
    return heard;
}

omega::DrumPattern clavesOn (const char* steps, int length, int stepsPerQuarter)
{
    omega::DrumPattern p;
    p.hits[claves] = omega::drumRow (steps);
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    return p;
}

void playsItsOwnClock()
{
    auto s = still();
    s.knobs[tempo] = 120.0f;
    auto e = make (s);
    e->sequencer().setPattern (0, clavesOn ("x..x..x...x.x...", 16, 4));
    s.run = true;
    e->setSettings (s);
    const auto heard = listen (*e, (int) (4.0 * rate));
    CHECK (heard.size() == 10);
    CHECK (! heard.empty() && heard[0].sample < 100); // START plays at once
    const int steps[] = { 0, 3, 6, 10, 12 };
    for (size_t i = 0; i < heard.size() && i < 10; ++i)
    {
        const double expected = ((double) steps[i % 5] + 16.0 * (double) (i / 5)) * 0.125 * rate;
        CHECK (std::fabs (heard[i].sample - heard[0].sample - expected) < 40.0);
    }

    s.run = false;
    e->setSettings (s);
    CHECK (listen (*e, 48000).empty());
    s.run = true;
    e->setSettings (s);
    const auto again = listen (*e, 24000);
    CHECK (! again.empty() && again[0].sample < 100);
}

// In step with the song: from any place, through a jump, and through a pattern whose steps are another size.
void followsTheHost()
{
    auto s = still();
    s.run = s.hostSync = true;
    constexpr double bpm = 120.0, perSample = bpm / 60.0 / rate;
    const auto atQuarter = [] (const std::vector<Heard>& heard, double start, const std::vector<double>& wanted)
    {
        CHECK (heard.size() == wanted.size());
        if (heard.size() != wanted.size())
            std::printf ("  heard %d, wanted %d\n", (int) heard.size(), (int) wanted.size());
        for (size_t i = 0; i < heard.size() && i < wanted.size(); ++i)
        {
            const double q = start + heard[i].sample * perSample;
            CHECK (std::fabs (q - wanted[i]) < 0.004);
            if (std::fabs (q - wanted[i]) >= 0.004)
                std::printf ("  hit %d at %.3f, wanted %.3f\n", (int) i, q, wanted[i]);
        }
    };
    {
        auto e = make (s);
        e->sequencer().setPattern (0, clavesOn ("x.....x.........", 16, 4));
        const double start = 9.0; // step 5 of the third time round
        const auto heard = listen (*e, (int) (4.0 / perSample), [&] (int i) { e->setSettings (s); e->setHostTransport (start + i * perSample, bpm, true); });
        atQuarter (heard, start, { 9.5, 12.0 });
    }
    {
        // Sixteenths, then from the bar line triplets: every hit once.
        auto e = make (s);
        e->sequencer().setPattern (0, clavesOn ("x...x...x...x...", 16, 4));
        e->sequencer().setPattern (1, clavesOn ("x..x..x..x..", 12, 3));
        const auto heard = listen (*e, (int) (8.0 / perSample), [&] (int i)
        {
            if (i > 100000)
                e->sequencer().selectPattern (1);
            e->setSettings (s);
            e->setHostTransport (i * perSample, bpm, true);
        });
        atQuarter (heard, 0.0, { 0, 1, 2, 3, 4, 5, 6, 7 });
    }
    {
        auto e = make (s); // host stopped: nothing plays
        CHECK (listen (*e, 48000, [&] (int) { e->setSettings (s); e->setHostTransport (3.0, bpm, false); }).empty());
    }
}

void followsTheSyncJack()
{
    auto s = still();
    s.run = true;
    auto e = make (s);
    e->sequencer().setPattern (0, clavesOn ("x.x.x.x.x.x.x.x.", 16, 4));
    e->patchBay().setExternal (inSync, 1);
    e->patchBay().resolveIfChanged();
    int plays = 0, quiet = 5000;
    for (int i = 0; i < 16 * 6000; ++i)
    {
        e->patchBay().writeExternal (inSync, i % 6000 < 600 ? 5.0f : 0.0f);
        e->tick();
        const bool sounds = std::fabs (e->voiceValue (claves)) > 1.0e-3f;
        plays += sounds && quiet > 1500 ? 1 : 0;
        quiet = sounds ? 0 : quiet + 1;
    }
    CHECK (plays == 8);
}

// 2, 24 and 48 pulses to the quarter all give the same evenly spaced steps, in sixteenths and in triplets.
void syncRatesGiveTheSameSteps()
{
    for (size_t r = 1; r < omega::syncRates.size(); ++r)
        for (const int scale : { 3, 4, 8 })
        {
            auto s = still();
            s.run = s.waitForSync = true;
            s.syncRate = (int) r;
            auto e = make (s);
            e->sequencer().setPattern (0, clavesOn ("x...............", 12 * scale / 4 * 2, scale)); // round every six quarters or so
            e->patchBay().setExternal (inSync, 1);
            e->patchBay().resolveIfChanged();
            constexpr int quarter = 48000;
            const int pulse = quarter / omega::syncRates[r], length = 12 * scale / 4 * 2;
            CHECK (listen (*make (s), 24000).empty()); // nothing patched: it waits
            const auto heard = listen (*e, quarter * 13, [&] (int i) { e->patchBay().writeExternal (inSync, i % pulse < pulse / 2 ? 5.0f : 0.0f); }, 1);
            const double round = (double) quarter * length / scale;
            CHECK (heard.size() == (size_t) std::ceil (13.0 * quarter / round));
            for (size_t i = 0; i < heard.size(); ++i)
            {
                const double off = heard[i].sample - heard[0].sample - (double) i * round;
                CHECK (std::fabs (off) < 40.0);
                if (std::fabs (off) >= 40.0)
                    std::printf ("  rate %d, scale %d: hit %d is %.0f samples off\n", omega::syncRates[r], scale, (int) i, off);
            }
        }
}

void ownOutputsCarryOneVoice()
{
    const std::array<int, 3> voices { quijada, guiro, tambourine };
    for (int i = 0; i < 3; ++i)
    {
        auto e = make (still());
        e->hit (voices[(size_t) i], 1.0f);
        float loudest = 0.0f, others = 0.0f;
        for (int n = 0; n < 9600; ++n)
        {
            e->tick();
            for (int o = 0; o < 3; ++o)
                (o == i ? loudest : others) = std::max (o == i ? loudest : others, std::fabs (e->patchBay().readOutput (outQuijada + o)));
        }
        CHECK (loudest > 0.4f && loudest <= 5.0f && others == 0.0f);
    }
}

void tapRecordsAtTheNearestStep()
{
    auto s = still();
    s.run = s.writing = true;
    s.knobs[tempo] = 120.0f; // 12000 samples a step
    s.instrument = 6;        // claves
    auto e = make (s);
    e->sequencer().setPattern (0, clavesOn ("................", 16, 4));
    for (int i = 0; i < 24000 + 2000; ++i)
        e->tick();
    e->tap(); // just after step 3
    for (int i = 0; i < 24000 - 2500; ++i)
        e->tick();
    e->tap(); // just before step 5
    e->tick();
    CHECK (e->sequencer().pattern (0).hits[claves] == omega::drumRow ("..x.x..........."));
    s.writing = false;
    e->setSettings (s);
    e->tap();
    e->tick();
    CHECK (e->sequencer().pattern (0).hits[claves] == omega::drumRow ("..x.x..........."));
}

void snareSwitchSwapsTheSnares()
{
    for (const bool other : { false, true })
    {
        auto s = still();
        s.otherSnare = other;
        auto e = make (s);
        omega::DrumPattern p;
        p.hits[snare1] = 1;
        e->sequencer().setPattern (0, p);
        s.run = true;
        e->setSettings (s);
        double early = 0.0, late = 0.0;
        for (int i = 0; i < 19200; ++i)
        {
            e->tick();
            (i < 4800 ? early : late) += std::pow ((double) e->voiceValue (snare1), 2.0);
        }
        CHECK (other ? late > 0.1 * early : late < 0.1 * early);
    }
}

// Reading a step whichever voice plays it, and writing it back, keeps the original's two snares until they are changed.
void editingKnowsBothVoices()
{
    omega::DrumSequencer d;
    d.setPattern (0, rhythms[7].pattern); // Rock 3 has both snares
    const auto before = d.pattern (0);
    CHECK (stepsOf (before, 1) == (before.hits[snare1] | before.hits[snare2]) && before.hits[snare1] != 0 && before.hits[snare2] != 0);
    setStep (d, 0, 1, 7, false);
    CHECK ((stepsOf (d.pattern (0), 1) >> 7 & 1) == 0);
    setStep (d, 0, 1, 1, true);
    CHECK ((d.pattern (0).hits[snare1] >> 1 & 1) == 1);

    for (std::uint32_t seed = 1; seed < 200; ++seed)
    {
        const auto p = randomPattern (seed * 7919u, 16, 4);
        std::uint64_t all = 0;
        for (const auto row : p.hits)
            all |= row;
        CHECK (all != 0 && (all >> 16) == 0);
    }
    CHECK (startingPattern (numPatterns - 1) == rhythms[19].pattern && startingPattern (firstRhythm) == inSixteenths (rhythms[0].pattern));
    for (int i = 0; i < numPatterns; ++i) // SCALE has a place for each
        CHECK (startingPattern (i).stepsPerQuarter != 2);
}

void write (const std::string& folder, const std::string& name, const std::vector<float>& s)
{
    std::ofstream (folder + "/" + name + ".f32", std::ios::binary).write ((const char*) s.data(), (std::streamsize) (s.size() * sizeof (float)));
}
} // namespace

int main (int argc, char** argv)
{
    std::vector<std::thread> tests;
    for (auto* test : { everyRingIsInTune,
                        everyVoiceSoundsAndStops,
                        noiseDoesNotDependOnTheRate,
                        hitsOverASoundingDrumDoNotClick,
                        nothingClicksWhenMoved,
                        safeAtEverySetting,
                        playsItsOwnClock,
                        followsTheHost,
                        followsTheSyncJack,
                        syncRatesGiveTheSameSteps,
                        ownOutputsCarryOneVoice,
                        tapRecordsAtTheNearestStep,
                        snareSwitchSwapsTheSnares,
                        editingKnowsBothVoices })
        tests.emplace_back (test);
    for (auto& t : tests)
        t.join();

    if (argc > 1)
    {
        for (int v = 0; v < numVoices; ++v)
        {
            auto e = make (still());
            e->hit (v, 1.0f);
            write (argv[1], "voice-" + std::to_string (v), render (*e, (int) rate));
        }
        for (int p = 0; p < numPatterns; ++p)
        {
            auto s = still();
            s.run = true;
            auto e = make (s);
            e->sequencer().selectPattern (p);
            write (argv[1], "pattern-" + std::to_string (p + 1), render (*e, (int) (4.0 * rate)));
        }
    }

    std::printf (failures == 0 ? "All Mini Pops engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
