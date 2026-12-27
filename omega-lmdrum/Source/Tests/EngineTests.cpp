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
using omega::Loudness;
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

std::unique_ptr<LmDrumEngine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<LmDrumEngine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (LmDrumEngine& e, int samples) // the left side: both are the same with every pan in the middle
{
    std::vector<float> out ((size_t) samples);
    for (auto& v : out)
        v = e.tick().left;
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

    CHECK (close (circuit::mixerGains (bassOut, 1.0, 0.0).left, 0.88, 0.02));
    CHECK (close (circuit::mixerGains (hiHatOut, 1.0, 0.0).left, 0.28, 0.03));
    CHECK (close (circuit::mixerGains (rideOut, 1.0, 0.0).left, 0.17, 0.03));
    CHECK (close (circuit::mixerGains (clapsOut, 1.0, 0.0).left, 0.44, 0.03));
    CHECK (circuit::mixerGains (bassOut, 0.0, 0.0).left < 1.0e-6);

    // Pan: the same both sides in the middle, and one side shorted to ground at each end, the other up by what the loads give.
    const auto middle = circuit::mixerGains (snareOut, 1.0, 0.0), left = circuit::mixerGains (snareOut, 1.0, -1.0), right = circuit::mixerGains (snareOut, 1.0, 1.0);
    CHECK (middle.left == middle.right && left.right < 1.0e-6 && right.left < 1.0e-6 && close (left.left, right.right, 1.0e-9));
    CHECK (close (left.left / middle.left, (6.0 / 11.6) / (3.75 / 9.35), 1.0e-6)); // +2.2 dB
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
    CHECK (close (strongest (bright, 60.0, 700.0) / strongest (deep, 40.0, 200.0), wanted, 0.08));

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

// The filter closes behind a hit: the bass and toms lose their top as they ring, a tom less, as recordings of the original show.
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
        CHECK (late < (v == bass ? 1.0e-4 : 3.0e-4) * early);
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
        double click = 0.0, rest = 0.0, loud = 1.0e-9; // rest: the drum's own top, in the moment before it is cut
        for (int go = 0; go < 16; ++go)
        {
            omega::tests::ClickFilter filter (rate);
            const int cut = 6000 + 137 * go;
            e->hit (v, 1.0f);
            for (int i = 0; i < 12000; ++i)
            {
                if (i == cut)
                    e->hit (hiTom, 1.0f);
                const double x = e->tick().left, high = filter.process (x);
                loud = std::max (loud, std::fabs (x));
                if (i >= cut - 500)
                    (i < cut ? rest : click) = std::max (i < cut ? rest : click, std::fabs (high));
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        std::printf ("  voice %d cut off: %.1f dB, %.1f before\n", v, db, 20.0 * std::log10 (rest / loud));
        CHECK (db < -40.0 || click < 1.4 * rest);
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
        double click = 0.0, rest = 0.0, loud = 1.0e-9; // rest: the drum's own top, in the moment before the knob moves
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
                const double x = e->tick().right, high = filter.process (x);
                loud = std::max (loud, std::fabs (x));
                if (i >= moved - 500)
                    (i < moved ? rest : click) = std::max (i < moved ? rest : click, std::fabs (high));
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        // A drum that leaps five times higher brings its own top with it.
        const double limit = (k >= snareTune && k < hatDecay) || k == drumClock ? -30.0 : -40.0;
        if (db > limit)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < limit || click < 1.4 * rest);
    }
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 32; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = (((unsigned) (corner * 64 + k) * 2654435761u) >> 16) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        s.filterOn = corner % 2 != 0;
        s.highPass = corner % 4 == 3;
        s.sent = corner % 3 != 0 ? 0x7fffu : 0x0f0fu;
        auto e = make (s);
        bool good = true;
        for (int i = 0; i < 24000; ++i)
        {
            if (i % 1500 == 0)
                for (int v = 0; v < numVoices; ++v)
                    e->hit ((v + i / 1500) % numVoices, 1.0f);
            const auto x = e->tick();
            good = good && std::isfinite (x.left) && std::isfinite (x.right) && std::max (std::fabs (x.left), std::fabs (x.right)) <= 1.0f;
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

// ---- The sequencer

std::unique_ptr<LmDrumEngine> withPattern (const omega::DrumPattern& p, const Settings& s)
{
    auto e = make (still());
    e->sequencer().setPattern (0, p);
    e->setSettings (s);
    return e;
}

omega::DrumPattern sidestickOn (const char* steps, int length = 16)
{
    return detail::beat (length, 4, { { sidestick, steps } });
}

struct Heard { int sample; float loudest; };

// When a channel starts to sound, and how loud each time: for the sidestick, silent again well before the next step.
std::vector<Heard> listen (LmDrumEngine& e, int samples, int channel = sidestickOut)
{
    std::vector<Heard> heard;
    int quiet = 1 << 20;
    for (int i = 0; i < samples; ++i)
    {
        e.tick();
        const float v = std::fabs (e.channelValue (channel));
        if (v > 0.01f && quiet > 1500)
            heard.push_back ({ i, 0.0f });
        if (v > 0.01f)
            heard.back().loudest = std::max (heard.back().loudest, v);
        quiet = v > 0.01f ? 0 : quiet + 1;
    }
    return heard;
}

// 120 bpm: a step is 12000 samples.
Settings running()
{
    auto s = still();
    s.run = true;
    s.knobs[tempo] = 120.0f;
    return s;
}

void playsPatternsWithSoftHitsAndSwing()
{
    auto s = running();
    s.knobs[swing] = 0.62f; // each second step 0.24 of a step late
    auto e = withPattern (sidestickOn ("X..o..X...X...X."), s);
    const auto heard = listen (*e, 16 * 12000);
    const int steps[] = { 0, 3, 6, 10, 14 };
    CHECK (heard.size() == 5);
    for (size_t i = 0; i < heard.size() && i < 5; ++i)
    {
        const double wanted = 12000.0 * steps[i] + (steps[i] % 2 == 1 ? 0.24 * 12000.0 : 0.0);
        CHECK (std::fabs (heard[i].sample - heard[0].sample - wanted) < 60.0);
        CHECK (close (heard[i].loudest / heard[0].loudest, i == 1 ? 0.25 : 1.0, 0.1));
    }
    s.run = false;
    e->setSettings (s);
    CHECK (listen (*e, 48000).empty());
}

// Played by hand while it runs: on the nearest step, once, with its strength, and heard again the next time round.
void recordsWhatIsPlayed()
{
    auto s = running();
    s.recording = true;
    auto e = withPattern (sidestickOn ("................"), s);
    render (*e, 2 * 12000 + 1500);
    e->noteOn (37, 1.0f); // just after step 3
    render (*e, 3 * 12000 - 3000);
    e->noteOn (37, 0.4f); // just before step 6
    CHECK (listen (*e, 9000).size() == 1); // and not twice
    CHECK (stepOf (e->sequencer().pattern (0), sidestick, 2) == Loudness::loud);
    CHECK (stepOf (e->sequencer().pattern (0), sidestick, 5) == Loudness::soft);
    CHECK (listen (*e, 16 * 12000).size() == 2);

    // A snare on the same step takes its place: they share a counter, so only one could sound.
    omega::lmdrum::setStep (e->sequencer(), 0, snare, 2, Loudness::loud);
    CHECK (stepOf (e->sequencer().pattern (0), sidestick, 2) == Loudness::off && stepOf (e->sequencer().pattern (0), snare, 2) == Loudness::loud);

    s.recording = false;
    e->setSettings (s);
    const auto before = e->sequencer().pattern (0);
    e->noteOn (36, 1.0f);
    render (*e, 1000);
    CHECK (e->sequencer().pattern (0) == before);
}

void clickMarksTheBeats()
{
    auto s = running();
    s.click = true;
    auto e = withPattern (sidestickOn ("................"), s);
    int beats = 0, quiet = 5000, first = -1, last = 0;
    for (int i = 0; i < 16 * 12000; ++i)
    {
        const bool sounds = std::fabs (e->tick().left) > 0.05f;
        if (sounds && quiet > 2000)
        {
            ++beats;
            first = first < 0 ? i : first;
            last = i;
        }
        quiet = sounds ? 0 : quiet + 1;
    }
    CHECK (beats == 4 && std::abs (last - first - 3 * 48000) < 60); // the tempo glides to its setting at the start

    // Its own pan: at the left end the right side is silent, from the second beat on (the pan glides there during the first).
    s.knobs[clickPan] = -1.0f;
    e = withPattern (sidestickOn ("................"), s);
    float left = 0.0f, right = 0.0f;
    for (int i = 0; i < 2 * 48000; ++i)
    {
        const auto v = e->tick();
        if (i < 24000)
            continue;
        left = std::max (left, std::fabs (v.left));
        right = std::max (right, std::fabs (v.right));
    }
    CHECK (left > 0.05f && right < 0.001f);
}

void followsTheHostAndTheSyncJack()
{
    {
        auto s = running();
        s.hostSync = true;
        auto e = withPattern (sidestickOn ("....X..........."), s);
        std::vector<int> starts;
        int quiet = 1 << 20;
        for (int i = 0; i < 4 * 48000; ++i) // from step 3 of the third bar
        {
            if (i % 1024 == 0)
                e->setHostTransport (8.5 + i / 48000.0, 120.0, true);
            e->tick();
            const bool sounds = std::fabs (e->channelValue (sidestickOut)) > 0.01f;
            if (sounds && quiet > 1500)
                starts.push_back (i);
            quiet = sounds ? 0 : quiet + 1;
        }
        CHECK (starts.size() == 1 && std::abs (starts[0] - 24000) < 100);
    }
    auto e = withPattern (sidestickOn ("X.X.X.X.X.X.X.X."), running());
    e->patchBay().setExternal (inSync, 1);
    e->patchBay().resolveIfChanged();
    int plays = 0, quiet = 1 << 20;
    for (int i = 0; i < 16 * 7000; ++i)
    {
        e->patchBay().writeExternal (inSync, i % 7000 < 600 ? 5.0f : 0.0f);
        e->tick();
        const bool sounds = std::fabs (e->channelValue (sidestickOut)) > 0.01f;
        plays += sounds && quiet > 1500 ? 1 : 0;
        quiet = sounds ? 0 : quiet + 1;
    }
    CHECK (plays == 8);
}

// Our own beats: every line as long as its pattern, and never two drums of one counter on a step.
void beatsAreWellMade()
{
    for (const auto& b : beats)
    {
        const auto& p = b.pattern;
        CHECK (p.length % p.stepsPerQuarter == 0);
        for (int v = 0; v < numVoices; ++v)
        {
            const auto hits = p.hits[(size_t) v];
            CHECK (p.length == 64 || hits >> p.length == 0);
            CHECK ((p.soft[(size_t) v] & ~hits) == 0);
            for (int other = 0; other < numVoices; ++other)
                if ((sharingACounterWith (v) >> other & 1u) != 0)
                {
                    if ((hits & p.hits[(size_t) other]) != 0)
                        std::printf ("  %s: voices %d and %d on one step\n", b.name, v, other);
                    CHECK ((hits & p.hits[(size_t) other]) == 0);
                }
        }
    }
}

// ---- For ears and eyes

// ---- What the panel adds

float energy (const std::vector<float>& s, size_t from, size_t to)
{
    double sum = 0.0;
    for (size_t i = from; i < std::min (to, s.size()); ++i)
        sum += (double) s[i] * s[i];
    return (float) sum;
}

void muteAndSolo()
{
    auto s = still();
    s.muted = 1u << snareOut;
    CHECK (peak (renderHit (snare, s, 0.2)) == 0.0f && peak (renderHit (bass, s, 0.2)) > 0.1f);
    CHECK (peak (renderHit (sidestick, s, 0.2)) > 0.02f);
    s.muted = 0;
    s.soloed = 1u << bassOut | 1u << hiHatOut;
    CHECK (peak (renderHit (snare, s, 0.2)) == 0.0f && peak (renderHit (bass, s, 0.2)) > 0.1f && peak (renderHit (openHat, s, 0.2)) > 0.02f);
    s.muted = 1u << bassOut;
    CHECK (peak (renderHit (bass, s, 0.2)) == 0.0f);
}

void waveDesignerAndFilter()
{
    const auto plain = renderHit (snare, still(), 0.4);
    auto s = still();
    s.sent = 1u << snareOut;
    const auto through = renderHit (snare, s, 0.4); // both sections at rest: only the way is another
    for (size_t i = 0; i < plain.size(); ++i)
        CHECK (std::fabs (plain[i] - through[i]) < 1.0e-5f);

    const size_t start = (size_t) (0.008 * rate), late = (size_t) (0.06 * rate), end = plain.size();
    const auto shaped = [&] (float a, float b)
    {
        auto t = s;
        t.knobs[attack] = a;
        t.knobs[sustain] = b;
        const auto out = renderHit (snare, t, 0.4);
        return std::pair { energy (out, 0, start) / energy (plain, 0, start), energy (out, late, end) / energy (plain, late, end) };
    };
    const auto [hardStart, hardTail] = shaped (0.5f, 0.0f);
    const auto [softStart, softTail] = shaped (-1.0f, 0.0f);
    const auto [longStart, longTail] = shaped (0.0f, 0.4f);
    const auto [shortStart, shortTail] = shaped (0.0f, -1.0f);
    CHECK (hardStart > 1.3f && hardTail > 0.7f && hardTail < 1.4f);
    CHECK (softStart < 0.6f && softTail > 0.7f && softTail < 1.4f);
    CHECK (longTail > 1.5f && longStart > 0.7f && longStart < 1.4f);
    CHECK (shortTail < 0.4f && shortStart > 0.6f);

    s.filterOn = true;
    s.knobs[cutoff] = 300.0f;
    const auto low = renderHit (snare, s, 0.4);
    s.highPass = true;
    s.knobs[cutoff] = 6000.0f;
    const auto high = renderHit (snare, s, 0.4);
    const auto brightness = [] (const std::vector<float>& v)
    {
        double steps = 0.0;
        for (size_t i = 1; i < v.size(); ++i)
            steps += (double) (v[i] - v[i - 1]) * (v[i] - v[i - 1]);
        return (float) steps / energy (v, 0, v.size());
    };
    CHECK (brightness (low) < 0.1f * brightness (plain) && brightness (high) > 1.5f * brightness (plain));

    // A drum that is not sent is left alone.
    const auto other = renderHit (bass, s, 0.3), alone = renderHit (bass, still(), 0.3);
    for (size_t i = 0; i < other.size(); ++i)
        CHECK (std::fabs (other[i] - alone[i]) < 1.0e-5f);
}

void repeats()
{
    auto s = still();
    s.run = true;
    s.knobs[tempo] = 125.0f; // 0.12 s a step
    s.knobs[hatDecay] = 0.0f;
    const int stepSamples = (int) (0.12 * rate);
    auto e = make (s);
    omega::DrumPattern p;
    p.hits[closedHat] = 0b0000'0000'0000'1010ull; // steps 2 and 4
    e->sequencer().setPattern (0, p);
    e->sequencer().rewind();

    // Two steps round and round from step 5: 3 and 4 again and again, then the pattern where it would have been.
    std::vector<int> seen;
    for (int step = 0; step < 24; ++step)
    {
        s.trigger = step >= 4 && step < 12;
        s.stepRepeat = 2;
        e->setSettings (s);
        bool struck = false;
        float before = std::fabs (e->channelValue (hiHatOut));
        for (int i = 0; i < stepSamples; ++i)
        {
            e->tick();
            const float now = std::fabs (e->channelValue (hiHatOut));
            struck = struck || now > before + 0.05f;
            before = now;
        }
        if (struck)
            seen.push_back (step + 1);
        CHECK (e->playingStep() == step % 16 || e->playingStep() == (step + 1) % 16);
    }
    CHECK ((seen == std::vector<int> { 2, 4, 6, 8, 10, 12, 18, 20 }));

    // Four hits a step, only while held.
    s.stepRepeat = 0;
    s.noteRepeat = 4;
    s.chosen = closedHat;
    s.trigger = true;
    e = make (s);
    e->sequencer().setPattern (0, {});
    int strikes = 0;
    const auto countFor = [&] (int samples)
    {
        strikes = 0;
        float before = 0.0f, earlier = 0.0f; // the loudest of the last two milliseconds
        for (int i = 0; i < samples; i += 96)
        {
            float now = 0.0f;
            for (int j = 0; j < 96; ++j)
            {
                e->tick();
                now = std::max (now, std::fabs (e->channelValue (hiHatOut)));
            }
            if (now > 0.08f && now > 3.0f * earlier && before <= 3.0f * earlier + 0.02f) ++strikes;
            earlier = before;
            before = now;
        }
        return strikes;
    };
    countFor (stepSamples);
    const int held = countFor (8 * stepSamples);
    CHECK (held >= 30 && held <= 34);
    s.trigger = false;
    e->setSettings (s);
    countFor (stepSamples);
    CHECK (countFor (4 * stepSamples) == 0);

    // Stopped, TRIGGER alone plays the chosen drum once.
    s = still();
    s.chosen = bass;
    e = make (s);
    CHECK (peak (render (*e, 4800)) == 0.0f);
    s.trigger = true;
    e->setSettings (s);
    CHECK (peak (render (*e, 48000)) > 0.1f);
    CHECK (peak (render (*e, 48000)) < 0.001f);
}

void fillsToTheEndOfTheBar()
{
    auto s = still();
    s.run = true;
    s.knobs[tempo] = 125.0f;
    const int stepSamples = (int) (0.12 * rate);
    auto e = make (s);
    omega::DrumPattern p;
    p.length = 32;
    p.hits[ride] = ~0ull;
    e->sequencer().setPattern (0, p);
    e->sequencer().rewind();
    int fillSteps = 0, crashStep = -1;
    float loudestRide = 0.0f;
    for (int step = 0; step < 32; ++step)
    {
        if (step == 8)
            e->fill();
        float toms = 0.0f, crashes = 0.0f;
        for (int i = 0; i < stepSamples; ++i)
        {
            e->tick();
            for (int c : { snareOut, hiTomOut, midTomOut, loTomOut })
                toms = std::max (toms, std::fabs (e->channelValue (c)));
            crashes = std::max (crashes, std::fabs (e->channelValue (crashOut)));
            loudestRide = std::max (loudestRide, std::fabs (e->channelValue (rideOut)));
        }
        if (step < 8) CHECK (toms == 0.0f);
        if (step >= 8 && step < 16 && toms > 0.05f) ++fillSteps;
        if (crashes > 0.05f && crashStep < 0) crashStep = step;
    }
    CHECK (fillSteps >= 5 && crashStep == 16 && ! e->isFilling() && loudestRide > 0.0f);

    // RANDOM fills one voice's row and keeps its counter to one drum a step.
    std::uint32_t dice = 12345;
    auto& q = e->sequencer();
    q.setPattern (3, beats[6].pattern);
    randomiseVoice (q, 3, hiConga, dice);
    const auto made = q.pattern (3);
    CHECK (made.hits[hiConga] != 0 && made.hits[bass] == beats[6].pattern.hits[bass]);
    CHECK ((made.hits[hiConga] & (made.hits[hiTom] | made.hits[midTom] | made.hits[loTom])) == 0);
}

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

    // Our own beats through the sequencer, in stereo, a few bars each, with some of the drums panned.
    struct Go { int pattern; double bpm; float swing; int bars; };
    std::vector<float> stereo;
    for (const Go go : { Go { 0, 112, 0.5f, 2 }, { 14, 112, 0.5f, 1 }, { 2, 108, 0.58f, 4 }, { 5, 84, 0.5f, 2 }, { 7, 120, 0.5f, 4 }, { 9, 104, 0.54f, 4 }, { 11, 76, 0.62f, 4 } })
    {
        auto s = still();
        s.run = true;
        s.knobs[tempo] = (float) go.bpm;
        s.knobs[swing] = go.swing;
        const std::array<float, numChannels> pan { 0, 0, 0, 0.3f, 0.5f, 0, -0.5f, 0.35f, -0.35f, -0.6f, 0.6f, 0.4f, -0.4f, 0.25f, -0.15f };
        std::copy (pan.begin(), pan.end(), s.knobs.begin() + firstPan);
        auto e = make (s);
        e->sequencer().selectPattern (go.pattern);
        e->sequencer().rewind();
        for (int i = 0; i < (int) (rate * 60.0 / go.bpm * 4.0 * go.bars) + 24000; ++i)
        {
            if (i == (int) (rate * 60.0 / go.bpm * 4.0 * go.bars) - 100) // the last step has played
            {
                s.run = false;
                e->setSettings (s);
            }
            const auto v = e->tick();
            stereo.push_back (v.left);
            stereo.push_back (v.right);
        }
    }
    writeRaw (folder + "/beats-stereo.f32", stereo);
}
} // namespace

int main (int argc, char** argv)
{
    std::vector<std::thread> tests;
    for (auto* test : { circuitGivesTheDiagramsFigures, everyVoiceSoundsAndStops, doesNotDependOnTheRate, tuningChangesPitchAndLength, hatsShareOneCounter,
                        sharedCountersCutEachOther, filterClosesBehindTheHit, cuttingADrumOffDoesNotClick, nothingClicksWhenMoved, safeAtEverySetting,
                        triggersPlay, notesPlayTheirDrums, playsPatternsWithSoftHitsAndSwing, recordsWhatIsPlayed,
                        clickMarksTheBeats, followsTheHostAndTheSyncJack, beatsAreWellMade,
                        muteAndSolo, waveDesignerAndFilter, repeats, fillsToTheEndOfTheBar })
        tests.emplace_back (test);
    for (auto& t : tests)
        t.join();
    if (argc > 1)
        writeSounds (argv[1]);

    std::printf (failures == 0 ? "All LmDrum engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
