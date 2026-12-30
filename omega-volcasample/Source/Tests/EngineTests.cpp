// Unit tests for the Volca Sample's sounds, its sequencer and its timing. Plain executable, run by CTest.
// With a folder as argument it also writes its hundred recordings there, 16 bits at 31250 Hz, to look at or hear.

#include "Audio/VolcaSampleEngine.h"
#include "Audio/VolcaSampleRecordings.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace
{
int failures = 0;
using namespace omega::volcasample;
constexpr double rate = 96000.0;

Settings still()
{
    Settings s;
    for (int i = 0; i < numKnobs; ++i)
        s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
    s.run = s.hostSync = false;
    return s;
}

struct Rig
{
    explicit Rig (double sampleRate = rate) : engine (std::make_unique<VolcaSampleEngine>())
    {
        engine->prepare (sampleRate);
        update();
    }
    // The machine loads a sound here as the processor does: before it is played.
    void use (int part, int place, int sequence = 0)
    {
        engine->memory().setSample (sequence, part, place);
        engine->setSample (place, recording (place));
    }
    void useTone (int part, const std::vector<std::int16_t>& data) // at the last place
    {
        engine->memory().setSample (0, part, 99);
        engine->setSample (99, data);
    }
    void set (int part, int knob, float value) { engine->memory().setKnob (0, part, knob, value); update(); }
    void update() { engine->setSettings (settings); }
    void run (bool on) { settings.run = on; update(); }
    std::vector<float> play (int samples)
    {
        std::vector<float> out ((size_t) samples);
        for (int i = 0; i < samples; ++i)
        {
            if (i % 256 == 0)
                update();
            const auto s = engine->tick();
            out[(size_t) i] = s.left + s.right;
        }
        return out;
    }
    std::unique_ptr<VolcaSampleEngine> engine;
    Settings settings = still();
};

std::vector<std::int16_t> sine (double hz, int count, double level = 0.9)
{
    std::vector<std::int16_t> v ((size_t) count);
    for (int i = 0; i < count; ++i)
        v[(size_t) i] = (std::int16_t) (32767.0 * level * std::sin (6.283185307179586 * hz * i / machineRate));
    return v;
}
float peak (const std::vector<float>& s, size_t from = 0)
{
    float m = 0.0f;
    for (size_t i = from; i < s.size(); ++i)
        m = std::max (m, std::fabs (s[i]));
    return m;
}
double levelAt (const std::vector<float>& s, double hz, double sampleRate = rate)
{
    double re = 0.0, im = 0.0, total = 0.0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const double at = 6.283185307179586 * hz * (double) i / sampleRate, w = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / (double) s.size());
        re += w * s[i] * std::cos (at);
        im += w * s[i] * std::sin (at);
        total += w;
    }
    return 2.0 * std::sqrt (re * re + im * im) / total;
}
double db (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }

// ---- The recordings

void everyRecordingIsASound()
{
    double slowest = 0.0;
    for (int i = 0; i < numPlaces; ++i)
    {
        const auto before = std::chrono::steady_clock::now();
        const auto r = recording (i);
        slowest = std::max (slowest, std::chrono::duration<double> (std::chrono::steady_clock::now() - before).count());
        int top = 0;
        double sum = 0.0;
        for (const auto v : r)
        {
            top = std::max (top, std::abs ((int) v));
            sum += v;
        }
        const bool fine = r.size() > 1500 && r.size() < 60000 && top > 28000 && std::abs (r.back()) < 400 && std::fabs (sum / (double) r.size()) < 900.0;
        if (! fine)
            std::printf ("  %d %s: %d values, top %d, last %d, middle %.0f\n", i, recordingName (i), (int) r.size(), top, r.empty() ? 0 : (int) r.back(), sum / (double) r.size());
        CHECK (fine);
    }
    std::printf ("  the slowest took %.0f ms to make\n", 1000.0 * slowest);
}

// ---- One part

