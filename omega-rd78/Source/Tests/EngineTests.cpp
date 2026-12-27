// Unit tests for the RD-78's sound, rhythms and timing. Plain executable, run by CTest.
// With a folder as argument it also writes each voice and rhythm there as raw 32-bit float samples, to look at or hear.

#include "Audio/Rd78Engine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <atomic>
#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::atomic<int> failures { 0 }; // the tests run side by side

using namespace omega::rd78;
constexpr double rate = 96000.0;

Settings still()
{
    Settings s;
    for (int i = 0; i < numKnobs; ++i)
        s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
    for (const int k : { (int) metallicLevel, (int) tambourineLevel, (int) guiroLevel })
        s.knobs[(size_t) k] = 0.7f;
    s.mode = playPattern;
    s.run = s.hostSync = false;
    return s;
}

std::unique_ptr<Rd78Engine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<Rd78Engine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (Rd78Engine& e, int samples)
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

double power (const std::vector<float>& s, double hz, double sampleRate)
{
    const double c = 2.0 * std::cos (6.283185307179586 * hz / sampleRate); // Goertzel's way: one frequency, no sines
    double a = 0.0, b = 0.0;
    for (const float x : s)
    {
        const double n = x + c * a - b;
        b = a;
        a = n;
    }
    return a * a + b * b - c * a * b;
}

double strongest (const std::vector<float>& s, double low, double high, double sampleRate)
{
    double best = 0.0, at = 0.0;
    for (double hz = low; hz < high; hz *= 1.004)
        if (const double p = power (s, hz, sampleRate); p > best)
        {
            best = p;
            at = hz;
        }
    return at;
}

// ---- Sound

void everyRingIsInTune()
{
    struct Tuned { int voice; double hz; };
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const auto& t : { Tuned { bassDrum, 62.5 }, { lowConga, 208 }, { lowBongo, 400 }, { highBongo, 600 }, { claves, 2630 } })
        {
            auto e = make (still(), sampleRate);
            e->hit (t.voice, 1.0f);
            const double heard = strongest (render (*e, (int) (0.4 * sampleRate)), t.hz * 0.6, t.hz * 1.6, sampleRate);
            if (std::fabs (heard / t.hz - 1.0) > 0.05)
                std::printf ("  voice %d: %.0f Hz, wanted %.0f\n", t.voice, heard, t.hz);
            CHECK (std::fabs (heard / t.hz - 1.0) < 0.05);
        }
}

// The time to a tenth of the level, against the makers' table, by the loudness of each 5 ms.
void everyVoiceLastsAsMade()
{
    struct Length { int voice; double ms; };
    for (const auto& l : { Length { bassDrum, 100 }, { snare, 60 }, { hiHat, 60 }, { cymbal, 350 }, { maracas, 20 }, { claves, 18 }, { highBongo, 40 }, { lowBongo, 40 },
                           { lowConga, 150 }, { cowbell, 60 }, { tambourine, 220 }, { metallicBeat, 50 } })
    {
        const int piece = l.voice == bassDrum || l.voice == lowConga ? 1600 : 480;
        std::vector<double> loud ((size_t) (int) (0.8 * rate / piece), 0.0);
        for (int go = 0; go < 12; ++go) // noise differs every time
        {
            auto e = make (still());
            render (*e, 977 * go);
            e->hit (l.voice, 1.0f);
            const auto s = render (*e, (int) loud.size() * piece);
            for (size_t i = 0; i < s.size(); ++i)
                loud[i / (size_t) piece] += (double) s[i] * s[i];
        }
        const double most = *std::max_element (loud.begin(), loud.end());
        size_t last = 0;
        for (size_t i = 0; i < loud.size(); ++i)
            if (loud[i] > 0.01 * most)
                last = i;
        const double ms = (double) (last + 1) * piece / rate * 1000.0;
        std::printf ("  voice %2d lasts %.0f ms, made to %.0f\n", l.voice, ms, l.ms);
        CHECK (ms > 0.6 * l.ms - 5.0 && ms < 1.5 * l.ms + 1000.0 * piece / rate);
    }
}

void everyVoiceSoundsAndStops()
{
    for (int v = 0; v < numVoices; ++v)
    {
        auto e = make (still());
        CHECK (peak (render (*e, 9600)) == 0.0f); // silent until struck, though its oscillators run
        e->hit (v, 1.0f);
        const auto s = render (*e, (int) (3.0 * rate));
        double sum = 0.0;
        for (const float x : s)
            sum += (double) x * x;
        const float tail = peak ({ s.end() - 9600, s.end() });
        std::printf ("  %-14s peak %.3f, energy %.1f, tail %.6f\n", voiceName (v), (double) peak (s), sum, (double) tail);
        CHECK (peak (s) > 0.08f && peak (s) < 0.95f);
        CHECK (tail < 1.0e-4f);

        auto soft = make (still());
        soft->hit (v, 0.3f);
        CHECK (peak (render (*soft, (int) rate)) < 0.6f * peak (s));
    }
}

