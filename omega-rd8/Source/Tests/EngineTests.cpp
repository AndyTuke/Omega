// Unit tests for the RD-8's sound and timing. Plain executable, run by CTest.
// With a folder as argument it also writes each voice and pattern there as raw 32-bit float samples, to look at or hear.

#include "Audio/Rd8Engine.h"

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

using namespace omega::rd8;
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

std::unique_ptr<Rd8Engine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<Rd8Engine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (Rd8Engine& e, int samples)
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

// Voices as the panel's strips have them, and then the five the switches change them to.
constexpr int firstSwitched = numVoices, numSounds = firstSwitched + (int) numSwitches;
int voiceOf (int sound) { return sound < numVoices ? sound : switchedVoice[sound - numVoices]; }
const char* nameOf (int sound) { return sound < numVoices ? voiceNames[sound] : switchSpecs[sound - numVoices].on; }

std::unique_ptr<Rd8Engine> makeFor (int sound, double sampleRate = rate, Settings s = still())
{
    if (sound >= numVoices)
        s.switches[(size_t) (sound - numVoices)] = true;
    return make (s, sampleRate);
}

// One hit of a voice at its own output, in volts.
std::vector<float> struck (int sound, float strength, double seconds, double sampleRate = rate, Settings s = still())
{
    auto e = makeFor (sound, sampleRate, s);
    e->hit (voiceOf (sound), strength);
    std::vector<float> out ((size_t) (seconds * sampleRate));
    for (auto& v : out)
    {
        e->tick();
        v = e->voiceValue (voiceOf (sound));
    }
    return out;
}

// From its highest to its lowest, over a stretch.
float swing (const std::vector<float>& s, size_t from, size_t to)
{
    const auto [low, high] = std::minmax_element (s.begin() + (long long) from, s.begin() + (long long) std::min (to, s.size()));
    return *high - *low;
}

// From the zero crossings between two moments.
double noteOf (const std::vector<float>& s, double from, double to, double sampleRate)
{
    double first = -1.0, last = 0.0;
    int cycles = 0;
    for (size_t i = (size_t) (from * sampleRate); i < (size_t) (to * sampleRate); ++i)
        if (s[i - 1] <= 0.0f && s[i] > 0.0f)
        {
            last = (double) i - s[i] / (s[i] - s[i - 1]);
            first < 0.0 ? (void) (first = last) : (void) ++cycles;
        }
    return cycles > 0 ? cycles * sampleRate / (last - first) : 0.0;
}

// ---- Sound

// The table in the makers' service notes, for each voice with its knobs in the middle: the volts from top to bottom of a
// plain hit and an accented one, the note, and how long until a tenth is left. "Typical and variable", it says.
struct Typical { int sound; double plainVolts, accentVolts, hertz, from, to, ms, shortest, longest; };
constexpr Typical chart[] = {
    { bassDrum,  3.5, 10.0,   56.0, 0.020, 0.080, 300.0, 200.0, 420.0 },
    { snare,     3.0, 10.0,    0.0, 0.0,   0.0,    60.0,  40.0, 85.0 },
    { lowTom,    3.5, 12.0,   90.0, 0.030, 0.150, 200.0, 140.0, 260.0 },
    { midTom,    3.0, 11.0,  135.0, 0.030, 0.100, 130.0,  90.0, 170.0 },
    { hiTom,     3.5, 12.0,  185.0, 0.030, 0.090, 100.0,  75.0, 140.0 },
    { rimShot,   3.0, 10.0,    0.0, 0.0,   0.0,    10.0,   5.0, 20.0 },
    { handClap,  4.5, 13.0,    0.0, 0.0,   0.0,   100.0,  60.0, 170.0 }, // its volts are printed the wrong way round there
    { cowbell,   3.5, 12.0,    0.0, 0.0,   0.0,    50.0,  40.0, 200.0 }, // the parts say longer than the chart: it drops, then rings
    { cymbal,    3.5,  7.0,    0.0, 0.0,   0.0,   800.0, 400.0, 1200.0 },
    { openHat,   3.5,  7.0,    0.0, 0.0,   0.0,   450.0, 350.0, 600.0 },
    { closedHat, 3.0,  6.0,    0.0, 0.0,   0.0,    50.0,  35.0, 80.0 },
    { firstSwitched + lowConga, 3.5, 12.0,  185.0, 0.020, 0.100, 180.0, 130.0, 240.0 },
    { firstSwitched + midConga, 3.0, 10.0,  280.0, 0.020, 0.080, 100.0,  70.0, 140.0 },
    { firstSwitched + hiConga,  3.5, 12.0,  400.0, 0.015, 0.060,  80.0,  60.0, 120.0 },
    { firstSwitched + claves,   2.5,  8.0, 2500.0, 0.004, 0.015,  14.0,  10.0, 20.0 }, // the chart's 25 ms is to silence: two real machines take 14
    { firstSwitched + maracas,  3.0,  5.0,    0.0, 0.0,   0.0,    30.0,  18.0, 45.0 },
};

