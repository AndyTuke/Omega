// Unit tests for the LmDrum's circuit and voices. Plain executable, run by CTest.
// With a folder as argument it also writes each voice and a short beat there as raw 32-bit float samples, to look at or hear.

#include "Audio/LmDrumCircuit.h"
#include "Audio/LmDrumEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::atomic<int> failures { 0 }; // the tests run side by side

using namespace omega::lmdrum;
constexpr double rate = 96000.0;

Settings still()
{
    Settings s;
    for (int i = 0; i < numKnobs; ++i)
        s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
    return s;
}

std::unique_ptr<LmDrumEngine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<LmDrumEngine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (LmDrumEngine& e, int samples)
{
    std::vector<float> out ((size_t) samples);
    for (auto& v : out)
        v = e.tick();
    return out;
}

std::vector<float> renderHit (int voice, const Settings& s, double seconds, float velocity = 1.0f, double sampleRate = rate)
{
    auto e = make (s, sampleRate);
    e->hit (voice, velocity);
    return render (*e, (int) (seconds * sampleRate));
}

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float v : s)
        m = std::max (m, std::fabs (v));
    return m;
}

double energy (const std::vector<float>& s, size_t from = 0)
{
    double sum = 0.0;
    for (size_t i = from; i < s.size(); ++i)
        sum += (double) s[i] * s[i];
    return sum;
}

// Seconds until a sound has fallen below a share of its peak for good.
double lengthOf (const std::vector<float>& s, float share)
{
    const float limit = share * peak (s);
    size_t last = 0;
    for (size_t i = 0; i < s.size(); ++i)
        if (std::fabs (s[i]) > limit)
            last = i;
    return (double) last / rate;
}

double strongest (const std::vector<float>& s, double low, double high)
{
    double best = 0.0, at = 0.0;
    for (double hz = low; hz < high; hz *= 1.004)
    {
        const double c = 2.0 * std::cos (6.283185307179586 * hz / rate); // Goertzel's way: one frequency, no sines
        double a = 0.0, b = 0.0;
        for (const float x : s)
        {
            const double n = x + c * a - b;
            b = a;
            a = n;
        }
        if (const double p = a * a + b * b - c * a * b; p > best)
        {
            best = p;
            at = hz;
        }
    }
    return at;
}

bool close (double a, double b, double share) { return std::fabs (a / b - 1.0) <= share; }

// ---- The circuit

// Against the diagram's own arithmetic, done by hand (docs/lmdrum/design.md).
void circuitGivesTheDiagramsFigures()
{
    CHECK (close (circuit::snareClockHz (0.25, 0.0), 23300.0, 0.01));
    CHECK (close (circuit::snareClockHz (0.35, 0.0), 28700.0, 0.01));
    CHECK (close (circuit::tomClockHz (0.40, 0.0), 34340.0, 0.01));
    CHECK (circuit::tomClockHz (0.0, -5.0) == 8000.0 && circuit::tomClockHz (1.0, 5.0) == 80000.0); // the diodes
    CHECK (close (circuit::tomClockHz (0.2, 1.0) - circuit::tomClockHz (0.2, 0.0), 14400.0 / 1.1, 0.001));

    CHECK (close (circuit::filterHz (150.0, 0.0), 1440.0, 0.02) && close (circuit::filterHz (330.0, 0.0), 656.0, 0.02));
    CHECK (circuit::filterHz (150.0, 0.95) > 50000.0 && circuit::filterHz (330.0, 0.95) > 20000.0);

    CHECK (close (circuit::settlingShare (2700.0, 35000.0), 0.40, 0.03));
    CHECK (close (circuit::settlingShare (1000.0, 35000.0), 0.75, 0.03));
    CHECK (circuit::settlingShare (330.0, 35000.0) > 0.98);

    CHECK (close (circuit::mixerGain (bassOut, 1.0), 0.88, 0.02));
    CHECK (close (circuit::mixerGain (hiHatOut, 1.0), 0.28, 0.03));
    CHECK (close (circuit::mixerGain (rideOut, 1.0), 0.17, 0.03));
    CHECK (close (circuit::mixerGain (clapsOut, 1.0), 0.44, 0.03));
    CHECK (circuit::mixerGain (bassOut, 0.0) < 1.0e-6);
}

// ---- The voices