void aSampleComesOutAsItWentIn()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
    {
        Rig r (sampleRate);
        const auto tone = sine (440.0, 31250);
        r.useTone (0, tone);
        r.engine->play (0);
        const auto s = r.play ((int) (0.6 * sampleRate));
        const std::vector<float> settled (s.begin() + (int) (0.05 * sampleRate), s.end());
        const double level = levelAt (settled, 440.0, sampleRate);
        CHECK (level > 0.05);
        for (const double other : { 880.0, 1320.0, 31250.0 - 440.0 })
            CHECK (db (levelAt (settled, other, sampleRate) / level) < -60.0);
    }
}

void speedFollowsSemitones()
{
    for (const double semitones : { -36.0, -12.0, 0.0, 7.0, 24.0 })
    {
        Rig r;
        const auto tone = sine (220.0, 62500);
        r.useTone (0, tone);
        r.set (0, loop, 0.0f);
        r.set (0, speed, (float) semitones);
        r.engine->play (0);
        const auto s = r.play (38400);
        const double wanted = 220.0 * std::exp2 (semitones / 12.0), there = levelAt (s, wanted);
        CHECK (there > 0.05 && there > 2.0 * levelAt (s, wanted * 1.2));
    }
}

// Half of what makes its sound: slowed down, the straight lines between the values leave a buzz above the old top.
void slowedDownItKeepsItsGrain()
{
    Rig r;
    const auto tone = sine (5000.0, 31250);
    r.useTone (0, tone);
    r.set (0, speed, -24.0f);
    r.engine->play (0);
    const auto s = r.play (48000);
    const double note = levelAt (s, 1250.0), mirror = levelAt (s, 31250.0 / 4.0 - 1250.0);
    std::printf ("  its mirror image is %.1f dB under the note\n", -db (mirror / note));
    CHECK (db (mirror / note) > -32.0 && db (mirror / note) < -18.0);
}

void startLengthAndReverse()
{
    auto halves = sine (300.0, 20000);
    const auto high = sine (3000.0, 10000);
    std::copy (high.begin(), high.end(), halves.begin() + 10000);
    const auto heard = [&] (float from, float share, bool back)
    {
        Rig r;
        r.useTone (0, halves);
        r.set (0, start, from);
        r.set (0, length, share);
        r.engine->memory().setSwitch (0, 0, reverse, back);
        r.engine->play (0);
        const auto s = r.play (24000); // a quarter of a second: less than the first half
        return db (levelAt (s, 300.0) / levelAt (s, 3000.0));
    };
    CHECK (heard (0.0f, 1.0f, false) > 20.0);
    CHECK (heard (0.5f, 1.0f, false) < -20.0);
    CHECK (heard (0.0f, 1.0f, true) < -20.0);
    CHECK (heard (0.0f, 0.5f, true) > 20.0);

    Rig r;
    r.useTone (0, halves);
    r.set (0, length, 0.1f);
    r.engine->play (0);
    r.play ((int) (0.07 * rate));
    CHECK (! r.engine->isSounding (0)); // 64 ms
    r.engine->memory().setSwitch (0, 0, loop, true);
    r.engine->play (0);
    CHECK (peak (r.play ((int) rate), 90000) > 0.05f); // round and round
    r.engine->stopLoops();
    r.play (2000);
    CHECK (peak (r.play (2000)) < 1.0e-4f);
}

void envelopesAndFilter()
{
    const auto tone = sine (1000.0, 120000);
    const auto after = [&] (std::initializer_list<std::pair<int, float>> knobs, double seconds)
    {
        Rig r;
        r.useTone (0, tone);
        for (const auto& [k, v] : knobs)
            r.set (0, k, v);
        r.engine->play (0);
        r.play ((int) (seconds * rate));
        return (double) peak (r.play (960));
    };
    const double full = after ({}, 0.5);
    CHECK (std::fabs (db (after ({ { ampDecay, 0.5f } }, 0.17) / full) + 30.0) < 2.5); // 340 ms to 60 dB down
    CHECK (std::fabs (after ({ { ampAttack, 0.9f } }, 0.67) / full - 0.5) < 0.06);     // 1.35 s to the top
    CHECK (std::fabs (db (after ({ { level, 0.5f } }, 0.1) / full) + 12.0) < 0.5);
    CHECK (db (after ({ { hiCut, 0.2f } }, 0.1) / full) < -20.0);
    CHECK (std::fabs (db (after ({ { hiCut, 0.99f } }, 0.1) / full)) < 0.5);

    // The pitch envelope starts high and comes back.
    Rig r;
    r.useTone (0, tone);
    r.set (0, pitchAmount, 0.5f);
    r.set (0, pitchDecay, 0.2f);
    r.engine->play (0);
    r.play ((int) (0.2 * rate));
    const auto later = r.play (9600);
    CHECK (levelAt (later, 1000.0) > 5.0 * levelAt (later, 1100.0));
}