void everyVoiceIsAsTheChartSays()
{
    for (const auto& want : chart)
    {
        const auto s = struck (want.sound, plain, 2.0), hard = struck (want.sound, accented, 0.5, rate, [] { auto h = still(); h.knobs[accent] = 1.0f; return h; }());
        const double volts = swing (s, 0, s.size()), accentVolts = swing (hard, 0, hard.size());
        const size_t piece = want.sound == rimShot || want.sound == firstSwitched + claves ? 384 : 1920; // longer than a cycle
        double ms = 0.0;
        for (size_t i = 0; i + piece < s.size(); i += 96)
            if (swing (s, i, i + piece) > 0.1 * volts)
                ms = (double) (i + piece / 2) / 96.0;
        const double note = want.hertz > 0.0 ? noteOf (s, want.from, want.to, rate) : 0.0;
        std::printf ("  %-11s %5.2f V (%4.1f)  accent %5.2f V (%4.1f)  %6.1f Hz (%6.1f)  %4.0f ms (%4.0f)\n",
                     nameOf (want.sound), volts, want.plainVolts, accentVolts, want.accentVolts, note, want.hertz, ms, want.ms);
        CHECK (volts > want.plainVolts / 1.35 && volts < want.plainVolts * 1.35);
        CHECK (accentVolts > want.accentVolts / 1.6 && accentVolts < want.accentVolts * 1.6);
        CHECK (want.hertz == 0.0 || std::fabs (note / want.hertz - 1.0) < 0.08);
        CHECK (ms >= want.shortest && ms <= want.longest);
    }
}

// What the tuning and decay knobs reach, against the same table.
void theKnobsReachAsFar()
{
    const auto note = [] (int sound, int knob, float value, double from, double to)
    {
        auto s = still();
        s.knobs[(size_t) knob] = value;
        return noteOf (struck (sound, plain, 0.3, rate, s), from, to, rate);
    };
    struct Reach { int sound, knob; double low, high, from, to; };
    for (const auto& r : { Reach { lowTom, lowTuning, 80, 100, .03, .15 }, { midTom, midTuning, 120, 160, .03, .1 }, { hiTom, hiTuning, 165, 220, .03, .09 },
                           { firstSwitched + lowConga, lowTuning, 165, 220, .02, .1 }, { firstSwitched + midConga, midTuning, 250, 310, .02, .08 }, { firstSwitched + hiConga, hiTuning, 370, 455, .015, .06 } })
    {
        const double low = note (r.sound, r.knob, 0.0f, r.from, r.to), high = note (r.sound, r.knob, 1.0f, r.from, r.to);
        std::printf ("  %-11s tunes %.0f to %.0f Hz (%.0f to %.0f)\n", nameOf (r.sound), low, high, r.low, r.high);
        CHECK (std::fabs (low / r.low - 1.0) < 0.1 && std::fabs (high / r.high - 1.0) < 0.1);
    }
    CHECK (note (bassDrum, bassTuning, 1.0f, .03, .2) > 1.8 * note (bassDrum, bassTuning, 0.0f, .03, .2));

    const auto lasts = [] (int voice, int knob, float value)
    {
        auto s = still();
        s.knobs[(size_t) knob] = value;
        const auto out = struck (voice, plain, 3.0, rate, s);
        double ms = 0.0;
        for (size_t i = 0; i + 1920 < out.size(); i += 96)
            if (swing (out, i, i + 1920) > 0.1f * swing (out, 0, out.size()))
                ms = (double) (i + 960) / 96.0;
        return ms;
    };
    CHECK (lasts (bassDrum, bassDecay, 0.0f) < 80.0 && lasts (bassDrum, bassDecay, 1.0f) > 700.0);
    CHECK (lasts (openHat, openDecay, 0.0f) < 140.0 && lasts (openHat, openDecay, 1.0f) > 500.0);
    CHECK (lasts (cymbal, cymbalDecay, 0.0f) < 400.0 && lasts (cymbal, cymbalDecay, 1.0f) > 850.0);
}

