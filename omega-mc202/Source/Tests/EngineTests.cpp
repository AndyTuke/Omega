// The MC-202's voice, memory, player, keys and recorder, without a window or a host.
#include "Audio/Mc202Engine.h"

#include <Sequencer/Random.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <string>
#include <vector>

using namespace omega::mc202;

namespace
{
int failures = 0;
constexpr double rate = 96000.0;

Settings plain()
{
    Settings s;
    s.hostSync = false;
    s.knobs[cutoff] = 20000.0f;
    s.knobs[resonance] = s.knobs[envDepth] = s.knobs[keyFollow] = s.knobs[subLevel] = 0.0f;
    s.knobs[sustain] = 1.0f;
    s.knobs[volume] = 0.6f;
    return s;
}

struct Rig
{
    Mc202Engine engine;
    double sampleRate;
    explicit Rig (const Settings& s = plain(), bool empty = true, double r = rate) : sampleRate (r)
    {
        engine.setSettings (s);
        engine.prepare (r);
        if (empty)
        {
            Memory m;
            m.cycles = 0;
            engine.setMemory (m);
        }
    }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * sampleRate));
        for (auto& x : out)
            x = engine.tick();
        return out;
    }
    void key (Key k, bool shift = false) { engine.pressKey (k, shift); play (0.005); engine.releaseKey (k); play (0.002); }
    std::string shows() const { const auto d = engine.display(); return { d.text.begin(), d.text.end() }; }
};

// The little keyboard's keys by what is printed at them.
constexpr int whites[] = { 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26, 28, 30, 31 };
constexpr int blacks[] = { 1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25, 27, 29 };
Key stepKey (int ticks)
{
    constexpr int of[] = { 192, 96, 48, 24, 12, 6, 32, 16, 8 };
    return (Key) whites[std::find (std::begin (of), std::end (of), ticks) - std::begin (of)];
}
Key digit (int d) { return (Key) whites[d == 0 ? 18 : 8 + d]; }
Key gateKey (int k) { return (Key) blacks[k]; }
Key noteKey (int midi) { return (Key) (midi - 53); }

double loudness (const std::vector<float>& x)
{
    double sum = 0.0;
    for (float v : x)
        sum += (double) v * v;
    return std::sqrt (sum / (double) x.size());
}
double crossings (const std::vector<float>& x, double r)
{
    int n = 0;
    double first = 0, last = 0;
    for (size_t i = 1; i < x.size(); ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            last = (double) i - (double) x[i] / (double) (x[i] - x[i - 1]);
            if (n++ == 0)
                first = last;
        }
    return n < 2 ? 0.0 : (n - 1) * r / (last - first);
}

// ---- The voice ------------------------------------------------------------------------------------------------------------

void filterWhistlesInTune()
{
    for (double r : { 88200.0, 96000.0, 192000.0 })
        for (double hz : { 20.0, 200.0, 2000.0, 10000.0, 20000.0 })
        {
            omega::OtaLadder f;
            f.prepare (r);
            std::vector<float> out ((size_t) (r * std::max (0.15, 20.0 / hz)));
            f.process (1.0f, hz, 5.0f, 2.27f);
            for (int i = 0; i < (int) (r * std::max (0.1, 30.0 / hz)); ++i)
                f.process (0.0f, hz, 5.0f, 2.27f);
            for (auto& x : out)
                x = f.process (0.0f, hz, 5.0f, 2.27f);
            const double cents = 1200.0 * std::log2 (crossings (out, r) / hz);
            if (std::fabs (cents) > 20.0)
                std::printf ("  whistle at %.0f, rate %.0f: %.1f cents\n", hz, r, cents);
            CHECK (std::fabs (cents) < 20.0);
        }
    omega::OtaLadder quiet;
    quiet.prepare (96000.0);
    quiet.process (1.0f, 1000.0, 3.6f, 2.27f);
    float end = 0.0f;
    for (int i = 0; i < 48000; ++i)
        end = quiet.process (0.0f, 1000.0, 3.6f, 2.27f);
    CHECK (std::fabs (end) < 1.0e-4f); // under its edge it dies away
}