void panAndReverb()
{
    Rig r;
    const auto tone = sine (700.0, 60000);
    r.useTone (0, tone);
    r.set (0, pan, -1.0f);
    r.engine->play (0);
    float left = 0.0f, right = 0.0f;
    for (int i = 0; i < 9600; ++i)
    {
        const auto s = r.engine->tick();
        left = std::max (left, std::fabs (s.left));
        right = std::max (right, std::fabs (s.right));
    }
    CHECK (left > 0.1f && right < 1.0e-3f);

    // The tank rings on for under two seconds, and only for a part that is sent there.
    for (const bool sent : { false, true })
    {
        Rig t;
        t.use (0, 25);
        t.engine->memory().setSwitch (0, 0, reverb, sent);
        t.settings.knobs[reverbMix] = 1.0f;
        t.update();
        t.engine->play (0);
        t.play ((int) (0.25 * rate));
        const float rings = peak (t.play ((int) (0.1 * rate)));
        t.play ((int) (1.8 * rate));
        const float over = peak (t.play ((int) (0.1 * rate)));
        if (sent)
            std::printf ("  the tank at 0.3 s: %.1f dB, at 2.2 s: %.1f dB\n", db (rings), db (over));
        CHECK (sent ? rings > 0.004f && over < 0.001f : rings < 1.0e-4f);
    }
}

void isolatorPartsTheSound()
{
    const auto gain = [] (double hz, float low, float high)
    {
        Isolator i;
        i.prepare (rate);
        double in = 0.0, out = 0.0;
        for (int n = 0; n < 48000; ++n)
        {
            const float x = (float) std::sin (6.283185307179586 * hz * n / rate);
            const float y = i.next ({ x, x }, low, high).left;
            if (n > 9600)
            {
                in += x * x;
                out += y * y;
            }
        }
        return 0.5 * db (out / in);
    };
    for (const double hz : { 60.0, 300.0, 900.0, 3000.0, 9000.0 })
    {
        CHECK (std::fabs (gain (hz, 0.0f, 0.0f)) < 0.01);
        CHECK (std::fabs (gain (hz, 0.0045f, 0.0f)) < 0.1); // led through it, it still adds up
    }
    CHECK (std::fabs (gain (50.0, 1.0f, 0.0f) - 6.0) < 0.5 && std::fabs (gain (12000.0, 0.0f, 1.0f) - 6.0) < 0.5);
    CHECK (gain (50.0, -1.0f, 0.0f) < -40.0 && gain (12000.0, 0.0f, -1.0f) < -30.0);
    CHECK (std::fabs (gain (950.0, -1.0f, -1.0f)) < 1.5);
}

// ---- Clicks

void newHitsDoNotClick()
{
    for (const bool looped : { false, true })
    {
        Rig r;
        const auto tone = sine (80.0, 31250);
        r.useTone (0, tone);
        r.set (0, hiCut, 0.45f);
        r.engine->memory().setSwitch (0, 0, loop, looped);
        r.settings.knobs[volume] = 0.6f;
        r.update();
        const double click = omega::tests::retriggerClickDb (rate, [&] { return (double) r.engine->tick().left; }, [&] { r.engine->play (0); });
        std::printf ("  a new hit over the old one: %.1f dB\n", click);
        CHECK (click < -45.0);
    }
}

// The first hit and the third begin alike, and as sharply as the sample does.
void hitsKeepTheirPunch()
{
    Rig r;
    r.use (0, 0);
    r.engine->play (0);
    const auto first = r.play (48000);
    r.engine->play (0);
    r.play (48000);
    r.engine->play (0);
    const auto third = r.play (48000);
    // The machine takes a hit up at its next sample, so up to three of the engine's sooner or later.
    float least = 1.0f;
    for (int late = -4; late <= 4; ++late)
    {
        float apart = 0.0f;
        for (int i = 4; i < 4800; ++i)
            apart = std::max (apart, std::fabs (first[(size_t) i] - third[(size_t) (i + late)]));
        least = std::min (least, apart);
    }
    CHECK (least < 0.05f * peak (first));
}