void everyVoiceSoundsAndStops()
{
    for (int sound = 1; sound < numSounds; ++sound)
    {
        const int v = voiceOf (sound);
        auto e = makeFor (sound);
        CHECK (peak (render (*e, 9600)) < 1.0e-4f); // silent until struck, though its oscillators run
        e->hit (v, plain);
        const auto s = render (*e, (int) (8.0 * rate));
        const float tail = peak ({ s.end() - 9600, s.end() });
        CHECK (peak (s) > 0.03f && peak (s) < 0.95f);
        CHECK (tail < 1.0e-4f);

        auto soft = makeFor (sound), hard = makeFor (sound);
        soft->hit (v, 0.3f);
        hard->hit (v, accented);
        const float quiet = peak (render (*soft, (int) rate)), loud = peak (render (*hard, (int) rate));
        std::printf ("  %-11s soft %.3f, plain %.3f, accented %.3f; tail %.6f\n", nameOf (sound), (double) quiet, (double) peak (s), (double) loud, (double) tail);
        CHECK (quiet < 0.8f * peak (s) && loud > 1.2f * peak (s));
    }
    auto e = make (still());
    e->hit (accent, accented);
    CHECK (peak (render (*e, 48000)) < 1.0e-4f); // an accent by itself is nothing to hear
}

// The same loudness whatever rate the host runs at.
void loudnessDoesNotDependOnTheRate()
{
    for (int sound = 1; sound < numSounds; ++sound)
    {
        const auto level = [sound] (double sampleRate)
        {
            double sum = 0.0;
            for (int go = 0; go < 6; ++go)
            {
                auto e = makeFor (sound, sampleRate);
                render (*e, 977 * go);
                e->hit (voiceOf (sound), plain);
                auto s = render (*e, (int) (0.4 * sampleRate));
                OnePole audible[2]; // the higher rate also carries what nobody hears
                for (auto& f : audible)
                    f.prepare (sampleRate, 14000.0);
                for (auto& v : s)
                    v = audible[1].low (audible[0].low (v));
                sum += energy (s) / sampleRate;
            }
            return 10.0 * std::log10 (sum);
        };
        const double difference = level (192000.0) - level (88200.0);
        if (std::fabs (difference) >= 0.5)
            std::printf ("  %s: %.1f dB\n", nameOf (sound), difference);
        CHECK (std::fabs (difference) < 2.0);
    }
}

void hitsOverASoundingDrumDoNotClick()
{
    for (const int sound : { (int) bassDrum, (int) lowTom, (int) midTom, (int) hiTom, firstSwitched + (int) lowConga })
    {
        // Against the first hit's own snap: a second one may be as sharp as that, and no sharper.
        const auto sharpest = [sound] (int hits)
        {
            auto e = makeFor (sound);
            omega::tests::ClickFilter filter (rate);
            double most = 0.0;
            for (int h = 0; h < hits; ++h)
            {
                e->hit (voiceOf (sound), plain);
                for (int i = 0; i < 2400 + 331 * h; ++i)
                    most = std::max (most, std::fabs (filter.process (e->tick())));
            }
            return most;
        };
        const double db = 20.0 * std::log10 (sharpest (24) / sharpest (1));
        std::printf ("  retrigger %s: %+.1f dB against its first hit\n", nameOf (sound), db);
        CHECK (db < 3.0);
    }
}