void playsInTune()
{
    for (int r = 0; r < 4; ++r)
    {
        auto s = plain();
        s.choices[range] = r;
        Rig rig (s);
        rig.engine.noteOn (60);
        rig.play (0.1);
        const double hz = crossings (rig.play (0.5), rate), want = 261.6256 * std::exp2 (r - 1);
        CHECK (std::fabs (1200.0 * std::log2 (hz / want)) < 4.0);
    }
}

void envelopeOpensAndEnds()
{
    auto s = plain();
    s.knobs[release] = 0.2f;
    Rig rig (s);
    rig.engine.noteOn (48);
    rig.play (0.1);
    const double on = loudness (rig.play (0.1));
    rig.engine.noteOff (48);
    rig.play (1.5);
    CHECK (on > 0.05);
    const auto off = rig.play (0.1);
    CHECK (loudness (off) < 1.0e-5);

    // GATE: no envelope, and silence soon after the key.
    s.choices[ampSource] = ampByGate;
    s.knobs[sustain] = 0.0f;
    s.knobs[decay] = s.knobs[release] = 0.0f;
    Rig gated (s);
    gated.engine.noteOn (48);
    gated.play (0.3);
    CHECK (loudness (gated.play (0.1)) > 0.05);
    gated.engine.noteOff (48);
    gated.play (0.2);
    CHECK (loudness (gated.play (0.1)) < 1.0e-5);
}

void accentIsLouder()
{
    const auto with = [] (bool accented)
    {
        auto s = plain();
        s.knobs[accent] = 1.0f;
        Mc202Voice v;
        v.prepare (rate);
        Mc202Voice::Note n { 1.0f, true, accented, false };
        for (int i = 0; i < 9600; ++i)
            v.next (s.knobs, s.choices, n, 0.0f);
        return v.loudness();
    };
    CHECK (std::fabs (with (false) - 1.0f) < 0.15f);
    const double db = 20.0 * std::log10 (with (true) / with (false));
    CHECK (db > 10.0 && db < 17.0);
}

// The riff it starts with, accents and all, stays under the level where the output begins to bend.
void accentsStayClean()
{
    Settings s;
    s.hostSync = false;
    Rig rig (s, false);
    rig.key (keyStart);
    float highest = 0.0f;
    for (float x : rig.play (4.0))
        highest = std::max (highest, std::fabs (x));
    CHECK (highest > 0.25f && highest < 0.75f);
}

void newNotesDoNotClick()
{
    for (bool gated : { false, true })
    {
        auto s = plain();
        s.knobs[cutoff] = 120.0f;
        s.choices[ampSource] = gated ? ampByGate : ampByEnv;
        s.knobs[sustain] = 0.4f;
        s.knobs[release] = 0.5f;
        s.choices[range] = 0;
        Rig rig (s);
        bool on = false;
        const double db = omega::tests::retriggerClickDb (rate, [&] { return (double) rig.engine.tick(); },
            [&] { if (on) rig.engine.noteOff (41); rig.engine.tick(); rig.engine.noteOn (41); on = true; });
        if (db > -45.0)
            std::printf ("  retrigger click %.1f dB, gated %d\n", db, gated);
        CHECK (db < -45.0);
    }
}

void switchesDoNotClick()
{
    for (int c = 0; c < numChoices; ++c)
    {
        auto s = plain();
        s.knobs[cutoff] = 120.0f;
        s.knobs[pulseLevel] = s.knobs[subLevel] = 0.7f;
        s.choices[range] = 0;
        s.knobs[pulseWidth] = 0.5f;
        Rig rig (s);
        rig.engine.noteOn (41);
        rig.play (0.3);
        int at = 0;
        const double db = omega::tests::retriggerClickDb (rate, [&] { return (double) rig.engine.tick(); },
            [&] { s.choices[(size_t) c] = ++at % choiceSpecs[c].count; rig.engine.setSettings (s); });
        if (db > -40.0)
            std::printf ("  switch %s clicks %.1f dB\n", choiceSpecs[c].id, db);
        CHECK (db < -40.0);
    }
}

