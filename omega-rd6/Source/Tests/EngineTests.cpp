// Unit tests for the RD-6's sound and timing. Plain executable, run by CTest.
// With a folder as argument it also writes each voice and pattern there as raw 32-bit float samples, to look at or hear.

#include "Audio/Rd6Engine.h"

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

using namespace omega::rd6;
constexpr double rate = 96000.0;
constexpr float plain = 1.0f, accented = 2.0f;

Settings still()
{
    Settings s;
    for (int i = 0; i < numKnobs; ++i)
        s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
    s.run = s.hostSync = false;
    return s;
}

std::unique_ptr<Rd6Engine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<Rd6Engine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (Rd6Engine& e, int samples)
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

double energy (const std::vector<float>& s)
{
    double sum = 0.0;
    for (const float x : s)
        sum += (double) x * x;
    return sum;
}

// The note a drum is playing between two moments, from its zero crossings.
double noteBetween (int voice, double from, double to, double sampleRate, float strength = plain)
{
    auto s = still();
    s.knobs[snareLevel] = 1.0f;
    auto e = make (s, sampleRate);
    e->hit (voice, strength);
    float before = 0.0f;
    double first = -1.0, last = 0.0;
    int cycles = 0;
    for (int i = 0; i < (int) (to * sampleRate); ++i)
    {
        e->tick();
        const float now = e->voiceValue (voice);
        if (before <= 0.0f && now > 0.0f && i > from * sampleRate)
        {
            last = i - now / (now - before);
            if (first < 0.0)
                first = last;
            else
                ++cycles;
        }
        before = now;
    }
    return cycles > 0 ? cycles * sampleRate / (last - first) : 0.0;
}

// ---- Sound

// 1 / (2 pi C sqrt (R R')) for each filter on the diagram.
void everyDrumIsInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
    {
        const auto near = [&] (int voice, double from, double to, double wanted)
        {
            const double heard = noteBetween (voice, from, to, sampleRate);
            if (std::fabs (heard / wanted - 1.0) >= 0.02)
                std::printf ("  %s at %.0f: %.1f Hz, wanted %.1f\n", voiceName (voice), sampleRate, heard, wanted);
            CHECK (std::fabs (heard / wanted - 1.0) < 0.02);
        };
        near (bassDrum, 0.050, 0.200, 60.0);
        near (lowTom, 0.120, 0.300, 131.8);
        near (highTom, 0.020, 0.150, 206.0);
        CHECK (noteBetween (lowTom, 0.0, 0.020, sampleRate) > 160.0); // it falls as it is struck
    }
}

// The time to a tenth of the level, by the loudness of each 5 ms: 2.3 times resistor times capacitor for the drums.
void everyVoiceLastsAsMade()
{
    struct Length { int voice; double least, most; };
    for (const auto& l : { Length { bassDrum, 70, 110 }, { snare, 35, 80 }, { lowTom, 100, 150 }, { highTom, 65, 105 }, { closedHat, 25, 60 }, { openHat, 200, 400 }, { cymbal, 200, 700 }, { clap, 60, 130 } })
    {
        auto e = make (still());
        e->hit (l.voice, plain);
        std::vector<double> loud (400);
        for (auto& piece : loud)
            for (int i = 0; i < 480; ++i)
            {
                e->tick();
                piece += std::pow ((double) e->voiceValue (l.voice), 2.0);
            }
        const double most = *std::max_element (loud.begin(), loud.end());
        double ms = 0.0;
        for (size_t i = 0; i < loud.size(); ++i)
            if (loud[i] > 0.01 * most)
                ms = 5.0 * (double) (i + 1);
        std::printf ("  %-14s lasts %.0f ms\n", voiceName (l.voice), ms);
        CHECK (ms >= l.least && ms <= l.most);
    }
}