void everyVoiceSoundsAndStops()
{
    for (int v = 0; v < numVoices; ++v)
    {
        auto e = make (still());
        CHECK (peak (render (*e, 4800)) == 0.0f); // silent until struck
        e->hit (v, 1.0f);
        const auto s = render (*e, (int) (1.6 * rate));
        std::printf ("  voice %2d: peak %.3f, energy %6.1f, to -40 dB %.0f ms\n", v, (double) peak (s), energy (s), 1000.0 * lengthOf (s, 0.01f));
        CHECK (peak (s) > 0.04f && peak (s) < 0.7f);
        CHECK (peak ({ s.end() - 4800, s.end() }) < 1.0e-4f);
        CHECK (close (peak (renderHit (v, still(), 1.0, 0.5f)), 0.25 * peak (s), 0.1)); // -12 dB at half velocity
        CHECK (peak (renderHit (v, still(), 0.2, 0.0f)) == 0.0f);
    }
}

// The same loudness, pitch and length whatever rate the host runs at.
void doesNotDependOnTheRate()
{
    for (const int v : { (int) bass, (int) snare, (int) loTom, (int) crash, (int) tambourine })
    {
        const double at96 = energy (renderHit (v, still(), 1.2)) / 96000.0;
        for (const double sampleRate : { 88200.0, 192000.0 })
        {
            const double db = 10.0 * std::log10 (energy (renderHit (v, still(), 1.2, 1.0f, sampleRate)) / sampleRate / at96);
            if (std::fabs (db) > 0.5)
                std::printf ("  voice %d at %.0f Hz: %.2f dB\n", v, sampleRate, db);
            CHECK (std::fabs (db) < 0.5);
        }
    }
}

// Tuning is the clock's: pitch and length move together, and the jack adds to the knob.
void tuningChangesPitchAndLength()
{
    auto low = still(), high = still();
    low.knobs[midTomTune] = 0.2f;
    high.knobs[midTomTune] = 0.8f;
    const double wanted = circuit::tomClockHz (0.8, 0.0) / circuit::tomClockHz (0.2, 0.0);
    const auto deep = renderHit (midTom, low, 0.6), bright = renderHit (midTom, high, 0.6);
    CHECK (close (strongest (bright, 60.0, 400.0) / strongest (deep, 40.0, 200.0), wanted, 0.08));

    auto e = make (low);
    e->patchBay().setExternal (inTomCv, 1);
    e->patchBay().resolveIfChanged();
    e->patchBay().writeExternal (inTomCv, 2.0f);
    e->tick();
    e->hit (midTom, 1.0f);
    CHECK (close (strongest (render (*e, (int) (0.6 * rate)), 40.0, 400.0) / strongest (deep, 40.0, 200.0),
                  circuit::tomClockHz (0.2, 2.0) / circuit::tomClockHz (0.2, 0.0), 0.08));

    // The three toms are one recording, the congas another: only the clock tells them apart.
    const double hi = strongest (renderHit (hiTom, still(), 0.5), 60.0, 400.0), mid = strongest (renderHit (midTom, still(), 0.5), 60.0, 400.0),
                 lo = strongest (renderHit (loTom, still(), 0.5), 60.0, 400.0);
    std::printf ("  toms at %.0f, %.0f and %.0f Hz\n", hi, mid, lo);
    CHECK (hi > 1.1 * mid && mid > 1.1 * lo);
}

void hatsShareOneCounter()
{
    auto shortest = still(), longest = still();
    shortest.knobs[hatDecay] = 0.0f;
    longest.knobs[hatDecay] = 1.0f;
    const double tight = lengthOf (renderHit (closedHat, shortest, 0.8), 0.03f), loose = lengthOf (renderHit (closedHat, longest, 0.8), 0.03f),
                 open = lengthOf (renderHit (openHat, still(), 0.8), 0.03f);
    std::printf ("  hats: %.0f to %.0f ms closed, %.0f ms open\n", 1000.0 * tight, 1000.0 * loose, 1000.0 * open);
    CHECK (tight < 0.08 && loose > 2.0 * tight && open > loose);

    // Closing chokes the open one.
    auto e = make (still());
    e->hit (openHat, 1.0f);
    render (*e, 4800);
    e->hit (closedHat, 0.3f);
    const auto rest = render (*e, 48000);
    CHECK (energy (rest, 24000) < 1.0e-5);
}