void everyKnobIsHeard()
{
    for (int k = 0; k < numKnobs; ++k)
    {
        const auto with = [k] (float value)
        {
            auto s = plain();
            s.knobs = { 0.6f, 0.2f, 0.5f, 0.5f, 0.6f, 0.6f, 0.6f, 500.0f, 0.4f, 0.4f, 0.3f, 0.4f, 0.2f, 0.4f, 0.6f, 0.3f, 0.0f, 0.4f, 120.0f, 0.6f, 0.6f };
            s.choices[widthSource] = widthByHand;
            s.knobs[(size_t) k] = value;
            Rig rig (s, false);
            rig.key (keyStart);
            return rig.play (1.0);
        };
        const auto low = with (knobSpecs[k].min), high = with (knobSpecs[k].max);
        double sum = 0.0;
        for (size_t i = 0; i < low.size(); ++i)
            sum += std::fabs (low[i] - high[i]);
        if (sum / (double) low.size() < 1.0e-3)
            std::printf ("  not heard: %s\n", knobSpecs[k].id);
        CHECK (sum / (double) low.size() > 1.0e-3);
    }
}

void safeAtEverySetting()
{
    omega::Random rng;
    rng.setState (77);
    for (double r : { 32000.0, 88200.0, 96000.0, 192000.0, 384000.0 })
        for (int round = 0; round < 12; ++round)
        {
            Settings s;
            s.hostSync = false;
            for (int k = 0; k < numKnobs; ++k)
            {
                const float u = rng.nextUnit();
                const float at = u < 0.2f ? 0.0f : u > 0.8f ? 1.0f : rng.nextUnit();
                s.knobs[(size_t) k] = knobSpecs[k].min + at * (knobSpecs[k].max - knobSpecs[k].min);
            }
            for (int c = 0; c < numChoices; ++c)
                s.choices[(size_t) c] = (int) (rng.nextUnit() * (float) choiceSpecs[c].count * 0.999f);
            Rig rig (s, false, r);
            rig.key (keyStart);
            if (round % 3 == 0)
                rig.engine.noteOn ((int) (rng.nextUnit() * 127.0f));
            const auto heard = rig.play (0.1);
            CHECK (std::all_of (heard.begin(), heard.end(), [] (float x) { return std::isfinite (x) && std::fabs (x) <= 1.3f; }));
        }
}

// ---- The keys, as the manual tells them -----------------------------------------------------------------------------------