// The same loudness whatever rate the host runs at.
void loudnessDoesNotDependOnTheRate()
{
    for (const int v : { (int) hiHat, (int) cymbal, (int) snare, (int) clap, (int) tambourine, (int) cowbell, (int) metallicBeat, (int) guiro })
    {
        const auto level = [v] (double sampleRate)
        {
            double sum = 0.0;
            for (int go = 0; go < 8; ++go)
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
        if (std::fabs (difference) >= 1.5)
            std::printf ("  %s: %.1f dB\n", voiceName (v), difference);
        CHECK (std::fabs (difference) < 1.5);
    }
}

void hitsOverASoundingDrumDoNotClick()
{
    for (const int v : { (int) bassDrum, (int) lowConga, (int) lowBongo })
    {
        auto e = make (still());
        const double db = omega::tests::retriggerClickDb (rate, [&] { return e->tick(); }, [&] { e->hit (v, 1.0f); });
        std::printf ("  retrigger %s: %.1f dB\n", voiceName (v), db);
        CHECK (db < -45.0);
    }
}

// Every knob thrown from end to end while a low note rings, and an accent landing on it.
void nothingClicksWhenMoved()
{
    const auto clickWith = [] (const std::function<void (Rd78Engine&, Settings&, bool)>& move)
    {
        auto s = still();
        s.voice = accentRow;
        s.knobs[accent] = 1.0f;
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
                    move (*e, s, go % 2 == 0);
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
        const double db = clickWith ([k] (Rd78Engine&, Settings& s, bool up) { s.knobs[(size_t) k] = up ? knobSpecs[k].max : knobSpecs[k].min; });
        if (db >= -40.0)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < -40.0);
    }
    const double lift = clickWith ([] (Rd78Engine& e, Settings&, bool) { e.tap(); });
    std::printf ("  accent over a sounding drum: %.1f dB\n", lift);
    CHECK (lift < -40.0);
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 64; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = ((corner * 2654435761u) >> (k + 3)) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        s.mode = corner % numModes;
        s.rhythm = corner % numRhythms;
        s.variation = corner % numVariations;
        s.every = 0;
        s.fadeIn = corner % numFadeTimes;
        s.run = true;
        auto e = make (s);
        bool good = true;
        for (int i = 0; i < 48000; ++i)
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

// Each knob does something to what it names.
void everyKnobIsHeard()
{
    const auto played = [] (const Settings& s)
    {
        auto e = make (s);
        for (int v = 0; v < numVoices; ++v)
            e->hit (v, 1.0f);
        e->tap(); // the accent
        return render (*e, 48000);
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        if (k == tempo)
            continue;
        auto low = still(), high = still();
        low.voice = high.voice = accentRow;
        low.knobs[(size_t) k] = knobSpecs[k].min;
        high.knobs[(size_t) k] = knobSpecs[k].max;
        const auto a = played (low), b = played (high); // the same noise in both, so what differs is the knob
        double differs = 0.0, all = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
        {
            differs += std::pow ((double) a[i] - b[i], 2.0);
            all += std::pow ((double) b[i], 2.0);
        }
        CHECK (differs > 0.005 * all);
        if (differs <= 0.005 * all)
            std::printf ("  knob %s changes nothing\n", knobSpecs[k].id);
    }
}

// ---- Rhythms

void everyRhythmIsAWholeBar()
{
    std::set<std::string> names;
    for (int i = 0; i < numRhythms; ++i)
    {
        const auto& p = rhythms[(size_t) i].pattern;
        CHECK (names.insert (rhythms[(size_t) i].name).second);
        CHECK (p.length == p.stepsPerQuarter * (i < 2 ? 3 : 4));
        std::uint64_t all = p.accents;
        for (const auto row : p.hits)
            all |= row;
        CHECK ((all & 1) != 0 && (all >> p.length) == 0);
        CHECK (p.accents != 0);
    }
    for (const auto& p : fills)
    {
        std::uint64_t all = p.accents;
        for (const auto row : p.hits)
            all |= row;
        CHECK (all != 0 && (p.length == 64 || (all >> p.length) == 0));
        CHECK (p.length % p.stepsPerQuarter == 0);
    }
    using omega::drumRow;
    CHECK (rhythms[14].pattern.hits[rimshot] == drumRow ("x..x..x...x..x..")); // the bossa nova's clave: 1 4 7 11 14
    CHECK (rhythms[20].pattern.hits[claves] == drumRow ("x..x..x...x.x..."));  // the son clave
    CHECK (rhythms[22].pattern.hits[snare] == drumRow ("....x.......x...")); // two and four
}

// ---- Time

struct Heard { int sample; int voice; };

// When the claves and the rimshot, the two shortest rings, start to sound.
std::vector<Heard> listen (Rd78Engine& e, int samples, const std::function<void (int)>& eachBlock = {}, int blockSize = 512)
{
    std::vector<Heard> heard;
    std::array<int, numVoices> quiet;
    quiet.fill (1 << 20);
    for (int i = 0; i < samples; ++i)
    {
        if (eachBlock && i % blockSize == 0)
            eachBlock (i);
        e.tick();
        for (const int v : { (int) claves, (int) rimshot, (int) highBongo })
        {
            const bool sounds = std::fabs (e.voiceValue (v)) > (v == highBongo ? 0.1f : 2.0e-3f);
            if (sounds && quiet[(size_t) v] > 1500)
                heard.push_back ({ i, v });
            quiet[(size_t) v] = sounds ? 0 : quiet[(size_t) v] + 1;
        }
    }
    return heard;
}

omega::DrumPattern on (Voice voice, const char* steps, int length = 16, int stepsPerQuarter = 4)
{
    omega::DrumPattern p;
    p.hits[(size_t) voice] = omega::drumRow (steps);
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    return p;
}

constexpr double bpm = 120.0, perSample = bpm / 60.0 / rate; // quarters a sample

// Runs an engine by the host's timeline from `start` and checks when one voice plays, in quarters.
void playsAt (const char* what, Rd78Engine& e, Settings s, double start, double quarters, int voice, const std::vector<double>& wanted, const std::function<void (double)>& along = {})
{
    s.run = s.hostSync = true;
    std::vector<double> at;
    for (const auto& h : listen (e, (int) (quarters / perSample), [&] (int i)
         {
             if (along)
                 along (start + i * perSample);
             e.setSettings (s);
             e.setHostTransport (start + i * perSample, bpm, true);
         }))
        if (h.voice == voice)
            at.push_back (start + h.sample * perSample);
    bool same = at.size() == wanted.size();
    for (size_t i = 0; i < at.size() && same; ++i)
        same = std::fabs (at[i] - wanted[i]) < 0.006;
    CHECK (same);
    if (! same)
    {
        std::printf ("  %s: heard", what);
        for (const double q : at)
            std::printf (" %.3f", q);
        std::printf ("\n   wanted");
        for (const double q : wanted)
            std::printf (" %.3f", q);
        std::printf ("\n");
    }
}

void playsItsOwnClock()
{
    auto s = still();
    auto e = make (s);
    e->sequencer().setPattern (0, on (claves, "x..x..x...x.x..."));
    s.run = true;
    e->setSettings (s);
    const auto heard = listen (*e, (int) (4.0 * rate));
    CHECK (heard.size() == 10);
    CHECK (! heard.empty() && heard[0].sample < 100); // START plays at once
    const int steps[] = { 0, 3, 6, 10, 12 };
    for (size_t i = 0; i < heard.size() && i < 10; ++i)
        CHECK (std::fabs (heard[i].sample - heard[0].sample - ((double) steps[i % 5] + 16.0 * (double) (i / 5)) * 0.125 * rate) < 40.0);
    s.run = false;
    e->setSettings (s);
    CHECK (listen (*e, 48000).empty());
}

void followsTheHost()
{
    const auto s = still();
    {
        auto e = make (s);
        e->sequencer().setPattern (0, on (claves, "x.....x........."));
        playsAt ("from the third bar", *e, s, 9.0, 4.0, claves, { 9.5, 12.0 });
    }
    {
        auto r = s; // Rhumba, from the sequencer's own slots
        r.mode = playRhythm;
        r.rhythm = 21;
        auto e = make (r);
        playsAt ("Rhumba", *e, r, 0.0, 4.0, claves, { 0.0, 0.75, 1.5, 2.5, 3.0 });
    }
    {
        auto e = make (s); // host stopped: nothing plays
        auto t = s;
        t.run = t.hostSync = true;
        CHECK (listen (*e, 48000, [&] (int) { e->setSettings (t); e->setHostTransport (3.0, bpm, false); }).empty());
    }
}

// The last bar of so many plays something else, in its place in the song, whatever the size of its steps.
void variationsComeInTime()
{
    auto s = still();
    s.variationAuto = true;
    s.every = 0; // every second bar
    const auto withClaves = [] (Settings t) { auto e = make (t); e->sequencer().setPattern (0, on (claves, "x...x...x...x...")); e->sequencer().setPattern (16, on (claves, "..x...x........." )); return e; };
    s.variation = silentBar;
    playsAt ("break", *withClaves (s), s, 0.0, 16.0, claves, { 0, 1, 2, 3, 8, 9, 10, 11 });
    playsAt ("break, from inside the song", *withClaves (s), s, 14.0, 6.0, claves, { 16, 17, 18, 19 });
    s.variation = otherRhythm;
    playsAt ("the other group's pattern", *withClaves (s), s, 0.0, 9.0, claves, { 0, 1, 2, 3, 4.5, 5.5, 8 });
    s.variation = rollBongo;
    std::vector<double> roll;
    for (int i = 0; i < 32; ++i)
        roll.push_back (4.0 + i / 8.0);
    {
        // Thirty-seconds at 120 are 62 ms apart, time enough for the bongo to die down between them.
        auto e = withClaves (s);
        playsAt ("roll", *e, s, 0.0, 8.0, highBongo, roll);
    }
    // Triplets in the bar of a pattern in sixteenths, from its own clock and from a sync jack.
    s.variation = firstFill + 1;
    for (const bool jack : { false, true })
    {
        auto t = s;
        t.run = true;
        t.waitForSync = jack;
        auto e = withClaves (t);
        if (jack)
        {
            e->patchBay().setExternal (inSync, 1);
            e->patchBay().resolveIfChanged();
        }
        std::vector<int> kicks;
        float before = 0.0f;
        int quiet = 1 << 20;
        for (int i = 0; i < (int) (8.0 / perSample); ++i)
        {
            if (jack)
                e->patchBay().writeExternal (inSync, i % 12000 < 600 ? 5.0f : 0.0f);
            e->tick();
            const float now = std::fabs (e->voiceValue (bassDrum));
            if (now > 1.0e-4f && before <= 1.0e-4f && quiet > 2000) // longer than half a wave of its tail
                kicks.push_back (i);
            quiet = now > 1.0e-4f ? 0 : quiet + 1;
            before = now;
        }
        // Its first two are apart enough to tell: on the bar and half a bar later.
        CHECK (kicks.size() >= 2);
        if (kicks.size() >= 2)
        {
            CHECK (std::fabs (kicks[0] * perSample - 4.0) < 0.01);
            CHECK (std::fabs (kicks[1] * perSample - 6.0) < 0.01);
        }
    }
    // MANUAL: only the bar after it is pressed.
    s.variation = silentBar;
    s.variationAuto = false;
    auto e = withClaves (s);
    bool asked = false;
    playsAt ("manual", *e, s, 0.0, 16.0, claves, { 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15 }, [&] (double q)
    {
        if (q > 2.0 && ! asked)
        {
            e->vary();
            asked = true;
        }
    });
}

void fadesInAndOut()
{
    auto s = still();
    s.fadeIn = s.fadeOut = fadeShort; // eight sixteenths: a second at 120
    auto e = make (s);
    s.run = true;
    e->setSettings (s);
    render (*e, 48000);
    CHECK (e->fadeValue() > 0.4f && e->fadeValue() < 0.6f);
    render (*e, 60000);
    CHECK (e->fadeValue() == 1.0f);
    s.run = false;
    e->setSettings (s);
    render (*e, 48000);
    CHECK (e->isRunning() && e->fadeValue() > 0.4f && e->fadeValue() < 0.6f);
    render (*e, 60000);
    CHECK (! e->isRunning());
    e->hit (bassDrum, 1.0f); // by hand, while stopped: as loud as ever
    CHECK (peak (render (*e, 9600)) > 0.1f);

    s.fadeOut = fadeOff;
    s.run = true;
    e->setSettings (s);
    render (*e, 9600);
    s.run = false;
    e->setSettings (s);
    render (*e, 2);
    CHECK (! e->isRunning());
}

// Mutes, the metallic beat that goes with the cymbals, and the voices with a rhythm of their own.
void rhythmModeAddsItsVoices()
{
    const auto energyOf = [] (Voice v, std::uint32_t muted, int mode = playRhythm)
    {
        auto s = still();
        s.mode = mode;
        s.rhythm = 22; // Rock 1 A: hi-hat, snare and bass drum
        s.muted = muted;
        s.run = true;
        auto e = make (s);
        e->sequencer().setPattern (0, rhythms[22].pattern);
        double sum = 0.0;
        for (int i = 0; i < 192000; ++i)
        {
            e->tick();
            sum += std::fabs (e->voiceValue (v));
        }
        return sum;
    };
    CHECK (energyOf (hiHat, 0) > 1.0 && energyOf (hiHat, 1u << 3) == 0.0);
    CHECK (energyOf (metallicBeat, 0) > 1.0 && energyOf (metallicBeat, 1u << 14) == 0.0);
    CHECK (energyOf (metallicBeat, 1u << 3 | 1u << 4) > 1.0); // nothing to go with: eighths of its own
    CHECK (energyOf (metallicBeat, 0, playPattern) == 0.0);
    CHECK (energyOf (tambourine, 0) > 1.0 && energyOf (tambourine, 0, playPattern) == 0.0);
    CHECK (energyOf (guiro, 0) > 1.0 && energyOf (longGuiro, 0) > 1.0);
    CHECK (energyOf (guiro, 1u << 13) == 0.0 && energyOf (longGuiro, 1u << 13) == 0.0);
    CHECK (energyOf (snare, 1u << 1) == 0.0 && energyOf (bassDrum, 1u) == 0.0);
}

void tapRecordsAtTheNearestStep()
{
    auto s = still();
    s.mode = writePattern;
    s.run = true;
    s.voice = claves;
    auto e = make (s);
    e->sequencer().setPattern (0, {});
    render (*e, 24000 + 2000);
    e->tap(); // just after step 3
    render (*e, 24000 - 2500);
    e->tap(); // just before step 5
    e->tick();
    CHECK (e->sequencer().pattern (0).hits[claves] == omega::drumRow ("..x.x..........."));
    s.voice = accentRow;
    e->setSettings (s);
    render (*e, 1000);
    e->tap();
    e->tick();
    CHECK (e->sequencer().pattern (0).accents != 0);
    const auto before = e->sequencer().pattern (0);
    s.mode = playRhythm;
    e->setSettings (s);
    render (*e, 200000);
    s.mode = writePattern; // the rhythm's last bar is still playing: a tap must not change it
    e->setSettings (s);
    e->tap();
    render (*e, 100);
    CHECK (e->sequencer().pattern (0) == before && e->sequencer().pattern (firstRhythm) == rhythms[0].pattern);
}

void sendsItsClock()
{
    auto s = still();
    s.run = true;
    auto e = make (s);
    int pulses = 0;
    bool was = false;
    for (int i = 0; i < 192000; ++i)
    {
        e->tick();
        const bool high = e->patchBay().readOutput (outSync) > 2.5f;
        pulses += high && ! was ? 1 : 0;
        was = high;
    }
    CHECK (pulses >= 16 && pulses <= 17); // two seconds of sixteenths at 120
}

void madeUpPatternsAreUsable()
{
    for (std::uint32_t seed = 1; seed < 200; ++seed)
        for (const int length : { 12, 16, 32 })
        {
            const auto p = randomPattern (seed * 7919u, length, length == 12 ? 3 : 4);
            std::uint64_t all = p.accents;
            for (const auto row : p.hits)
                all |= row;
            CHECK (p.hits[bassDrum] != 0 && (all >> length) == 0);
        }
}

void write (const std::string& folder, const std::string& name, const std::vector<float>& s)
{
    std::ofstream (folder + "/" + name + ".f32", std::ios::binary).write ((const char*) s.data(), (std::streamsize) (s.size() * sizeof (float)));
}
} // namespace

int main (int argc, char** argv)
{
    std::vector<std::thread> tests;
    for (auto* test : { everyRingIsInTune, everyVoiceLastsAsMade, everyVoiceSoundsAndStops, loudnessDoesNotDependOnTheRate, hitsOverASoundingDrumDoNotClick,
                        nothingClicksWhenMoved, safeAtEverySetting, everyKnobIsHeard, everyRhythmIsAWholeBar, playsItsOwnClock, followsTheHost,
                        variationsComeInTime, fadesInAndOut, rhythmModeAddsItsVoices, tapRecordsAtTheNearestStep, sendsItsClock, madeUpPatternsAreUsable })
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
        for (int r = 0; r < numRhythms; ++r)
        {
            Settings s;
            for (int i = 0; i < numKnobs; ++i)
                s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
            s.rhythm = r;
            s.hostSync = false;
            write (argv[1], "rhythm-" + std::to_string (r), render (*make (s), (int) (4.0 * rate)));
        }
    }

    std::printf (failures == 0 ? "All RD-78 engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