// One counter plays one drum: the last one struck.
void sharedCountersCutEachOther()
{
    struct Pair { int first, second, channel; };
    for (const Pair p : { Pair { snare, sidestick, snareOut }, { sidestick, snare, sidestickOut }, { loTom, hiConga, loTomOut }, { loConga, midTom, loCongaOut } })
    {
        auto e = make (still());
        e->hit (p.first, 1.0f);
        render (*e, 1500);
        e->hit (p.second, 1.0f);
        render (*e, 300); // the cut one is let down within 2 ms
        CHECK (e->channelValue (p.channel) == 0.0f);
    }
    auto e = make (still()); // any others sound together
    for (const int v : { (int) bass, (int) snare, (int) openHat, (int) midTom, (int) ride, (int) crash, (int) cabasa, (int) tambourine, (int) cowbell, (int) claps })
        e->hit (v, 1.0f);
    render (*e, 1900);
    int sounding = 0;
    for (int c = 0; c < numChannels; ++c)
        sounding += e->channelValue (c) != 0.0f ? 1 : 0;
    CHECK (sounding == 10);
}

// The filter closes behind a hit: the bass and toms lose their top as they ring.
void filterClosesBehindTheHit()
{
    for (const int v : { (int) bass, (int) loTom })
    {
        const auto s = renderHit (v, still(), 0.4);
        omega::tests::ClickFilter top (rate);
        double early = 0.0, late = 0.0;
        for (size_t i = 0; i < s.size(); ++i)
        {
            const double x = top.process (s[i]);
            if (i < 960)
                early += x * x;
            else if (i > 12000)
                late += x * x;
        }
        std::printf ("  voice %d above 2 kHz: %.0f dB after 125 ms\n", v, 10.0 * std::log10 (late / early));
        CHECK (late < 1.0e-4 * early);
    }
}

// ---- Clicks and safety