void entersNotesAsTheManual()
{
    Rig rig;
    CHECK (rig.shows() == "1----");
    rig.key (keyEdit);
    CHECK (rig.engine.display().mode == Mode::pitch && rig.shows() == "1----");
    rig.key (noteKey (60));
    CHECK (rig.shows() == "1-3C-");
    rig.key (noteKey (61));
    CHECK (rig.shows() == "1-3C^");
    rig.key (gateKey (9), true); // SHIFT and the sharp or flat key
    CHECK (rig.shows() == "    _");
    rig.key (keyNorm);
    CHECK (rig.shows() == "1-3d_");
    rig.key (keyBar);
    rig.key (noteKey (64));
    const auto& m = rig.engine.memory();
    CHECK (m.count (0) == 3 && m.at (0, 1).is (Event::endsBar) && m.at (0, 2).pitch == 64 && m.at (0, 0).step == 24 && m.at (0, 0).gate == 12);

    // To the first note, by SHIFT 1 ENTER with SHIFT held on.
    rig.key (keyShift);
    rig.key (digit (1));
    CHECK (rig.shows() == "1-  1");
    rig.key (keyEnter);
    CHECK (! rig.engine.display().shifted && rig.engine.keys().cursor() == 0);
    rig.key (keyEdit);
    CHECK (rig.engine.display().mode == Mode::step && rig.shows() == "12 24");
    rig.key (stepKey (48));
    CHECK (rig.shows() == "12 48");
    rig.key (gateKey (3));
    CHECK (rig.shows() == "13 48" && m.at (0, 0).step == 24); // nothing before ENTER
    rig.key (keyEnter);
    CHECK (m.at (0, 0).step == 48 && m.at (0, 0).gate == 36 && rig.shows() == "13 24");
    rig.key (stepKey (24)); // dotted, and the same gate key goes on
    rig.key (keyBar);
    CHECK (m.at (0, 1).step == 36 && m.at (0, 1).gate == 27 && m.at (0, 1).is (Event::endsBar));
    rig.key (digit (4));
    rig.key (digit (8));
    CHECK (rig.shows() == "13 48");
    rig.key (keyEnter);
    CHECK (m.at (0, 2).step == 48 && m.at (0, 2).gate == 12); // numbers set the step alone
    CHECK (rig.engine.keys().cursor() == 3);
    rig.key (keyMeasBack);
    rig.key (keyEdit);
    CHECK (rig.engine.display().mode == Mode::gate);
    rig.key (digit (0));
    rig.key (keyEnter);
    CHECK (m.at (0, 2).gate == 0);
    rig.key (keyEdit);
    CHECK (rig.engine.display().mode == Mode::pitch);
}

// In STEP mode a length typed and a gate key go together, whichever comes first.
void aTypedLengthTakesAGateKey()
{
    for (const bool gateFirst : { false, true })
    {
        Rig rig;
        rig.key (keyEdit);
        rig.key (noteKey (60));
        rig.key (keyEdit);
        rig.key (keyStepBack);
        if (gateFirst)
            rig.key (gateKey (3));
        rig.key (digit (3));
        rig.key (digit (6));
        if (! gateFirst)
            rig.key (gateKey (3));
        CHECK (rig.shows() == "13 36");
        rig.key (keyEnter);
        const auto& e = rig.engine.memory().at (0, 0);
        CHECK (e.step == 36 && e.gate == 27);
    }
}

void editsNotesAndMeasures()
{
    Rig rig;
    const auto& m = rig.engine.memory();
    rig.key (keyEdit);
    for (int p : { 60, 62, 64, 65 })
    {
        rig.key (noteKey (p));
        if (p == 62 || p == 65)
            rig.key (keyBar);
    }
    CHECK (m.measures (0) == 2);
    // Copy the first measure to the end.
    rig.key (keyShift); rig.key (digit (1)); rig.key (keyEnter);
    rig.key (keyMeasFwd, true);
    CHECK (rig.shows() == "C-  1");
    rig.key (keyEnter);
    CHECK (rig.shows() == "C-  2" && m.count (0) == 6 && m.measures (0) == 3 && m.at (0, 4).pitch == 60 && m.at (0, 5).pitch == 62);
    rig.key (keyEdit); // ends it
    // Delete the second note of the first measure, then the measure it was in.
    rig.key (keyShift); rig.key (digit (1)); rig.key (keyEnter);
    rig.key (keyStepFwd);
    rig.key (keyStepBack, true);
    CHECK (rig.shows() == "d-  2");
    rig.key (keyEnter);
    CHECK (m.count (0) == 5 && m.at (0, 1).pitch == 64);
    rig.key (keyMeasBack, true);
    rig.key (keyEnter);
    CHECK (m.count (0) == 2 && m.at (0, 0).pitch == 60);
    // Insert before the second.
    rig.key (keyPlay);
    rig.key (keyEdit);
    rig.engine.pressKey (keyShift, false);
    rig.key (digit (1)); rig.key (keyEnter);
    rig.key (keyStepFwd);
    rig.key (keyStepFwd, true);
    rig.key (noteKey (72)); rig.key (noteKey (71)); rig.key (keyEnter);
    CHECK (m.count (0) == 4 && m.at (0, 1).pitch == 72 && m.at (0, 2).pitch == 71 && m.at (0, 3).pitch == 62);
    // Portamento and accent on a note, and the other channel stays its own.
    rig.key (keyEdit);
    rig.key (keyTapPorta); rig.key (keyTapAccent);
    CHECK (rig.engine.display().slides && rig.engine.display().accented);
    rig.key (keyTapPorta);
    CHECK (! rig.engine.display().slides);
    rig.key (keyChannel);
    CHECK (rig.shows()[0] == '2' && m.count (1) == 0);
    rig.key (gateKey (7), true); // MEMORY CHECK
    CHECK (rig.shows() == " 2595");
}