// Every knob thrown from end to end, and every switch, while a low note rings.
void nothingClicksWhenMoved()
{
    const auto clickWith = [] (const std::function<void (Settings&, bool)>& move, bool sent)
    {
        auto s = still();
        s.sent = sent ? ~0u : 0u;
        s.filterOn = sent;
        s.knobs[cutoff] = sent ? 800.0f : knobSpecs[cutoff].defaultValue;
        s.knobs[bassDecay] = 0.9f;
        auto e = make (s);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, loud = 1.0e-9;
        for (int go = 0; go < 14; ++go)
        {
            e->hit (bassDrum, plain);
            e->hit (lowTom, plain);
            for (int i = 0; i < 20000; ++i)
            {
                if (i == 5500 + 131 * go)
                {
                    move (s, go % 2 == 0);
                    e->setSettings (s);
                }
                const double x = e->tick(), high = std::fabs (filter.process (x));
                loud = std::max (loud, std::fabs (x));
                if (i > 5000) // after the drums' own snap and rumble
                    click = std::max (click, high);
            }
        }
        return 20.0 * std::log10 (click / loud);
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        const double db = clickWith ([k] (Settings& s, bool up) { s.knobs[(size_t) k] = up ? knobSpecs[k].max : knobSpecs[k].min; }, k >= attack);
        if (db >= -36.0)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < -36.0);
    }
    struct Move { const char* name; std::function<void (Settings&, bool)> move; bool sent; };
    for (const auto& m : { Move { "SEND", [] (Settings& s, bool on) { s.sent = on ? ~0u : 0u; }, true }, Move { "ON", [] (Settings& s, bool on) { s.filterOn = on; }, true },
                           Move { "HPF", [] (Settings& s, bool on) { s.highPass = on; }, true }, Move { "TOM / CONGA", [] (Settings& s, bool on) { s.switches[lowConga] = on; }, false } })
    {
        const double db = clickWith (m.move, m.sent);
        std::printf ("  %s switched: %.1f dB\n", m.name, db);
        CHECK (db < -36.0);
    }
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 64; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = ((corner * 2654435761u) >> (k % 29 + 3)) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        for (int i = 0; i < numSwitches; ++i)
            s.switches[(size_t) i] = (corner >> i & 1) != 0;
        s.filterOn = corner % 2 == 0;
        s.highPass = corner % 3 == 0;
        s.sent = (std::uint32_t) corner * 77u;
        s.run = true;
        auto e = make (s, corner % 4 == 0 ? 192000.0 : 88200.0);
        e->sequencer().setPattern (0, startingPattern (corner % 16));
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
    for (int k = 0; k < volume; ++k)
        for (const bool switched : { false, true })
        {
            auto low = still(), high = still();
            for (auto* s : { &low, &high })
            {
                s->soloed = k < numVoices ? 0u : 1u << (k < snareTone ? bassDrum : k < lowTuning ? snare : k < clapOffset ? lowTom + k - lowTuning : k == clapOffset ? handClap : k < openTone ? cymbal : k < closedTone ? openHat : closedHat);
                s->soloed |= s->soloed != 0 ? 1u << accent : 0u;
                s->switches.fill (switched && k != clapOffset);
            }
            low.knobs[(size_t) k] = knobSpecs[k].min;
            high.knobs[(size_t) k] = knobSpecs[k].max;
            const auto a = played (low), b = played (high); // the same noise in both, so what differs is the knob
            double differs = 0.0;
            for (size_t i = 0; i < a.size(); ++i)
                differs += std::pow ((double) a[i] - b[i], 2.0);
            if (differs <= 0.002 * energy (b))
                std::printf ("  knob %s changes nothing\n", knobSpecs[k].id);
            CHECK (differs > 0.002 * energy (b));
        }
}