void everyVoiceSoundsAndStops()
{
    for (int v = 0; v < numVoices; ++v)
    {
        auto e = make (still());
        CHECK (peak (render (*e, 9600)) < 1.0e-5f); // silent until struck, though its oscillators run
        e->hit (v, plain);
        const auto s = render (*e, (int) (8.0 * rate));
        const float tail = peak ({ s.end() - 9600, s.end() });
        CHECK (peak (s) > 0.03f && peak (s) < 0.95f);
        CHECK (tail < 1.0e-4f);

        auto soft = make (still()), hard = make (still());
        soft->hit (v, 0.3f);
        hard->hit (v, accented);
        const float quiet = peak (render (*soft, (int) rate)), loud = peak (render (*hard, (int) rate));
        std::printf ("  %-14s soft %.3f, plain %.3f, accented %.3f; tail %.6f\n", voiceName (v), (double) quiet, (double) peak (s), (double) loud, (double) tail);
        CHECK (quiet < 0.75f * peak (s) && loud > 1.3f * peak (s));
    }
}

// No voice drowns another: with the knobs in the middle, each at the loudest fiftieth of a second.
void theVoicesAreBalanced()
{
    double least = 1.0e9, most = 0.0;
    for (int v = 0; v < numVoices; ++v)
    {
        auto e = make (still());
        e->hit (v, plain);
        double best = 0.0;
        for (int piece = 0; piece < 10; ++piece)
            best = std::max (best, energy (render (*e, 1920)));
        const double db = 10.0 * std::log10 (best / 1920.0);
        std::printf ("  %-14s %.1f dB\n", voiceName (v), db);
        least = std::min (least, std::pow (10.0, db / 10.0));
        most = std::max (most, std::pow (10.0, db / 10.0));
    }
    CHECK (10.0 * std::log10 (most / least) < 13.0);
}

// The same loudness whatever rate the host runs at.
void loudnessDoesNotDependOnTheRate()
{
    for (int v = 0; v < numVoices; ++v)
    {
        const auto level = [v] (double sampleRate)
        {
            double sum = 0.0;
            for (int go = 0; go < 6; ++go)
            {
                auto e = make (still(), sampleRate);
                render (*e, 977 * go);
                e->hit (v, plain);
                sum += energy (render (*e, (int) (0.4 * sampleRate))) / sampleRate;
            }
            return 10.0 * std::log10 (sum);
        };
        const double difference = level (192000.0) - level (88200.0);
        if (std::fabs (difference) >= 0.5)
            std::printf ("  %s: %.1f dB\n", voiceName (v), difference);
        CHECK (std::fabs (difference) < 1.5);
    }
}

void hitsOverASoundingDrumDoNotClick()
{
    for (const int v : { (int) bassDrum, (int) lowTom, (int) highTom })
    {
        // Against the first hit's own snap: a second one may be as sharp as that, and no sharper.
        const auto sharpest = [v] (int hits)
        {
            auto e = make (still());
            omega::tests::ClickFilter filter (rate);
            double most = 0.0;
            for (int h = 0; h < hits; ++h)
            {
                e->hit (v, plain);
                for (int i = 0; i < 2400 + 331 * h; ++i)
                    most = std::max (most, std::fabs (filter.process (e->tick())));
            }
            return most;
        };
        const double db = 20.0 * std::log10 (sharpest (24) / sharpest (1));
        std::printf ("  retrigger %s: %+.1f dB against its first hit\n", voiceName (v), db);
        CHECK (db < 3.0);
    }
}