void memoryHoldsWhatItShould()
{
    static Memory m;
    Event e;
    int n = 0;
    while (m.insert (0, m.count (0), e))
        ++n;
    CHECK (n == capacity);
    m = {};
    for (int i = 0; i < 9; ++i)
    {
        e.set (Event::endsBar, i % 3 == 2);
        m.insert (1, i, e);
    }
    CHECK (m.roomLeft() == capacity - 10 && m.measures (1) == 3 && m.measureStart (1, 2) == 3 && m.measureEnd (1, 3) == 6);
    m.at (1, 0).gate = 200;
    CHECK (m.repair() && m.at (1, 0).gate == m.at (1, 0).step);
    m.counts[0] = 60000;
    CHECK (! m.repair());
}

// ---- Playing --------------------------------------------------------------------------------------------------------------

// The gates of both channels, tick by tick.
std::string gatesOf (Mc202Player& p, const Memory& m, int ticks, int ch)
{
    std::string s;
    for (int i = 0; i < ticks; ++i)
    {
        p.tick (m);
        s += p.channel (ch).gate ? 'x' : '.';
    }
    return s;
}

void playsStepsGatesAndBothChannels()
{
    Memory m;
    const auto add = [&m] (int ch, int pitch, int step, int gate) { Event e; e.pitch = (std::uint8_t) pitch; e.step = (std::uint8_t) step; e.gate = (std::uint8_t) gate; m.insert (ch, m.count (ch), e); };
    add (0, 60, 4, 2); add (0, 62, 4, 4); add (0, 64, 2, 0);
    add (1, 40, 12, 6);
    Mc202Player p;
    CHECK (gatesOf (p, m, 24, 0) == "xx..xxxx....xx..xxxx...."); // the shorter waits for the longer
    p.rewind();
    CHECK (gatesOf (p, m, 24, 1) == "xxxxxx......xxxxxx......");
    m.cycles = 0;
    p.rewind();
    gatesOf (p, m, 12, 0);
    CHECK (! p.hasFinished());
    p.tick (m);
    CHECK (p.hasFinished() && ! p.channel (0).gate);
    // Every place gives what playing up to it gives.
    m.cycles = 1;
    for (int at = 0; at < 30; ++at)
    {
        Mc202Player a, b;
        for (int i = 0; i < at; ++i)
            a.tick (m);
        b.placeAt (m, at);
        for (int i = 0; i < 20; ++i)
        {
            a.tick (m);
            b.tick (m);
            CHECK (a.channel (0).gate == b.channel (0).gate && a.channel (1).gate == b.channel (1).gate);
            CHECK (! a.channel (0).gate || a.channel (0).pitch == b.channel (0).pitch);
        }
    }
    p.placeAt (m, -3);
    CHECK (gatesOf (p, m, 6, 0) == "...xx.");
}