void knobsDoNotClick()
{
    const auto tone = sine (80.0, 31250);
    const auto worst = [&] (std::function<void (Rig&, bool)> change)
    {
        Rig r;
        r.useTone (0, tone);
        r.engine->memory().setSwitch (0, 0, loop, true);
        r.set (0, hiCut, 0.45f);
        r.engine->play (0);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, top = 0.0;
        for (int i = 0; i < (int) rate; ++i)
        {
            if (i % 9600 == 4801)
                change (r, (i / 9600) % 2 == 0);
            if (i % 256 == 0)
                r.update();
            const double x = r.engine->tick().left, high = std::fabs (filter.process (x));
            if (i > 4800)
                click = std::max (click, high);
            top = std::max (top, std::fabs (x));
        }
        return db (click / top);
    };
    const std::pair<const char*, std::function<void (Rig&, bool)>> changes[] {
        { "level", [] (Rig& r, bool on) { r.engine->turn (0, level, on ? 0.2f : 1.0f); } },
        { "pan", [] (Rig& r, bool on) { r.engine->turn (0, pan, on ? -1.0f : 1.0f); } },
        { "hi cut", [] (Rig& r, bool on) { r.engine->turn (0, hiCut, on ? 0.25f : 0.45f); } },
        { "mute", [] (Rig& r, bool on) { r.settings.muted = on ? 1u : 0u; } },
        { "reverb", [] (Rig& r, bool on) { r.engine->memory().setSwitch (0, 0, reverb, on); } },
        { "reverb mix", [] (Rig& r, bool on) { r.settings.knobs[reverbMix] = on ? 1.0f : 0.0f; } },
        { "bass", [] (Rig& r, bool on) { r.settings.knobs[bass] = on ? 1.0f : -0.6f; } },
        { "treble", [] (Rig& r, bool on) { r.settings.knobs[treble] = on ? 1.0f : 0.0f; } },
        { "volume", [] (Rig& r, bool on) { r.settings.knobs[volume] = on ? 0.2f : 0.5f; } },
    };
    for (const auto& [name, change] : changes)
    {
        const double click = worst (change);
        std::printf ("  %s: %.1f dB\n", name, click);
        CHECK (click < -45.0);
    }
}

// ---- The parts together

void ninthAndTenthTakeTurnsAndEightSound()
{
    Rig r;
    for (int p = 0; p < numParts; ++p)
        r.use (p, 76); // a second long
    r.engine->play (8);
    r.play (960);
    r.engine->play (9);
    r.play (960);
    CHECK (! r.engine->isSounding (8) && r.engine->isSounding (9));
    for (int p = 0; p < 8; ++p)
    {
        r.engine->play (p);
        r.play (960);
    }
    int sounding = 0;
    for (int p = 0; p < numParts; ++p)
        sounding += r.engine->isSounding (p) ? 1 : 0;
    CHECK (sounding == VolcaSampleEngine::polyphony && ! r.engine->isSounding (9)); // the oldest gave way
}

void aNewSampleIsTakenAtOnce()
{
    Rig r;
    r.use (3, 58);
    r.engine->play (3);
    r.play (4800);
    r.engine->setSample (58, {}); // the memory it was in may be gone from now on
    r.play (4800);
    CHECK (! r.engine->isSounding (3) && peak (r.play (960)) < 1.0e-4f);
    r.engine->play (3); // an empty place
    CHECK (peak (r.play (960)) < 1.0e-4f);
}

// ---- The sequencer

struct Playing : Rig
{
    Playing()
    {
        for (int p = 0; p < 3; ++p)
            use (p, 25);
        settings.knobs[tempo] = 150.0f; // 0.1 s a step
        update();
    }
    static constexpr int step = 9600;
};

std::string onsets (const std::vector<float>& s, int step)
{
    std::string out;
    for (size_t i = 0; i + (size_t) step <= s.size(); i += (size_t) step)
        out += peak ({ s.begin() + (std::ptrdiff_t) i, s.begin() + (std::ptrdiff_t) i + step / 3 }) > 0.02f ? 'x' : '.';
    return out;
}