// Every knob thrown from end to end, and the pedal switched, while a low note rings.
void nothingClicksWhenMoved()
{
    const auto clickWith = [] (const std::function<void (Settings&, bool)>& move, bool pedal)
    {
        auto s = still();
        s.distortionOn = pedal;
        auto e = make (s);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, loud = 1.0e-9;
        for (int go = 0; go < 14; ++go)
        {
            e->hit (bassDrum, plain);
            for (int i = 0; i < 14000; ++i)
            {
                if (i == 3000 + 131 * go)
                {
                    move (s, go % 2 == 0);
                    e->setSettings (s);
                }
                const double x = e->tick(), high = std::fabs (filter.process (x));
                loud = std::max (loud, std::fabs (x));
                if (i > 2500) // after the drum's own snap
                    click = std::max (click, high);
            }
        }
        return 20.0 * std::log10 (click / loud);
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        const bool pedal = k == distortionLevel;
        const double db = clickWith ([k] (Settings& s, bool up) { s.knobs[(size_t) k] = up ? knobSpecs[k].max : knobSpecs[k].min; }, pedal);
        if (db >= -40.0)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < -40.0);
    }
    const double pedal = clickWith ([] (Settings& s, bool up) { s.distortionOn = up; }, false);
    std::printf ("  the pedal switched: %.1f dB\n", pedal);
    CHECK (pedal < -30.0);
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 64; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = ((corner * 2654435761u) >> (k + 3)) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        s.distortionOn = corner % 2 == 0;
        s.pattern = corner % 8;
        s.run = true;
        auto e = make (s, corner % 4 == 0 ? 192000.0 : 88200.0);
        bool good = true;
        for (int i = 0; i < 48000; ++i)
        {
            if (i % 1500 == 0)
                for (int v = 0; v < numVoices; ++v)
                    e->hit (v, accented);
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
            e->hit (v, accented);
        return render (*e, 48000);
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        if (k == tempo)
            continue;
        auto low = still(), high = still();
        low.distortionOn = high.distortionOn = k >= distortion && k <= distortionLevel;
        low.knobs[(size_t) k] = knobSpecs[k].min;
        high.knobs[(size_t) k] = knobSpecs[k].max;
        const auto a = played (low), b = played (high); // the same noise in both, so what differs is the knob
        double differs = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
            differs += std::pow ((double) a[i] - b[i], 2.0);
        if (differs <= 0.005 * energy (b))
            std::printf ("  knob %s changes nothing\n", knobSpecs[k].id);
        CHECK (differs > 0.005 * energy (b));
    }
}

// The open hi-hat rings for half a beat and is then shut, so it is longer at a slow tempo; a closed hit shuts it at once.
void theOpenHatIsShut()
{
    const auto openFor = [] (float bpm, bool closeIt)
    {
        auto s = still();
        s.knobs[tempo] = bpm;
        s.run = true;
        auto e = make (s);
        e->sequencer().setPattern (0, {});
        render (*e, (int) (3.0 * 60.0 / bpm * rate)); // so that it knows how long a step is
        e->hit (openHat, accented);
        render (*e, 4800);
        if (closeIt)
            e->hit (closedHat, 0.1f);
        render (*e, (int) (0.30 * rate));
        double left = 0.0;
        for (int i = 0; i < 4800; ++i)
        {
            e->tick();
            left += std::pow ((double) e->voiceValue (openHat), 2.0);
        }
        return left;
    };
    CHECK (openFor (60.0f, false) > 4.0 * openFor (180.0f, false));
    CHECK (openFor (60.0f, false) > 1.3 * openFor (60.0f, true));
}

// ---- Time

omega::DrumPattern on (Voice voice, const char* steps, int length = 16, int stepsPerQuarter = 4)
{
    omega::DrumPattern p;
    p.hits[(size_t) voice] = omega::drumRow (steps);
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    return p;
}

// When the low tom's trigger output fires.
std::vector<int> listen (Rd6Engine& e, int samples, const std::function<void (int)>& eachBlock = {})
{
    std::vector<int> heard;
    bool was = e.patchBay().readOutput (outLowTom) > 2.5f;
    for (int i = 0; i < samples; ++i)
    {
        if (eachBlock && i % 512 == 0)
            eachBlock (i);
        e.tick();
        const bool high = e.patchBay().readOutput (outLowTom) > 2.5f;
        if (high && ! was)
            heard.push_back (i);
        was = high;
    }
    return heard;
}

void playsItsOwnClock()
{
    auto s = still();
    auto e = make (s);
    e->sequencer().setPattern (0, on (lowTom, "x..x..x...x.x..."));
    s.run = true;
    e->setSettings (s);
    const auto heard = listen (*e, (int) (4.0 * rate));
    CHECK (heard.size() == 10);
    CHECK (! heard.empty() && heard[0] < 100); // START plays at once
    const int steps[] = { 0, 3, 6, 10, 12 };
    for (size_t i = 0; i < heard.size() && i < 10; ++i)
        CHECK (std::fabs (heard[i] - heard[0] - ((double) steps[i % 5] + 16.0 * (double) (i / 5)) * 0.125 * rate) < 40.0);
    s.run = false;
    e->setSettings (s);
    CHECK (listen (*e, 48000).empty());
}