void playsInTime()
{
    Rig rig (plain(), false);
    rig.engine.pressKey (keyStart, false);
    rig.engine.releaseKey (keyStart);
    CHECK (rig.engine.isPlaying());
    // 120 a minute: the second note of the line comes half a beat in, a quarter of a second.
    int rises = 0, second = 0;
    bool was = false;
    int beside = -1;
    for (int i = 0; i < 96000; ++i)
    {
        rig.engine.tick();
        if (rig.engine.gateIsOn() && ! was && ++rises == 2)
            second = i;
        was = rig.engine.gateIsOn();
        beside = i == 48000 ? rig.engine.otherNote() : beside;
    }
    CHECK (std::abs (second - 24000) < 20);
    CHECK (beside == 33);
    rig.key (keyContStop);
    CHECK (! rig.engine.isPlaying() && ! rig.engine.gateIsOn() && rig.engine.otherNote() < 0);
    const int at = rig.engine.keys().cursor();
    CHECK (at > 2);
    rig.engine.pressKey (keyContStop, false);
    rig.engine.tick();
    CHECK (rig.engine.isPlaying() && rig.engine.keys().cursor() == at);
}

void followsTheSong()
{
    auto s = plain();
    s.hostSync = true;
    const auto pitchAt = [&s] (double ppq)
    {
        Rig rig (s, false);
        rig.engine.setRunning (true, true);
        rig.engine.setHostTransport (ppq, 120.0, true);
        rig.engine.setSettings (s);
        rig.play (0.01);
        return rig.engine.gateIsOn() ? rig.engine.pitchHz() : 0.0;
    };
    const auto near = [] (double hz, int midi) { return std::fabs (1200.0 * std::log2 (hz / (440.0 * std::exp2 ((midi - 69) / 12.0)))) < 10.0; };
    CHECK (near (pitchAt (0.0), 45));
    CHECK (near (pitchAt (0.75), 57));
    CHECK (near (pitchAt (8.0), 45)); // round again after two bars
    CHECK (pitchAt (0.4) == 0.0);     // between two notes
}

void recordsWhatIsPlayed()
{
    auto s = plain();
    s.knobs[tempo] = 240.0f; // a beat is a quarter of a second
    Rig rig (s);
    const auto& m = rig.engine.memory();
    rig.key (keyEdit);
    rig.key (keyNorm, true);
    CHECK (rig.shows() == "1-  4");
    rig.key (digit (3));
    CHECK (rig.shows() == "1-  3");
    rig.engine.pressKey (keyStart, false);
    CHECK (rig.engine.isRecording() && loudness (rig.play (0.05)) > 0.003);
    rig.play (1.5 - 0.058); // the key goes down a hair early, and counts as on the beat
    rig.engine.noteOn (60);
    rig.play (0.125);
    CHECK (rig.engine.startLampIsLit());
    rig.engine.noteOff (60);
    rig.play (0.125);
    rig.engine.noteOn (62); // held over the bar
    rig.play (0.75);
    rig.engine.noteOff (62);
    rig.play (0.02);
    rig.key (keyContStop);
    CHECK (! rig.engine.isRecording());
    CHECK (m.measures (0) == 2 && m.ticks (0) == 2 * 3 * ticksPerBeat);
    CHECK (m.at (0, 0).pitch == 60 && std::abs (m.at (0, 0).step - 48) <= 1 && std::abs (m.at (0, 0).gate - 24) <= 1);
    CHECK (m.at (0, 1).pitch == 62 && m.at (0, 1).gate == m.at (0, 1).step && m.at (0, 1).is (Event::endsBar));
    CHECK (m.at (0, 2).pitch == 62 && std::abs (m.at (0, 2).gate - 48) <= 1);

    // The same rhythm again, tapped onto other pitches.
    Rig taps (s);
    taps.key (keyEdit);
    for (int p : { 65, 67, 69 })
        taps.key (noteKey (p));
    taps.key (keyStepBack); taps.key (keyStepBack); taps.key (keyStepBack);
    taps.key (keyDown, true);
    taps.engine.pressKey (keyStart, false);
    taps.play (1.992);
    for (int i = 0; i < 2; ++i)
    {
        taps.engine.pressKey (keyDown, false);
        taps.play (0.1);
        CHECK (taps.engine.gateIsOn());
        taps.engine.releaseKey (keyDown);
        taps.play (0.15);
    }
    taps.key (keyStart);
    const auto& t = taps.engine.memory();
    CHECK (t.at (0, 0).pitch == 65 && t.at (0, 1).pitch == 67 && std::abs (t.at (0, 0).step - 48) <= 1);
    CHECK (t.at (0, t.count (0) - 1).pitch == 69); // the one no tap came for is still there
}