void patternsPlayAndCloseUp()
{
    Playing r;
    for (const int s : { 0, 3, 4, 10 })
        r.engine->sequencer().setHit (0, 0, s, true);
    r.run (true);
    CHECK (onsets (r.play (20 * Playing::step), Playing::step) == "x..xx.....x.....x..x");
    r.run (false);
    r.play (9600);
    for (int s = 5; s < 16; ++s)
        r.engine->sequencer().setSkipped (0, s, true);
    r.run (true);
    CHECK (onsets (r.play (10 * Playing::step), Playing::step) == "x..xxx..xx");
}

void motionsPlay()
{
    Playing r;
    for (int s = 0; s < 16; ++s)
        r.engine->sequencer().setHit (0, 0, s, true);
    auto& m = r.engine->memory();
    for (const int s : { 1, 2, 5 })
        m.setMove (0, 0, level, s, PartSound::stored (0.0f));
    r.run (true);
    CHECK (onsets (r.play (8 * Playing::step), Playing::step) == "x..xx.xx");
    m.setSwitch (0, 0, motion, false);
    CHECK (onsets (r.play (12 * Playing::step), Playing::step) == "xxxxxxxxxxxx");

    // A level that falls within the step is gone at its end.
    Playing t;
    const auto tone = sine (500.0, 31250);
    t.useTone (0, tone);
    t.engine->sequencer().setHit (0, 0, 0, true);
    t.engine->memory().setMove (0, 0, level, 0, PartSound::stored (1.0f));
    t.engine->memory().setMove (0, 0, levelEnd, 0, PartSound::stored (0.0f));
    t.play (4800); // the new tempo has arrived
    t.run (true);
    const auto s = t.play (Playing::step);
    const auto near = [&] (int at) { return peak ({ s.begin() + at, s.begin() + at + 480 }); };
    CHECK (near (300) > 0.1f && near (4800) < 0.4f * near (300) && near (9000) < 0.05f * near (300));
}

void turnedKnobsAreWrittenDown()
{
    Playing r;
    r.settings.recording = true;
    r.run (true);
    auto& m = r.engine->memory();
    r.play (2 * Playing::step + 4000);
    r.engine->turn (1, pan, -1.0f); // on the third step
    r.play (4 * Playing::step);
    r.engine->turn (1, pan, 1.0f);  // on the seventh
    r.engine->turn (1, start, 0.45f);
    r.play (30 * Playing::step);
    const auto at = [&] (int lane, int step) { const auto v = m.move (0, 1, lane, step); return v == 0 ? -1.0f : PartSound::shareOf (v); };
    for (int s = 0; s < 16; ++s)
    {
        const float wanted = s >= 2 && s < 6 ? 0.0f : 1.0f;
        CHECK (at (pan, s) == wanted);
        CHECK (std::fabs (at (start, s) - 0.5f) < 0.01f);
    }
    CHECK (at (panEnd, 5) == 0.0f && at (panEnd, 6) == 1.0f);
    CHECK (m.move (0, 1, level, 4) == 0 && ! m.hasMoves (0, 0));

    // Round once more without recording: the knob itself is where it was left, and nothing more is written.
    r.settings.recording = false;
    r.engine->turn (1, pan, 0.0f);
    r.play (20 * Playing::step);
    CHECK (at (pan, 3) == 0.0f && at (pan, 9) == 1.0f);
}

// All 64 steps keep what a knob does, and the sequence goes through them before it comes round.
void motionsReachAllSteps()
{
    Playing r;
    auto& e = *r.engine;
    e.sequencer().setLength (0, stepCount);
    for (const int s : { 0, 17, 40, 63 })
        e.sequencer().setHit (0, 0, s, true);
    r.settings.recording = true;
    r.run (true);
    r.play (4000);
    e.turn (1, hiCut, 0.0f); // on the first step
    r.play (39 * Playing::step);
    e.turn (1, hiCut, 1.0f); // on the fortieth
    r.play (30 * Playing::step);
    for (int s = 0; s < stepCount; ++s)
        CHECK (e.memory().move (0, 1, hiCut, s) == PartSound::stored (s < 39 ? 0.0f : 1.0f));

    Playing t;
    t.engine->sequencer().setPattern (0, e.sequencer().pattern (0));
    t.engine->memory().setMove (0, 0, level, 40, PartSound::stored (0.0f));
    t.run (true);
    std::string wanted (66, '.');
    for (const int s : { 0, 17, 63, 64 })
        wanted[(size_t) s] = 'x';
    CHECK (onsets (t.play (66 * Playing::step), Playing::step) == wanted);
}