void followsTheHost()
{
    constexpr double perSample = 2.0 / rate; // quarters a sample at 120
    auto s = still();
    s.run = s.hostSync = true;
    auto e = make (s);
    e->sequencer().setPattern (0, on (lowTom, "x.....x........."));
    const auto heard = listen (*e, (int) (4.0 / perSample), [&] (int i) { e->setSettings (s); e->setHostTransport (9.0 + i * perSample, 120.0, true); });
    CHECK (heard.size() == 2);
    if (heard.size() == 2)
    {
        CHECK (std::fabs (9.0 + heard[0] * perSample - 9.5) < 0.006);
        CHECK (std::fabs (9.0 + heard[1] * perSample - 12.0) < 0.006);
    }
    auto stopped = make (s);
    CHECK (listen (*stopped, 48000, [&] (int) { stopped->setSettings (s); stopped->setHostTransport (3.0, 120.0, false); }).empty());
}

// PATTERN WRITE: TAP records at the nearest step. PATTERN PLAY: it starts the pattern again.
void tapDoesWhatItsModeSays()
{
    auto s = still();
    s.writing = s.run = true;
    s.voice = lowTom;
    auto e = make (s);
    e->sequencer().setPattern (0, {});
    render (*e, 24000 + 2000);
    e->tap(); // just after step 3
    render (*e, 24000 - 2500);
    e->tap(); // just before step 5
    e->tick();
    CHECK (e->sequencer().pattern (0).hits[lowTom] == omega::drumRow ("..x.x..........."));

    s.writing = false;
    e->setSettings (s);
    render (*e, 30000);
    const auto before = e->sequencer().pattern (0);
    e->tap();
    render (*e, 13000);
    CHECK (e->playingStep() == 0 || e->playingStep() == 1);
    CHECK (e->sequencer().pattern (0) == before);
}

void triggersAndClockComeOut()
{
    auto s = still();
    s.run = true;
    auto e = make (s);
    e->sequencer().setPattern (0, on (highTom, "x..............."));
    int pulses = 0, highSamples = 0;
    bool was = false;
    for (int i = 0; i < 192000; ++i)
    {
        e->tick();
        const bool high = e->patchBay().readOutput (outSync) > 2.5f;
        pulses += high && ! was ? 1 : 0;
        was = high;
        highSamples += e->patchBay().readOutput (outHighTom) > 2.5f ? 1 : 0;
        CHECK (e->patchBay().readOutput (outLowTom) < 2.5f);
    }
    CHECK (pulses >= 16 && pulses <= 17);                       // two seconds of sixteenths at 120
    CHECK (highSamples >= 1920 && highSamples <= 2 * 1920 + 2); // 20 ms a hit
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
    for (int i = 0; i < (int) beats.size(); ++i)
    {
        const auto p = startingPattern (i);
        std::uint64_t all = p.accents;
        for (const auto row : p.hits)
            all |= row;
        CHECK ((all & 1) != 0 && (all >> p.length) == 0);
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
    for (auto* test : { everyDrumIsInTune, everyVoiceLastsAsMade, everyVoiceSoundsAndStops, theVoicesAreBalanced, loudnessDoesNotDependOnTheRate, hitsOverASoundingDrumDoNotClick,
                        nothingClicksWhenMoved, safeAtEverySetting, everyKnobIsHeard, theOpenHatIsShut, playsItsOwnClock, followsTheHost, tapDoesWhatItsModeSays,
                        triggersAndClockComeOut, madeUpPatternsAreUsable })
        tests.emplace_back (test);
    for (auto& t : tests)
        t.join();

    if (argc > 1)
    {
        for (int v = 0; v < numVoices; ++v)
        {
            auto e = make (still());
            e->hit (v, plain);
            write (argv[1], "voice-" + std::to_string (v), render (*e, (int) rate));
        }
        for (int i = 0; i < (int) beats.size(); ++i)
        {
            auto s = still();
            s.pattern = i;
            s.run = true;
            write (argv[1], "pattern-" + std::to_string (i), render (*make (s), (int) (4.0 * rate)));
        }
    }

    std::printf (failures == 0 ? "All RD-6 engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