// A tom or conga cut off by another whose slider is down, so only the cut is heard and not the new blow.
void cuttingADrumOffDoesNotClick()
{
    for (const int v : { (int) loTom, (int) loConga })
    {
        auto s = still();
        s.knobs[hiTomOut] = 0.0f;
        auto e = make (s);
        double click = 0.0, loud = 1.0e-9;
        for (int go = 0; go < 16; ++go)
        {
            omega::tests::ClickFilter filter (rate);
            const int cut = 6000 + 137 * go;
            e->hit (v, 1.0f);
            for (int i = 0; i < 12000; ++i)
            {
                if (i == cut)
                    e->hit (hiTom, 1.0f);
                const double x = e->tick(), high = filter.process (x);
                loud = std::max (loud, std::fabs (x));
                if (i >= cut)
                    click = std::max (click, std::fabs (high));
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        std::printf ("  voice %d cut off: %.1f dB\n", v, db);
        CHECK (db < -40.0);
    }
}

// Every knob thrown from end to end while a low drum rings.
void nothingClicksWhenMoved()
{
    for (int k = 0; k < numKnobs; ++k)
    {
        auto s = still();
        auto e = make (s);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, loud = 1.0e-9;
        for (int go = 0; go < 10; ++go)
        {
            const bool tom = k >= snareTune && k <= loCongaTune;
            e->hit (tom ? loTom : bass, 1.0f);
            for (int i = 0; i < 14000; ++i)
            {
                const int moved = 5000 + 131 * go; // the blow is over and the filter nearly shut
                if (i == moved)
                {
                    s.knobs[(size_t) k] = go % 2 == 0 ? knobSpecs[k].max : knobSpecs[k].min;
                    e->setSettings (s);
                }
                const double x = e->tick(), high = filter.process (x);
                loud = std::max (loud, std::fabs (x));
                if (i >= moved)
                    click = std::max (click, std::fabs (high));
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        // A drum that leaps five times higher brings its own top with it.
        const double limit = k >= snareTune && k != hatDecay && k != volume ? -30.0 : -40.0;
        if (db > limit)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < limit);
    }
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 32; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = ((corner * 2654435761u) >> (k + 3)) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        auto e = make (s);
        bool good = true;
        for (int i = 0; i < 24000; ++i)
        {
            if (i % 1500 == 0)
                for (int v = 0; v < numVoices; ++v)
                    e->hit ((v + i / 1500) % numVoices, 1.0f);
            const float x = e->tick();
            good = good && std::isfinite (x) && std::fabs (x) <= 1.0f;
        }
        CHECK (good);
    }
}

// ---- MIDI and jacks

void triggersPlay()
{
    for (int v = 0; v < numVoices; ++v)
    {
        const int channel = v <= sidestick ? v : v <= openHat ? (int) hiHatOut : v - 1;
        auto e = make (still());
        e->patchBay().setExternal (inTrigger1 + v, 1);
        e->patchBay().resolveIfChanged();
        e->tick();
        e->patchBay().writeExternal (inTrigger1 + v, 5.0f);
        float loudest = 0.0f, others = 0.0f;
        for (int n = 0; n < 19200; ++n)
        {
            e->tick();
            for (int c = 0; c < numChannels; ++c)
                (c == channel ? loudest : others) = std::max (c == channel ? loudest : others, std::fabs (e->patchBay().readOutput (outChannel1 + c)));
        }
        CHECK (loudest > 1.5f && loudest <= 5.1f && others == 0.0f);
    }
}

void notesPlayTheirDrums()
{
    const int notes[numVoices] = { 36, 40, 37, 42, 46, 50, 47, 45, 51, 49, 69, 54, 63, 64, 56, 39 }; // Behringer's guide
    for (int v = 0; v < numVoices; ++v)
        CHECK (LmDrumEngine::voiceOfNote (notes[v]) == v);
    auto e = make (still());
    e->noteOn (60, 1.0f);
    CHECK (peak (render (*e, 4800)) == 0.0f);
    e->noteOn (36, 1.0f);
    CHECK (peak (render (*e, 4800)) > 0.1f);
}

// ---- For ears and eyes

void writeRaw (const std::string& path, const std::vector<float>& s)
{
    std::ofstream (path, std::ios::binary).write ((const char*) s.data(), (std::streamsize) (s.size() * sizeof (float)));
}

void writeSounds (const std::string& folder)
{
    const char* names[numVoices] = { "bass", "snare", "sidestick", "closed-hat", "open-hat", "hi-tom", "mid-tom", "lo-tom", "ride", "crash",
                                     "cabasa", "tambourine", "hi-conga", "lo-conga", "cowbell", "claps" };
    std::vector<float> all;
    for (int v = 0; v < numVoices; ++v)
    {
        const auto s = renderHit (v, still(), 1.2);
        writeRaw (folder + "/" + names[v] + ".f32", s);
        for (const float velocity : { 1.0f, 0.6f })
        {
            const auto one = renderHit (v, still(), v == ride || v == crash ? 1.1 : 0.55, velocity);
            all.insert (all.end(), one.begin(), one.end());
        }
    }
    writeRaw (folder + "/every-voice.f32", all);

    // Our own bar, eight times round, with a fill at the end of each four.
    struct Row { int voice; const char* steps; };
    const Row bar[] = { { bass, "X..x..X...X..x.." }, { snare, "....X.......X..o" }, { closedHat, "X.x.X.x.X.x.X..." }, { openHat, "..............x." },
                        { cabasa, "x.oxx.oxx.oxx.ox" }, { claps, "............X..." }, { cowbell, "......x...x....." } };
    const Row fill[] = { { bass, "X..x..X........." }, { snare, "....X...X.X....." }, { closedHat, "X.x.X.x........." }, { hiTom, "..........X.x..." },
                         { midTom, "............X..." }, { loTom, "..............Xx" }, { hiConga, ".......x........" } };
    auto e = make (still());
    std::vector<float> beat;
    for (int n = 0; n < 8; ++n)
        for (int step = 0; step < 16; ++step)
        {
            const auto play = [&] (const Row& r)
            {
                const char c = r.steps[step];
                if (c != '.' && ! (r.voice == cowbell && n < 4))
                    e->hit (r.voice, c == 'X' ? 1.0f : c == 'x' ? 0.75f : 0.5f);
            };
            if (n % 4 == 3) { for (const auto& r : fill) play (r); }
            else            { for (const auto& r : bar) play (r); }
            if (n % 4 == 0 && step == 0)
                e->hit (crash, 0.9f);
            const auto s = render (*e, (int) (rate * 60.0 / 112.0 / 4.0));
            beat.insert (beat.end(), s.begin(), s.end());
        }
    const auto end = render (*e, (int) rate);
    beat.insert (beat.end(), end.begin(), end.end());
    writeRaw (folder + "/beat.f32", beat);
}
} // namespace

int main (int argc, char** argv)
{
    std::vector<std::thread> tests;
    for (auto* test : { circuitGivesTheDiagramsFigures, everyVoiceSoundsAndStops, doesNotDependOnTheRate, tuningChangesPitchAndLength, hatsShareOneCounter,
                        sharedCountersCutEachOther, filterClosesBehindTheHit, cuttingADrumOffDoesNotClick, nothingClicksWhenMoved, safeAtEverySetting,
                        triggersPlay, notesPlayTheirDrums })
        tests.emplace_back (test);
    for (auto& t : tests)
        t.join();
    if (argc > 1)
        writeSounds (argv[1]);

    std::printf (failures == 0 ? "All LmDrum engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