void padsAreRecorded()
{
    Playing r;
    r.settings.recording = true;
    r.run (true);
    r.play (4 * Playing::step + 500); // just after the fifth step
    r.engine->play (2);
    r.play (3 * Playing::step - 1000); // just before the eighth: it belongs there
    r.engine->play (2);
    r.play (4000);
    CHECK (r.engine->sequencer().pattern (0).hits[2] == (1u << 4 | 1u << 7));
}

void songsPlayTheirSequencesWithTheirSounds()
{
    Playing r;
    auto& e = *r.engine;
    for (int q = 0; q < 3; ++q)
    {
        auto p = e.sequencer().pattern (q);
        p.length = 2;
        p.hits[0] = 1;
        e.sequencer().setPattern (q, p);
        e.memory().setSample (q, 0, 25);
    }
    e.memory().setKnob (1, 0, level, 0.0f); // silent in the second
    e.memory().setSong (2, { 1, 0, -1, 2 });
    r.settings.song = 2;
    r.run (true);
    CHECK (onsets (r.play (12 * Playing::step), Playing::step) == "..x.x...x.x.");
    CHECK (e.currentSequence() == 2);
    r.settings.song = -1;
    r.settings.sequence = 1;
    r.update();
    r.play (4 * Playing::step);
    CHECK (e.currentSequence() == 1);
}

void syncSocketsWork()
{
    // In: a pulse for every two steps. Out: the same, 15 ms long.
    Playing r;
    for (int s = 0; s < 16; ++s)
        r.engine->sequencer().setHit (0, 0, s, true);
    auto& bay = r.engine->patchBay();
    bay.setExternal (inSync, 1);
    bay.resolveIfChanged();
    r.run (true);
    int hits = 0, pulses = 0, high = 0;
    bool was = false;
    float quiet = 1.0f;
    for (int i = 0; i < 96000; ++i)
    {
        bay.writeExternal (inSync, i % 19200 < 960 ? 5.0f : 0.0f);
        const float loud = std::fabs (r.engine->tick().left);
        const bool on = bay.readOutput (outSync) > 2.5f;
        pulses += on && ! was ? 1 : 0;
        high += on ? 1 : 0;
        was = on;
        if (i % 9600 > 9000)
            quiet = loud;
        if (i % 9600 == 1200 && r.engine->isSounding (0))
            ++hits;
    }
    (void) quiet;
    CHECK (hits >= 8 && pulses == 5);
    CHECK (std::abs (high - 5 * 1440) < 30);
}

void followsTheSong()
{
    // Started in the middle of a song it is on the song's step.
    Playing r;
    r.engine->sequencer().setHit (0, 0, 6, true);
    r.settings.hostSync = true;
    r.settings.run = true;
    double ppq = 33.0;
    std::string seen;
    for (int block = 0; block < 400; ++block)
    {
        r.engine->setHostTransport (ppq, 150.0, true);
        r.update();
        for (int i = 0; i < 240; ++i)
            r.engine->tick();
        ppq += 240.0 / rate * 150.0 / 60.0;
        const int wanted = (int) std::floor (ppq * 4.0 + 1.0e-6) % 16, step = r.engine->playingStep();
        if (block > 2)
            CHECK (step == wanted || std::fabs (ppq * 4.0 - std::round (ppq * 4.0)) < 0.05);
    }
}

