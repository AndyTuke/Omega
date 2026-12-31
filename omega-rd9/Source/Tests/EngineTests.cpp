// Unit tests for the RD-9's sound and timing. Plain executable, run by CTest.
// With a folder as argument it also writes each voice and pattern there as raw 32-bit float samples, to look at or hear.

#include "Audio/Rd9Engine.h"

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

using namespace omega::rd9;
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

std::unique_ptr<Rd9Engine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<Rd9Engine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (Rd9Engine& e, int samples)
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

constexpr int numSounds = numVoices;

// One hit of a voice at its own output, in volts.
std::vector<float> struck (int sound, float strength, double seconds, double sampleRate = rate, Settings s = still())
{
    auto e = make (s, sampleRate);
    e->hit (sound, strength);
    std::vector<float> out ((size_t) (seconds * sampleRate));
    for (auto& v : out)
    {
        e->tick();
        v = e->voiceValue (sound);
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

// What a plain hit and a fully accented one give with every knob in the middle (docs/rd9/design.md): their volts from top to
// bottom, the note, and how long until a tenth is left.
struct Typical { int sound; double plainVolts, accentVolts, hertz, from, to, shortest, longest; };
constexpr Typical chart[] = {
    { bassDrum,  0.90, 2.30, 50.0, 0.080, 0.180, 100.0, 320.0 },
    { snare,     0.80, 1.90,  0.0, 0.0,   0.0,    60.0, 220.0 },
    { lowTom,    0.80, 1.80,  0.0, 0.0,   0.0,   120.0, 600.0 },
    { midTom,    0.80, 1.80,  0.0, 0.0,   0.0,   90.0, 500.0 },
    { hiTom,     0.80, 1.80,  0.0, 0.0,   0.0,   90.0, 500.0 },
    { rimShot,   0.80, 1.80,  0.0, 0.0,   0.0,     8.0, 45.0 },
    { handClap,  0.90, 2.00,  0.0, 0.0,   0.0,    40.0, 200.0 },
    { closedHat, 0.62, 1.00,  0.0, 0.0,   0.0,    20.0, 110.0 },
    { openHat,   0.75, 1.20,  0.0, 0.0,   0.0,   150.0, 600.0 },
    { crash,     0.75, 1.70,  0.0, 0.0,   0.0,   350.0, 900.0 },
    { ride,      0.65, 1.45,  0.0, 0.0,   0.0,   350.0, 900.0 },
};

// How long until less than a tenth of it is left, in thousandths of a second.
double lasts (const std::vector<float>& s, size_t piece = 1920)
{
    const float volts = swing (s, 0, s.size());
    double ms = 0.0;
    for (size_t i = 0; i + piece < s.size(); i += 96)
        if (swing (s, i, i + piece) > 0.1f * volts)
            ms = (double) (i + piece / 2) / 96.0;
    return ms;
}

void everyVoiceIsAsTheCircuitSays()
{
    for (const auto& want : chart)
    {
        const auto full = [] { auto h = still(); h.knobs[accentLevel] = 1.0f; return h; }();
        double volts = 0.0, accentVolts = 0.0; // the free-running oscillators and the noise make each hit a little different
        for (int go = 0; go < 6; ++go)
        {
            const auto once = [&] (float strength, const Settings& s)
            {
                auto e = make (s);
                render (*e, 1733 * go);
                e->hit (want.sound, strength);
                float low = 0.0f, high = 0.0f;
                for (int i = 0; i < 30000; ++i)
                {
                    e->tick();
                    low = std::min (low, e->voiceValue (want.sound));
                    high = std::max (high, e->voiceValue (want.sound));
                }
                return (double) (high - low) / 6.0;
            };
            volts += once (plain, still());
            accentVolts += once (accented, full);
        }
        const auto s = struck (want.sound, plain, 2.0);
        const double ms = lasts (s, want.sound == rimShot || want.sound == closedHat ? 384 : 1920), note = want.hertz > 0.0 ? noteOf (s, want.from, want.to, rate) : 0.0;
        std::printf ("  %-11s %5.3f V (%4.2f)  accent %5.3f V (%4.2f)  %6.1f Hz (%6.1f)  %4.0f ms\n", voiceNames[want.sound], volts, want.plainVolts, accentVolts, want.accentVolts, note, want.hertz, ms);
        CHECK (volts > want.plainVolts / 1.2 && volts < want.plainVolts * 1.2);
        CHECK (accentVolts > want.accentVolts / 1.4 && accentVolts < want.accentVolts * 1.4);
        CHECK (want.hertz == 0.0 || std::fabs (note / want.hertz - 1.0) < 0.12);
        CHECK (ms >= want.shortest && ms <= want.longest);
    }
}

// What recordings of the original show, and its circuit's figures alone did not: the bass drum falls from far above its note
// in 15 ms with TUNE in the middle, and the snare drum is mostly drum.
void theDrumsFallAndRingAsRecorded()
{
    const auto bass = struck (bassDrum, plain, 1.0);
    struct Moment { double from, to, hertz; };
    for (const auto& m : { Moment { 0.015, 0.045, 86.0 }, Moment { 0.040, 0.080, 53.0 }, Moment { 0.075, 0.130, 49.0 } })
    {
        const double note = noteOf (bass, m.from, m.to, rate);
        std::printf ("  Bass Drum %3.0f to %3.0f ms: %.0f Hz (%.0f)\n", 1000.0 * m.from, 1000.0 * m.to, note, m.hertz);
        CHECK (std::fabs (note / m.hertz - 1.0) < 0.15);
    }
    const auto drum = struck (snare, plain, 1.0);
    double low = 0.0, all = 0.0, held = 0.0;
    const double step = 1.0 - std::exp (-2.0 * 3.14159265 * 1000.0 / rate);
    for (const float x : drum)
    {
        held += step * (x - held);
        low += held * held;
        all += (double) x * x;
    }
    std::printf ("  Snare Drum: %.0f%% of it below 1 kHz\n", 100.0 * low / all);
    CHECK (low > 0.6 * all && low < 0.95 * all);
}

// How bright each voice is a while after the blow, against its loudest octave, from the median of several recordings of the
// original: the check whose absence let through drums that were nearly square waves. Octaves of 600 to 9600 Hz, decibels.
void theTopFadesAsRecorded()
{
    struct Fade { int sound; double ms; std::array<double, 5> decibels; };
    constexpr Fade recorded[] = {
        { bassDrum, 50.0, { -41, -54, -65, -68, -73 } }, { lowTom, 50.0, { -25, -34, -41, -44, -48 } }, { midTom, 50.0, { -25, -36, -42, -45, -49 } }, { hiTom, 50.0, { -24, -35, -45, -50, -55 } },
        { snare, 50.0, { -30, -28, -21, -16, -15 } }, { snare, 160.0, { -48, -43, -37, -33, -29 } }, { closedHat, 50.0, { -24, -24, -17, -10, -9 } },
        { openHat, 200.0, { -32, -30, -28, -19, -19 } }, { crash, 400.0, { -31, -27, -22, -12, -13 } }, { ride, 400.0, { -30, -26, -23, -16, -16 } } };
    for (const auto& want : recorded)
    {
        const auto s = struck (want.sound, plain, 1.2);
        std::array<double, 7> loudest {}, then {};
        for (size_t band = 0; band < loudest.size(); ++band)
        {
            const double hz = 150.0 * std::exp2 ((double) band);
            omega::circuit::Filter one, two;
            one.tune (rate, hz, 1.41);
            two.tune (rate, hz, 1.41);
            double power = 0.0;
            for (size_t i = 0; i < s.size(); ++i)
            {
                const double x = two.process (one.process (s[i]).band).band;
                power += (x * x - power) / (0.004 * rate);
                loudest[band] = std::max (loudest[band], power);
                if (i == (size_t) ((want.ms + 4.0) * 0.001 * rate))
                    then[band] = power;
            }
        }
        const double top = *std::max_element (loudest.begin(), loudest.end());
        double off = 0.0;
        std::printf ("  %-11s %3.0f ms:", voiceNames[want.sound], want.ms);
        for (size_t i = 0; i < want.decibels.size(); ++i)
        {
            const double db = 10.0 * std::log10 (then[i + 2] / top + 1.0e-12);
            std::printf (" %4.0f (%3.0f)", db, want.decibels[i]);
            off += std::fabs (db - want.decibels[i]) / (double) want.decibels.size();
        }
        std::printf ("  off by %.1f dB\n", off);
        CHECK (off < 6.0);
    }
}

// How far each DECAY knob reaches on the original: until a hundredth of the power is left, in thousandths of a second, at both ends.
void theDecaysReachAsRecorded()
{
    struct Reach { int sound, knob; double shortest, longest; };
    for (const auto& r : { Reach { bassDrum, bassDecay, 80, 270 }, Reach { lowTom, lowDecay, 146, 320 }, Reach { midTom, midDecay, 95, 210 }, Reach { hiTom, hiDecay, 98, 212 },
                           Reach { closedHat, closedDecay, 22, 107 }, Reach { openHat, openDecay, 126, 258 } })
        for (const bool longest : { false, true })
        {
            auto s = still();
            s.knobs[(size_t) r.knob] = longest ? 1.0f : 0.0f;
            const auto hit = struck (r.sound, plain, 1.5, rate, s);
            std::vector<double> power (hit.size());
            double sum = 0.0, top = 0.0;
            size_t peakAt = 0, last = 0;
            constexpr size_t span = 960; // 10 ms
            for (size_t i = 0; i < hit.size(); ++i)
            {
                sum += (double) hit[i] * hit[i] - (i >= span ? (double) hit[i - span] * hit[i - span] : 0.0);
                power[i] = sum;
                if (sum > top) { top = sum; peakAt = i; }
            }
            for (size_t i = peakAt; i < power.size(); ++i)
                if (power[i] > 0.01 * top)
                    last = i;
            const double ms = (double) (last - peakAt) / 96.0, want = longest ? r.longest : r.shortest;
            std::printf ("  %-18s %s %4.0f ms (%4.0f)\n", knobSpecs[r.knob].name, longest ? "longest " : "shortest", ms, want);
            CHECK (ms > want / 1.35 && ms < want * 1.35);
        }
}

void theKnobsReachAsFar()
{
    const auto with = [] (int sound, int knob, float value)
    {
        auto s = still();
        s.knobs[(size_t) knob] = value;
        return struck (sound, plain, 2.5, rate, s);
    };
    for (const auto& [sound, knob] : { std::pair { (int) bassDrum, (int) bassDecay }, { (int) snare, (int) snareTone }, { (int) lowTom, (int) lowDecay }, { (int) midTom, (int) midDecay },
                                       { (int) hiTom, (int) hiDecay }, { (int) closedHat, (int) closedDecay }, { (int) openHat, (int) openDecay } })
    {
        const double shortest = lasts (with (sound, knob, 0.0f)), longest = lasts (with (sound, knob, 1.0f));
        std::printf ("  %-22s %4.0f to %4.0f ms\n", knobSpecs[knob].name, shortest, longest);
        CHECK (longest > 1.4 * shortest);
    }
    const double low = noteOf (with (bassDrum, bassPitch, 0.0f), 0.08, 0.18, rate), high = noteOf (with (bassDrum, bassPitch, 1.0f), 0.08, 0.18, rate);
    std::printf ("  Bass Drum pitch %.0f to %.0f Hz\n", low, high);
    CHECK (high > 1.8 * low);
    for (const auto& [sound, knob] : { std::pair { (int) crash, (int) crashTune }, { (int) ride, (int) rideTune } }) // a slower clock lasts longer too
        CHECK (lasts (with (sound, knob, 0.0f)) > 1.5 * lasts (with (sound, knob, 1.0f)));
}

void everyVoiceSoundsAndStops()
{
    for (int sound = 1; sound < numSounds; ++sound)
    {
        const int v = sound;
        auto e = make (still());
        CHECK (peak (render (*e, 9600)) < 1.0e-4f); // silent until struck, though its oscillators run
        e->hit (v, plain);
        const auto s = render (*e, (int) (8.0 * rate));
        const float tail = peak ({ s.end() - 9600, s.end() });
        CHECK (peak (s) > 0.03f && peak (s) < 0.95f);
        CHECK (tail < 1.0e-4f);

        auto soft = make (still()), hard = make (still());
        soft->hit (v, 0.3f);
        hard->hit (v, accented);
        const float quiet = peak (render (*soft, (int) rate)), loud = peak (render (*hard, (int) rate));
        std::printf ("  %-11s soft %.3f, plain %.3f, accented %.3f; tail %.6f\n", voiceNames[sound], (double) quiet, (double) peak (s), (double) loud, (double) tail);
        CHECK (quiet < 0.8f * peak (s) && loud > 1.1f * peak (s));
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
                auto e = make (still(), sampleRate);
                render (*e, 977 * go);
                e->hit (sound, plain);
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
            std::printf ("  %s: %.1f dB\n", voiceNames[sound], difference);
        CHECK (std::fabs (difference) < 2.0);
    }
}

void hitsOverASoundingDrumDoNotClick()
{
    for (const int sound : { (int) bassDrum, (int) lowTom, (int) midTom, (int) hiTom, (int) snare })
    {
        // Against the first hit's own snap: a second one may be as sharp as that, and no sharper.
        const auto sharpest = [sound] (int hits)
        {
            auto e = make (still());
            omega::tests::ClickFilter filter (rate);
            double most = 0.0;
            for (int h = 0; h < hits; ++h)
            {
                e->hit (sound, plain);
                for (int i = 0; i < 2400 + 331 * h; ++i)
                    most = std::max (most, std::fabs (filter.process (e->tick())));
            }
            return most;
        };
        const double db = 20.0 * std::log10 (sharpest (24) / sharpest (1));
        std::printf ("  retrigger %s: %+.1f dB against its first hit\n", voiceNames[sound], db);
        CHECK (db < 3.0);
    }
}

// Every knob thrown from end to end, and every switch, while a low note rings.
void nothingClicksWhenMoved()
{
    const auto clickWith = [] (const std::function<void (Settings&, bool)>& move, bool sent, bool tom = false)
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
            e->hit (tom ? lowTom : bassDrum, plain);
            for (int i = 0; i < 20000; ++i)
            {
                if (i == 15000 + 131 * go)
                {
                    move (s, go % 2 == 0);
                    e->setSettings (s);
                }
                const double x = e->tick(), high = std::fabs (filter.process (x));
                loud = std::max (loud, std::fabs (x));
                if (i > 14500) // after the drums' own snap, and the bass drum's fall to its note
                    click = std::max (click, high);
            }
        }
        return 20.0 * std::log10 (click / loud);
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        const bool isTom = k == lowTune || k == lowLevel || k == lowDecay;
        const double most = isTom ? -25.0 : k == cutoff ? -30.0 : -36.0; // the drums' own corners come to -31, more an octave up or with the filter opened
        const double db = clickWith ([k] (Settings& s, bool up) { s.knobs[(size_t) k] = up ? knobSpecs[k].max : knobSpecs[k].min; }, k >= attack, isTom);
        if (db >= most)
            std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
        CHECK (db < most);
    }
    struct Move { const char* name; std::function<void (Settings&, bool)> move; bool sent; };
    for (const auto& m : { Move { "SEND", [] (Settings& s, bool on) { s.sent = on ? ~0u : 0u; }, true }, Move { "ON", [] (Settings& s, bool on) { s.filterOn = on; }, true },
                           Move { "HPF", [] (Settings& s, bool on) { s.highPass = on; }, true } })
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
            s.knobs[(size_t) k] = ((corner * 2654435761u) >> (k % 29)) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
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
            if (v != closedHat || (s.soloed >> closedHat & 1u) != 0) // which would end the open one
                e->hit (v, accented);
        return render (*e, 48000);
    };
    for (int k = 0; k < volume; ++k)
    {
        const int voice = k == accentLevel ? -1 : k <= bassPitch ? bassDrum : k <= snareSnappy ? snare : k <= lowDecay ? lowTom : k <= midDecay ? midTom : k <= hiDecay ? hiTom
                        : k == rimLevel ? rimShot : k == clapLevel ? handClap : k == openDecay ? openHat : k <= closedDecay ? closedHat : k == crashLevel || k == crashTune ? crash : ride;
        auto low = still(), high = still();
        for (auto* s : { &low, &high })
            s->soloed = voice < 0 ? 0u : 1u << voice | 1u << accent;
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
std::vector<Strike> listen (Rd9Engine& e, int voice, int samples, const std::function<void (int)>& eachBlock = {})
{
    std::vector<Strike> heard;
    int since = 1 << 20;
    for (int i = 0; i < samples; ++i)
    {
        if (eachBlock && i % 512 == 0)
            eachBlock (i);
        e.tick();
        const float now = std::fabs (e.voiceValue (voice));
        if (now > 0.12f && since > 1200)
            heard.push_back ({ i, 0.0f });
        since = now > 0.12f ? 0 : since + 1;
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
        CHECK (heard.size() == 2 && (muted ? heard[1].peak < 1.4f * heard[0].peak : heard[1].peak > 1.5f * heard[0].peak));
    }
}

// A hit marked by itself is accented as much wherever the ACCENT knob is, and the other drums on the step are not.
void someHitsHaveTheirOwnAccent()
{
    std::vector<float> marked;
    for (const float knob : { 0.0f, 0.5f, 1.0f })
    {
        auto s = still();
        s.run = true;
        s.knobs[accentLevel] = knob;
        auto e = make (s);
        auto p = on (rimShot, "x...x...........");
        p.soft[rimShot] = omega::drumRow ("....x...........");
        p.hits[handClap] = omega::drumRow ("x...x...........");
        e->sequencer().setPattern (0, p);
        const auto heard = listen (*e, rimShot, 96000);
        CHECK (heard.size() == 2 && heard[1].peak > 1.3f * heard[0].peak);
        marked.push_back (heard.size() == 2 ? heard[1].peak : 0.0f);
        const auto claps = listen (*e, handClap, 192000);
        CHECK (! claps.empty());
        for (const auto& c : claps)
            CHECK (c.peak < 1.25f * claps[0].peak);
    }
    CHECK (std::fabs (marked[0] - marked[1]) < 0.02f * marked[0] && std::fabs (marked[0] - marked[2]) < 0.02f * marked[0]);
}

// Below 50 % every second step comes early and the others stay where they are, by its own clock and by the host's.
void swingGoesBothWays()
{
    constexpr double perSample = 2.0 / rate; // quarters a sample at 120
    for (const bool withHost : { false, true })
        for (const float amount : { 0.25f, 0.38f, 0.5f, 0.62f, 0.75f })
        {
            auto s = still();
            s.run = true;
            s.hostSync = withHost;
            s.knobs[omega::rd9::swing] = amount;
            auto e = make (s);
            e->sequencer().setPattern (0, on (rimShot, "x..x..x..x..x..x"));
            const auto heard = listen (*e, rimShot, (int) (3.98 * rate), [&] (int i) { if (withHost) e->setHostTransport (i * perSample, 120.0, true); });
            CHECK (heard.size() == 12);
            const int steps[] = { 0, 3, 6, 9, 12, 15 };
            for (size_t i = 0; i < heard.size() && i < 12; ++i)
            {
                const int step = steps[i % 6];
                const double wanted = 12000.0 * (step + 16.0 * (double) (i / 6) + (step % 2 == 1 ? 2.0 * amount - 1.0 : 0.0));
                CHECK (std::fabs (heard[i].at - heard[0].at - wanted) < 80.0);
            }
        }
}

// 12 dB an octave each way: two octaves past the corner a tone is some 24 dB down, not 48.
void theFilterIsAGentleOne()
{
    for (const bool highPass : { false, true })
    {
        omega::SendSectionOf<omega::TwoPoleFilter> section;
        section.prepare (rate, true, highPass);
        double sum = 0.0;
        const double hertz = highPass ? 250.0 : 4000.0;
        for (int i = 0; i < 96000; ++i)
        {
            const float in = 0.1f * (float) std::sin (2.0 * 3.141592653589793 * hertz * i / rate);
            const float out = section.process ({ in, in }, 0.0f, 0.0f, 1000.0, 0.0f).left;
            sum += i >= 48000 ? (double) out * out : 0.0;
        }
        const double dB = 10.0 * std::log10 (sum / 48000.0 / 0.005);
        CHECK (dB < -21.0 && dB > -27.0);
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
    CHECK (p.soft[rimShot] == omega::drumRow ("....x...........")); // struck hard: with an accent of its own
    CHECK (p.hits[accent] == 0);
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
    for (auto* test : { everyVoiceIsAsTheCircuitSays, theDrumsFallAndRingAsRecorded, theTopFadesAsRecorded, theDecaysReachAsRecorded, theKnobsReachAsFar, everyVoiceSoundsAndStops, loudnessDoesNotDependOnTheRate, hitsOverASoundingDrumDoNotClick,
                        nothingClicksWhenMoved, safeAtEverySetting, everyKnobIsHeard, aClosedHatShutsTheOpenOne, playsItsOwnClock, followsTheHost,
                        accentsAreForTheWholeStep, someHitsHaveTheirOwnAccent, swingGoesBothWays, theFilterIsAGentleOne, stepsRepeatAndFlam, theFillComesAndGoes, theSecondBankBorrowsItsFills, playedByHandAndRecorded, startingPatternsAreUsable })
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

    std::printf (failures == 0 ? "All RD-9 engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