void aClosedHatShutsTheOpenOne()
{
    const auto left = [] (bool closeIt)
    {
        auto e = make (still());
        e->hit (openHat, accented);
        render (*e, 4800);
        if (closeIt)
            e->hit (closedHat, plain);
        render (*e, (int) (0.15 * rate));
        double sum = 0.0;
        for (int i = 0; i < 4800; ++i)
        {
            e->tick();
            sum += std::pow ((double) e->voiceValue (openHat), 2.0);
        }
        return sum;
    };
    CHECK (left (false) > 20.0 * left (true));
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

struct Strike { int at; float peak; };

// When a short voice is struck, and how hard.
std::vector<Strike> listen (Rd8Engine& e, int voice, int samples, const std::function<void (int)>& eachBlock = {})
{
    std::vector<Strike> heard;
    int since = 1 << 20;
    for (int i = 0; i < samples; ++i)
    {
        if (eachBlock && i % 512 == 0)
            eachBlock (i);
        e.tick();
        const float now = std::fabs (e.voiceValue (voice));
        if (now > 0.15f && since > 1200)
            heard.push_back ({ i, 0.0f });
        since = now > 0.15f ? 0 : since + 1;
        if (! heard.empty())
            heard.back().peak = std::max (heard.back().peak, now);
    }
    return heard;
}

void playsItsOwnClock()
{
    auto s = still();
    auto e = make (s);
    e->sequencer().setPattern (0, on (rimShot, "x..x..x...x.x..."));
    s.run = true;
    e->setSettings (s);
    const auto heard = listen (*e, rimShot, (int) (4.0 * rate));
    CHECK (heard.size() == 10);
    CHECK (! heard.empty() && heard[0].at < 200); // START plays at once
    const int steps[] = { 0, 3, 6, 10, 12 };
    for (size_t i = 0; i < heard.size() && i < 10; ++i)
        CHECK (std::fabs (heard[i].at - heard[0].at - ((double) steps[i % 5] + 16.0 * (double) (i / 5)) * 0.125 * rate) < 40.0);
    s.run = false;
    e->setSettings (s);
    CHECK (listen (*e, rimShot, 48000).empty());
}

void followsTheHost()
{
    constexpr double perSample = 2.0 / rate; // quarters a sample at 120
    auto s = still();
    s.run = s.hostSync = true;
    auto e = make (s);
    e->sequencer().setPattern (0, on (rimShot, "x.....x........."));
    const auto heard = listen (*e, rimShot, (int) (4.0 / perSample), [&] (int i) { e->setSettings (s); e->setHostTransport (9.0 + i * perSample, 120.0, true); });
    CHECK (heard.size() == 2);
    if (heard.size() == 2)
    {
        CHECK (std::fabs (9.0 + heard[0].at * perSample - 9.5) < 0.006);
        CHECK (std::fabs (9.0 + heard[1].at * perSample - 12.0) < 0.006);
    }
    auto stopped = make (s);
    CHECK (listen (*stopped, rimShot, 48000, [&] (int) { stopped->setSettings (s); stopped->setHostTransport (3.0, 120.0, false); }).empty());
}

// The ACCENT row makes every drum on its step harder; muted, it makes none.
void accentsAreForTheWholeStep()
{
    for (const bool muted : { false, true })
    {
        auto s = still();
        s.run = true;
        s.muted = muted ? 1u << accent : 0u;
        auto e = make (s);
        auto p = on (rimShot, "x...x...........");
        p.hits[accent] = omega::drumRow ("....x...........");
        e->sequencer().setPattern (0, p);
        const auto heard = listen (*e, rimShot, 96000);
        CHECK (heard.size() == 2 && (muted ? heard[1].peak < 1.1f * heard[0].peak : heard[1].peak > 1.5f * heard[0].peak));
    }
}

void stepsRepeatAndFlam()
{
    auto s = still();
    s.run = true;
    s.knobs[flam] = 15.0f; // 30 ms
    auto e = make (s);
    auto p = on (rimShot, "x...x...x.......");
    p.twice[rimShot] = p.often[rimShot] = 0;
    p.often[rimShot] = 1u << 4; // four times
    p.flam[rimShot] = 1u << 8;
    e->sequencer().setPattern (0, p);
    const auto heard = listen (*e, rimShot, 180000);
    CHECK (heard.size() == 1 + 4 + 2);
    if (heard.size() == 7)
    {
        for (int i = 1; i < 4; ++i)
            CHECK (std::abs (heard[(size_t) i + 1].at - heard[(size_t) i].at - 3000) < 30);
        CHECK (std::abs (heard[6].at - heard[5].at - 2880) < 60 && heard[5].peak < 0.8f * heard[6].peak);
    }

    // By chance: about as often as PROB says.
    s.knobs[chance] = 0.25f;
    s.knobs[tempo] = 240.0f;
    auto maybe = make (s);
    auto q = on (rimShot, "xxxxxxxxxxxxxxxx");
    q.maybe[rimShot] = 0xffff;
    maybe->sequencer().setPattern (0, q);
    const auto some = listen (*maybe, rimShot, (int) (25.0 * rate)); // 400 steps
    CHECK (some.size() > 65 && some.size() < 140);
}

// AUTO FILL: the fill plays from the next step to the end of the bar, and the pattern goes on.
void theFillComesAndGoes()
{
    auto s = still();
    s.run = true;
    s.fill = 1;
    auto e = make (s);
    e->sequencer().setPattern (0, on (rimShot, "x...x...x...x..."));
    e->sequencer().setPattern (omega::firstDesignerFill, on (rimShot, "................"));
    e->sequencer().setPattern (omega::firstDesignerFill + 1, on (rimShot, "xxxxxxxxxxxxxxxx"));
    render (*e, 5 * 12000 + 6000); // half way through step 6
    e->fill();
    CHECK (listen (*e, rimShot, 10 * 12000).size() == 10);
    CHECK (! e->isFilling());
    CHECK (listen (*e, rimShot, 16 * 12000).size() == 4);
}

// In the second bank the first bank's fill plays, until one is written there.
void theSecondBankBorrowsItsFills()
{
    auto s = still();
    s.run = true;
    s.fill = 1;
    const auto hitsInAFill = [&] (const omega::DrumPattern& own)
    {
        auto e = make (s);
        e->sequencer().setPattern (16, on (rimShot, "x...x...x...x..."));
        e->sequencer().setPattern (omega::firstDesignerFill + 1, on (rimShot, "xxxxxxxxxxxxxxxx"));
        e->sequencer().setPattern (16 + omega::firstDesignerFill + 1, own);
        e->sequencer().selectPattern (16);
        render (*e, 5 * 12000 + 6000); // half way through step 6
        e->fill();
        return listen (*e, rimShot, 10 * 12000).size();
    };
    CHECK (hitsInAFill ({}) == 10);
    CHECK (hitsInAFill (on (rimShot, "x.x.x.x.x.x.x.x.")) == 5);
}

void playedByHandAndRecorded()
{
    auto s = still();
    s.run = s.recording = true;
    auto e = make (s);
    e->sequencer().setPattern (0, {});
    render (*e, 24000 + 2000);
    e->noteOn (37, 0.7f);       // just after step 3
    render (*e, 24000 - 2500);
    e->noteOn (37, 127.0f / 127.0f); // just before step 5
    e->tick();
    const auto p = e->sequencer().pattern (0);
    CHECK (p.hits[rimShot] == omega::drumRow ("..x.x..........."));
    CHECK (p.hits[accent] == omega::drumRow ("....x..........."));
}

void startingPatternsAreUsable()
{
    for (int i = 0; i < (int) beats.size(); ++i)
    {
        const auto p = startingPattern (i);
        std::uint64_t all = 0;
        for (size_t v = 0; v < numVoices; ++v)
        {
            all |= p.hits[v];
            CHECK (((p.maybe[v] | p.flam[v] | p.twice[v] | p.often[v]) & ~p.hits[v]) == 0);
        }
        CHECK ((all & 1) != 0 && (all >> p.length) == 0);
    }
    omega::DrumSequencer s;
    std::uint32_t dice = 99;
    for (int v = 0; v < numVoices; ++v)
        for (int go = 0; go < 50; ++go)
        {
            randomiseVoice (s, 3, v, dice);
            CHECK ((s.pattern (3).hits[(size_t) v] >> 16) == 0 && (v != bassDrum || (s.pattern (3).hits[bassDrum] & 1) != 0));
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
    for (auto* test : { everyVoiceIsAsTheChartSays, theKnobsReachAsFar, everyVoiceSoundsAndStops, loudnessDoesNotDependOnTheRate, hitsOverASoundingDrumDoNotClick,
                        nothingClicksWhenMoved, safeAtEverySetting, everyKnobIsHeard, aClosedHatShutsTheOpenOne, playsItsOwnClock, followsTheHost,
                        accentsAreForTheWholeStep, stepsRepeatAndFlam, theFillComesAndGoes, theSecondBankBorrowsItsFills, playedByHandAndRecorded, startingPatternsAreUsable })
        tests.emplace_back (test);
    for (auto& t : tests)
        t.join();

    if (argc > 1)
    {
        for (int sound = 1; sound < numSounds; ++sound)
            write (argv[1], "voice-" + std::to_string (sound), struck (sound, plain, 1.0));
        for (int i = 0; i < (int) beats.size(); ++i)
        {
            auto s = still();
            s.run = true;
            auto e = make (s);
            e->sequencer().setPattern (0, startingPattern (i));
            write (argv[1], "pattern-" + std::to_string (i), render (*e, (int) (4.0 * rate)));
        }
    }

    std::printf (failures == 0 ? "All RD-8 engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