void safeAtEverySetting()
{
    std::uint32_t dice = 12345;
    const auto roll = [&] (int below) { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (int) (dice % (std::uint32_t) below); };
    Rig r;
    for (int i = 0; i < numPlaces; ++i)
        r.engine->setSample (i, recording (i));
    const std::vector<std::int16_t> tiny { 32767, -32768 };
    r.engine->setSample (50, tiny);
    r.engine->setSample (51, {});
    r.settings.run = true;
    float top = 0.0f;
    double sum = 0.0;
    int loud = 0;
    for (int go = 0; go < 6000; ++go)
    {
        auto& m = r.engine->memory();
        auto& q = r.engine->sequencer();
        const int sequence = roll (numSequences), part = roll (numParts);
        switch (roll (14))
        {
            case 0: r.engine->play (part); break;
            case 1: r.engine->turn (part, roll (numPartKnobs), (float) (roll (2001) - 1000) / (roll (4) == 0 ? 10.0f : 1000.0f)); break;
            case 2: m.setMove (sequence, part, roll (numLanes), roll (stepCount), (std::uint8_t) roll (256)); break;
            case 3: m.setSample (sequence, part, roll (numPlaces)); break;
            case 4: m.setSwitch (sequence, part, roll (numPartSwitches), roll (2) != 0); break;
            case 5: q.setHit (sequence, part, roll (stepCount), roll (3) != 0); break;
            case 6: q.setSkipped (sequence, roll (stepCount), roll (3) == 0); break;
            case 7: r.settings.sequence = sequence; break;
            case 8: r.settings.song = roll (3) == 0 ? roll (numSongs) : -1; break;
            case 9: m.setSongPlace (roll (numSongs), roll (numSongPlaces), roll (numSequences + 2) - 1); break;
            case 10: r.settings.recording = roll (2) != 0; r.settings.syncEverySecondStep = roll (2) != 0; break;
            case 11: r.settings.run = roll (5) != 0; break;
            case 12: { const int k = roll (numKnobs); r.settings.knobs[(size_t) k] = knobSpecs[k].min + (knobSpecs[k].max - knobSpecs[k].min) * (float) roll (101) * 0.01f; break; }
            default: q.jumpTo (roll (stepCount)); r.settings.muted = (std::uint32_t) roll (1024) & (std::uint32_t) roll (1024); break;
        }
        r.update();
        for (int i = roll (500); i >= 0; --i)
        {
            const auto s = r.engine->tick();
            top = std::max ({ top, std::fabs (s.left), std::fabs (s.right) });
            sum += (double) s.left + s.right;
            loud += std::fabs (s.left) > 0.001f ? 1 : 0;
        }
    }
    CHECK (std::isfinite (sum) && top <= 1.0f && loud > 100000);
}
} // namespace

int main (int count, char** arguments)
{
    const std::pair<const char*, std::function<void()>> tests[] {
        { "the recordings", everyRecordingIsASound }, { "a sample as it is", aSampleComesOutAsItWentIn }, { "speed", speedFollowsSemitones }, { "grain", slowedDownItKeepsItsGrain },
        { "start, length, reverse and loop", startLengthAndReverse }, { "envelopes and hi cut", envelopesAndFilter }, { "pan and reverb", panAndReverb }, { "the isolator", isolatorPartsTheSound },
        { "new hits", newHitsDoNotClick }, { "punch", hitsKeepTheirPunch }, { "knobs", knobsDoNotClick }, { "eight at once", ninthAndTenthTakeTurnsAndEightSound }, { "a new sample", aNewSampleIsTakenAtOnce },
        { "patterns", patternsPlayAndCloseUp }, { "motions", motionsPlay }, { "recording motions", turnedKnobsAreWrittenDown }, { "motions on 64 steps", motionsReachAllSteps }, { "recording pads", padsAreRecorded }, { "songs", songsPlayTheirSequencesWithTheirSounds },
        { "the SYNC sockets", syncSocketsWork }, { "with the song", followsTheSong }, { "any setting", safeAtEverySetting } };
    for (const auto& [name, test] : tests)
    {
        const int before = failures;
        test();
        std::printf ("%s %s\n", failures == before ? "ok  " : "FAIL", name);
    }
    if (count > 1)
        for (int i = 0; i < numPlaces; ++i)
        {
            const auto r = recording (i);
            std::ofstream (std::string (arguments[1]) + "/" + (i < 10 ? "0" : "") + std::to_string (i) + ".raw", std::ios::binary).write ((const char*) r.data(), (std::streamsize) r.size_bytes());
        }
    std::printf (failures == 0 ? "all passed\n" : "%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