void socketsWork()
{
    Rig rig;
    auto& bay = rig.engine.patchBay();
    bay.setExternal (inKeyboardCv, 1);
    bay.setExternal (inKeyboardGate, 1);
    bay.resolveIfChanged();
    bay.writeExternal (inKeyboardCv, 2.0f + 4.0f / 12.0f + 0.01f);
    bay.writeExternal (inKeyboardGate, 5.0f);
    rig.play (0.05);
    CHECK (rig.engine.gateIsOn() && std::fabs (bay.readOutput (outSynthCv) - (2.0f + 4.0f / 12.0f)) < 1.0e-3f && bay.readOutput (outSynthGate) > 4.0f);
    bay.writeExternal (inKeyboardGate, 0.0f);
    rig.play (0.01);
    CHECK (! rig.engine.gateIsOn());

    Rig synced (plain(), false);
    auto& b = synced.engine.patchBay();
    b.setExternal (inSync, 1);
    b.resolveIfChanged();
    synced.engine.pressKey (keyStart, false);
    synced.play (0.2);
    CHECK (! synced.engine.gateIsOn()); // no clock, no step
    for (int i = 0; i < 13; ++i) // half a beat of clock: on its second note
    {
        b.writeExternal (inSync, 5.0f);
        synced.play (0.005);
        b.writeExternal (inSync, 0.0f);
        synced.play (0.005);
    }
    CHECK (synced.engine.gateIsOn() && std::fabs (b.readOutput (outExtCv) + 0.25f) < 1.0e-3f && b.readOutput (outExtGate) > 4.0f);
}

void anyKeysAtAll()
{
    omega::Random rng;
    rng.setState (202);
    for (int round = 0; round < 6; ++round)
    {
        auto s = plain();
        s.knobs[tempo] = 300.0f;
        Rig rig (s, round % 2 == 0, 32000.0);
        for (int i = 0; i < 4000; ++i)
        {
            const auto k = (Key) (int) (rng.nextUnit() * (float) numKeys * 0.9999f);
            rig.engine.pressKey (k, rng.nextUnit() < 0.25f);
            if (rng.nextUnit() < 0.9f)
                rig.engine.releaseKey (k);
            if (rng.nextUnit() < 0.1f)
                rig.engine.noteOn ((int) (rng.nextUnit() * 127.0f));
            if (rng.nextUnit() < 0.1f)
                rig.engine.allNotesOff();
            for (int n = 0; n < 40; ++n)
                rig.engine.tick();
            rig.engine.display();
            auto m = rig.engine.memory();
            CHECK (m.count (0) + m.count (1) <= capacity);
            for (int c = 0; c < 2; ++c)
                for (int e = 0; e < m.count (c); ++e)
                    CHECK (m.at (c, e).step >= 1 && m.at (c, e).step <= longestStep && m.at (c, e).gate <= m.at (c, e).step && m.at (c, e).pitch < 128);
        }
    }
}
} // namespace

int main()
{
    for (auto* test : { filterWhistlesInTune, playsInTune, envelopeOpensAndEnds, accentIsLouder, accentsStayClean, newNotesDoNotClick, switchesDoNotClick, everyKnobIsHeard, safeAtEverySetting,
                        entersNotesAsTheManual, aTypedLengthTakesAGateKey, editsNotesAndMeasures, memoryHoldsWhatItShould, playsStepsGatesAndBothChannels, playsInTime, followsTheSong, recordsWhatIsPlayed,
                        socketsWork, anyKeysAtAll })
        test();
    std::printf (failures == 0 ? "All MC-202 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
