// Unit tests for the OXI ONE MKII's engine and patterns: JUCE-free, so a plain executable run by CTest.

#include "Audio/OxiOneEngine.h"
#include "Sequencer/OxiOneConvert.h"
#include "Sequencer/OxiOneArps.h"
#include "Sequencer/OxiOneChords.h"
#include "Sequencer/OxiOneDrums.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <cstdio>
#include <map>
#include <vector>

namespace
{
using namespace omega::oxione;
using omega::ScaleOnRoot;
namespace when = omega::when;
constexpr double rate = 48000.0;
int failures = 0;

void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "pass" : "FAIL", what);
    std::fflush (stdout); // a crash after it must not swallow it
    failures += ok ? 0 : 1;
}

struct Event { double beat; int channel, note, velocity; bool on; };

// At 120 beats a minute by its own clock: a sixteenth is an eighth of a second.
struct Rig : OxiOneEngine::Listener
{
    Project project;
    OxiOneEngine engine { project, *this };
    Settings s;
    std::vector<Event> events;
    std::map<int, int> held; // channel * 128 + note: how often it is on
    bool everDoubled = false;
    double songBeat = -1.0;  // from 0: a host plays from there

    explicit Rig (bool start = true)
    {
        s.source = omega::StepClock::fromClock;
        engine.prepare (rate);
        engine.beginBlock (s);
        engine.setRunning (start, true);
    }
    void noteChanged (int channel, int note, bool on, int velocity) override
    {
        events.push_back ({ engine.beatNow(), channel, note, velocity, on });
        auto& h = held[channel * 128 + note];
        everDoubled = everDoubled || (on ? h != 0 : h != 1);
        h += on ? 1 : -1;
    }
    std::vector<std::array<int, 3>> programs;
    void programChanged (int channel, int bank, int program) override { programs.push_back ({ channel, bank, program }); }
    struct Sent { double beat; int channel, what, value; };
    std::vector<Sent> sent;
    void controllerChanged (int channel, int what, int value) override { sent.push_back ({ engine.beatNow(), channel, what, value }); }
    void followSong (double from) { s.source = omega::StepClock::fromSong; songBeat = from; }
    void run (double beats)
    {
        for (int left = (int) std::lround (beats * 0.5 * rate); left > 0;)
        {
            const int block = std::min (left, 256);
            engine.beginBlock (s);
            if (songBeat >= 0.0)
                engine.setHostTransport (songBeat, 120.0, true);
            for (int i = 0; i < block; ++i)
                engine.tick();
            if (songBeat >= 0.0)
                songBeat += block / rate * 2.0;
            left -= block;
        }
    }
    Pattern& pattern (int q = 0) { return project.playing.edited ((size_t) q); }
    Step& step (int at, int row = 0, int q = 0) { return pattern (q).steps[(size_t) row][(size_t) at]; }
    void put (int at, int note, int row = 0, int q = 0) { step (at, row, q).notes = Notes::with (step (at, row, q).notes, note, 8); }
    std::vector<Event> ons (int channel = 0) const
    {
        std::vector<Event> out;
        for (const auto& e : events)
            if (e.on && (channel == 0 || e.channel == channel))
                out.push_back (e);
        return out;
    }
    std::vector<int> notes (int channel = 0) const { std::vector<int> n; for (const auto& e : ons (channel)) n.push_back (e.note); return n; }
    double endOf (int note) const { for (const auto& e : events) if (! e.on && e.note == note) return e.beat; return -1.0; }
    bool silent() const { for (const auto& h : held) if (h.second != 0) return false; return true; }
};
bool near (double a, double b, double within = 0.002) { return std::abs (a - b) < within; }

void checkWords()
{
    Sound s;
    s.velocity = 1; s.gate = gate::legato; s.trig = when::numConditions - 1; s.repeats = 15; s.duration = 15; s.repeatChance = 0; s.offset = -45; s.range = 24; s.glide = 100; s.muted = true;
    const auto t = Sound::from (s.packed());
    check (t.packed() == s.packed() && t.offset == -45 && t.range == 24 && t.glide == 100 && t.muted && t.repeats == 15 && t.trig == when::numConditions - 1, "a step's sound comes out as it went in");
    Climb c;
    c.amount = -24; c.up = 24; c.down = 24; c.mode = 3; c.what = 2; c.chance = 100; c.skips = true; c.ramp = -70;
    check (Climb::from (c.packed()).packed() == c.packed() && Climb::from (c.packed()).ramp == -70, "and so does its climb");
    const auto wild = Sound::from (~0ull);
    check (wild.velocity <= 127 && wild.gate <= gate::legato && wild.trig < when::numConditions && wild.offset <= 45 && wild.range <= 24, "nonsense comes out within range");
    auto n = Notes::with (Notes::with (Notes::with (0, 60, 3), 64, 3), 67, 3);
    check (Notes::count (n) == 3 && Notes::count (Notes::with (n, 72, 3)) == 3 && ! Notes::has (Notes::with (n, 72, 3), 60), "a note too many puts out the first");
    check (Notes::count (Notes::without (n, 64)) == 2 && Notes::at (Notes::without (n, 64), 1) == 67, "one taken out leaves no gap");
}

void checkScales()
{
    const ScaleOnRoot minor (scales[2].noteMask, 57); // A minor
    check (minor.has (57) && minor.has (60) && ! minor.has (61), "A minor has C, not C sharp");
    check (minor.moved (57, 2) == 60 && minor.moved (57, 7) == 69 && minor.moved (57, -1) == 55, "notes move along the scale");
    check (minor.note (minor.degree (45)) == 45 && minor.snapped (61) == 60, "and snap to it");
}

void checkClimbs()
{
    const auto run = [] (Climb c, int n) { std::vector<int> v; for (int i = 0; i < n; ++i) v.push_back (c.after (i)); return v; };
    Climb c;
    c.amount = 3; c.up = 6; c.down = 2;
    check (run (c, 7) == std::vector<int> ({ 0, 3, 6, 0, 3, 6, 0 }) , "wrap goes round from the other limit");
    c.mode = Climb::hold;
    check (run (c, 5) == std::vector<int> ({ 0, 3, 6, 6, 6 }), "hold stays at the limit");
    c.mode = Climb::pendulum; c.amount = 1; c.up = 2; c.down = 0;
    check (run (c, 6) == std::vector<int> ({ 0, 1, 2, 1, 0, 1 }), "pendulum turns round at both");
    c.mode = Climb::clip; c.amount = 2; c.up = 4; c.down = 2;
    check (run (c, 7) == std::vector<int> ({ 0, 2, 4, -2, 0, 2, 4 }), "clip starts again from the other limit");
    bool within = true;
    for (int mode = 0; mode < Climb::numModes; ++mode)
        for (int a = -24; a <= 24; ++a)
            for (int up = 0; up <= 24; up += 3)
                for (int down = 0; down <= 24; down += 4)
                {
                    Climb x; x.mode = mode; x.amount = a; x.up = up; x.down = down;
                    for (int n = 0; n < 60; ++n)
                        within = within && x.after (n) <= std::max (up, 0) && x.after (n) >= -down;
                }
    check (within, "no climb ever leaves its limits");
}

void checkDirections()
{
    const auto run = [] (Direction d, int n) { std::vector<int> v; for (int i = 0; i < n; ++i) v.push_back (stepAt (d, i, 4, 0)); return v; };
    check (run (Direction::reverse, 5) == std::vector<int> ({ 3, 2, 1, 0, 3 }), "reverse");
    check (run (Direction::pendulum, 9) == std::vector<int> ({ 0, 1, 2, 3, 3, 2, 1, 0, 0 }), "pendulum plays its ends twice");
    check (run (Direction::pong, 7) == std::vector<int> ({ 0, 1, 2, 3, 2, 1, 0 }), "pong once");
    int seen = 0, on = 0;
    for (int i = 0; i < 400; ++i)
        seen |= 1 << stepAt (Direction::random, i, 4, 0);
    for (int i = 1; i < 400; ++i)
        on += (stepAt (Direction::drunk, i, 4, 0) - stepAt (Direction::drunk, i - 1, 4, 0) + 4) % 4 == 1 ? 1 : 0;
    check (seen == 15 && on > 120 && on < 280, "random finds every step; drunk mostly goes on");
}

void checkPlaying()
{
    Rig r;
    for (int i = 0; i < 4; ++i)
        r.put (i * 4, 60 + i);
    r.run (4.01);
    const auto on = r.ons();
    check (on.size() == 5 && r.notes() == std::vector<int> ({ 60, 61, 62, 63, 60 }), "sixteen sixteenths, round and round");
    check (on.size() == 5 && near (on[1].beat, 1.0) && near (on[4].beat, 4.0) && on[0].velocity == 75 && on[0].channel == 1, "each in time, at velocity 75, on channel 1");
    check (near (r.endOf (60), 0.125), "for half a step");
    r.engine.setRunning (false, true);
    r.run (0.1);
    check (r.silent() && ! r.everDoubled, "stopping leaves nothing sounding");
}

void checkGates()
{
    Rig r;
    r.put (0, 60); r.put (1, 60); r.put (2, 60); r.put (4, 62); r.put (5, 64); r.put (8, 65);
    for (int i : { 0, 1 })
        r.step (i).changeSound ([] (Sound& s) { s.gate = gate::tie; });
    r.step (4).changeSound ([] (Sound& s) { s.gate = gate::tie; });
    r.step (5).changeSound ([] (Sound& s) { s.gate = gate::legato; });
    r.run (3.5);
    check (r.ons().size() == 4 && near (r.endOf (60), 0.625), "a tied note is struck once and lasts to the end of the last step");
    check (near (r.endOf (62), 1.25), "a tie to another note ends where that begins");
    check (near (r.endOf (64), 1.5), "and one with nothing after it at the next step");
    size_t on = 0, off = 0;
    for (size_t i = 0; i < r.events.size(); ++i)
    {
        if (r.events[i].on && r.events[i].note == 64) on = i;
        if (! r.events[i].on && r.events[i].note == 62) off = i;
    }
    check (on < off, "legato: the new note begins before the old one ends");
}

void checkTiming()
{
    Rig r;
    for (int i = 0; i < 4; ++i)
        r.put (i, 60 + i);
    r.pattern().swing = 75;
    r.step (2).changeSound ([] (Sound& s) { s.offset = -20; });
    r.run (0.99);
    const auto on = r.ons();
    check (on.size() == 4 && near (on[1].beat, 0.375) && near (on[2].beat, 0.45) && near (on[3].beat, 0.875), "swing makes every other step late, and an offset moves one");

    Rig n;
    n.put (0, 60); n.put (0, 48, 0, 1);
    n.project.nudge[1] = 50; // ms: a tenth of a beat
    n.run (0.5);
    check (n.ons (2).size() == 1 && near (n.ons (2)[0].beat, 0.1), "a nudged sequencer is late by as much");

    Rig d;
    d.pattern().tracks[0].division = 3; d.pattern().tracks[0].init = 2; d.pattern().tracks[0].end = 4;
    for (int i = 0; i < 16; ++i)
        d.put (i, 40 + i);
    d.run (2.4);
    check (d.notes() == std::vector<int> ({ 42, 43, 44, 42, 43 }) && near (d.ons()[1].beat, 0.5), "eighths, from its start to its end");
}

void checkConditions()
{
    Rig r;
    r.pattern().tracks[0].end = 3;
    for (int i = 0; i < 4; ++i)
        r.put (i, 60 + i);
    r.step (0).changeSound ([] (Sound& s) { s.trig = when::firstRatio + 1; }); // 2:2
    r.step (1).changeSound ([] (Sound& s) { s.trig = when::before; });
    r.step (2).changeSound ([] (Sound& s) { s.trig = when::first; });
    r.step (3).changeSound ([] (Sound& s) { s.trig = when::flow; });
    r.run (3.9);
    check (r.notes() == std::vector<int> ({ 62, 60, 61, 60, 61 }), "2:2, as the one before, and the first time only");
    r.project.flowHeld = 1;
    r.run (1.0);
    check (r.notes().back() == 63, "a FLOW step plays while FLOW is held");

    Rig c;
    for (int i = 0; i < 16; ++i)
    {
        c.put (i, 60);
        c.step (i).changeSound ([] (Sound& s) { s.trig = 30; });
    }
    c.run (100.0);
    check (c.ons().size() > 90 && c.ons().size() < 150, "30 percent of 400 steps play");
}

void checkRepeats()
{
    Rig r;
    r.put (0, 60);
    r.step (0).changeSound ([] (Sound& s) { s.repeats = 4; s.duration = 2; });
    r.step (0).changeClimb ([] (Climb& c) { c.ramp = -60; });
    r.run (2.0);
    const auto on = r.ons();
    check (on.size() == 4 && near (on[1].beat, 0.125) && near (on[3].beat, 0.375), "four in the time of two steps");
    check (on.size() == 4 && on[0].velocity == 75 && on[3].velocity == 30 && r.silent(), "each softer than the last");

    Rig a;
    a.pattern().tracks[0].end = 3;
    a.pattern().scale = 1;
    a.put (0, 48);
    a.step (0).changeClimb ([] (Climb& c) { c.amount = 1; c.up = 3; });
    a.run (4.9);
    check (a.notes() == std::vector<int> ({ 48, 50, 52, 53, 48 }), "a note climbs the scale each time round");
}

void checkModes()
{
    Rig p;
    p.pattern().mode = (std::uint8_t) Mode::poly;
    for (int n : { 60, 64, 67 })
        p.put (0, n);
    p.put (4, 64);
    p.run (3.9);
    check (p.ons().size() == 4 && near (p.ons()[2].beat, 0.0) && p.silent(), "a chord in poly");

    Rig m;
    m.pattern().mode = (std::uint8_t) Mode::multitrack;
    m.pattern().tracks[1].end = 2;
    m.pattern().tracks[1].channel = 9;
    m.put (0, 36, 0); m.put (0, 38, 1);
    m.put (2, 36, 2); // the same drum from a third line
    m.step (0, 0).changeSound ([] (Sound& s) { s.gate = 99; s.repeats = 1; });
    m.run (3.9);
    check (m.ons (10).size() == 6 && near (m.ons (10)[1].beat, 0.75), "each line has a length and a channel of its own");
    check (m.ons (1).size() == 2 && ! m.everDoubled && m.silent(), "two lines share a drum");

    Rig t;
    t.pattern().scale = 1;
    t.put (0, 52);
    t.s.transpose[0] = 1;
    t.run (0.5);
    check (t.notes() == std::vector<int> ({ 53 }), "transposed, it keeps to the scale");
    Rig q;
    q.put (0, 60); q.put (0, 48, 0, 1);
    q.s.muted[0] = true;
    q.run (0.5);
    check (q.ons (1).empty() && q.ons (2).size() == 1, "MUTE silences one sequencer");
}

void checkSong()
{
    // One copy from the start and one that joins in the middle play the same from there on.
    const auto fill = [] (Rig& r)
    {
        r.pattern().tracks[0].end = 6;
        for (int i = 0; i < 7; ++i)
        {
            r.put (i, 60 + i);
            r.step (i).changeSound ([i] (Sound& s) { s.trig = 60; s.range = 3; s.repeats = 1 + i % 3; });
            r.step (i).changeClimb ([] (Climb& c) { c.amount = 1; });
        }
        r.pattern().tracks[0].direction = (std::uint8_t) Direction::drunk;
    };
    Rig whole, late;
    fill (whole);
    fill (late);
    whole.followSong (0.0);
    whole.run (32.0);
    late.followSong (16.1);
    late.run (15.9);
    std::vector<Event> a, b;
    for (const auto& e : whole.ons()) if (e.beat > 17.1 && e.beat < 31.0) a.push_back (e);
    for (const auto& e : late.ons())  if (e.beat > 17.1 && e.beat < 31.0) b.push_back (e);
    bool same = a.size() == b.size() && a.size() > 10;
    for (size_t i = 0; same && i < a.size(); ++i)
        same = a[i].note == b[i].note && near (a[i].beat, b[i].beat, 0.003);
    check (same, "joining in the middle of a song, it plays what it would have");

    Rig j;
    j.put (0, 60); j.put (8, 62);
    j.followSong (0.0);
    j.run (1.0);
    j.songBeat = 2.0;
    j.run (0.5);
    check (j.notes() == std::vector<int> ({ 60, 62 }), "a jump lands on the song's step");
}

void checkSwapping()
{
    Rig r;
    r.put (0, 60);
    r.run (1.0);
    auto fresh = std::make_unique<Pattern>();
    fresh->steps[0][0].notes = Notes::only (72);
    fresh->tracks[0].end = 3;
    r.project.playing.launch (0, std::move (fresh));
    check (r.project.playing.isWaiting (0) && r.pattern().tracks[0].end == 15, "until it is launched the old pattern is the one to edit");
    r.run (4.5);
    check (r.notes() == std::vector<int> ({ 60, 72, 72 }) && near (r.ons()[1].beat, 4.0) && r.pattern().tracks[0].end == 3, "a pattern waits for the end of the one before it");

    r.project.launch = launchAt::bar;
    for (int note : { 50, 51 }) // the second takes the first one's place
    {
        fresh = std::make_unique<Pattern>();
        fresh->steps[0][0].notes = Notes::only (note);
        r.project.playing.launch (0, std::move (fresh));
    }
    r.run (3.4);
    check (r.notes().back() == 51 && near (r.ons().back().beat, 8.0), "or for the bar, and the last one chosen wins");

    r.run (0.5);
    fresh = std::make_unique<Pattern>();
    fresh->steps[0][8].notes = Notes::only (40);
    r.project.playing.put (0, std::move (fresh));
    check (r.pattern().steps[0][8].isOn(), "one put in at once is edited at once");
    r.run (1.2);
    check (r.notes().back() == 40 && near (r.ons().back().beat, 10.0), "and plays in place");
    r.engine.setRunning (false, true);
    r.run (0.1);
    check (r.silent() && ! r.everDoubled, "with nothing left behind");
}

void checkRecording()
{
    Rig r;
    r.project.recording = 1;
    r.run (0.97); // just before the fifth step
    r.engine.keyDown (0, 0, 64, 100);
    r.run (0.6);
    r.engine.keyUp (0, 0, 64);
    check (r.step (4).isOn() && r.step (4).getSound().velocity == 100 && r.step (4).getSound().gate == gate::tie && r.step (6).isOn() && ! r.step (7).isOn(), "a key played is written to the nearest step, as long as it was held");
    check (r.ons().size() == 1, "and is not played a second time when that step comes");
    r.run (4.0);
    check (r.ons().size() == 2 && near (r.ons()[1].beat, 5.0), "it plays the next time round");

    Rig s (false);
    s.project.stepRecording = 1;
    for (int n : { 60, 62, 64 })
    {
        s.engine.keyDown (0, 0, n, 90);
        s.engine.keyUp (0, 0, n);
    }
    check (Notes::has (s.step (0).notes, 60) && Notes::has (s.step (2).notes, 64) && s.project.recordStep == 3 && s.silent(), "step by step, while it stands still");
}

void checkSockets()
{
    Rig r;
    r.put (0, 48); r.put (4, 60); r.put (5, 60);
    r.step (4).changeSound ([] (Sound& s) { s.gate = 99; s.velocity = 127; s.glide = 100; });
    r.project.cvs[1].sequencer = 1;
    r.project.cvs[1].type = CvSocket::velocity;
    const auto out = [&r] (int o) { return r.engine.patchBay().readOutput (o); };
    r.run (0.05);
    check (near (out (outCv1), 1.0) && out (outGate1) > 4.0f, "48 is 1 V, with its gate");
    r.run (0.5);
    check (near (out (outCv1), 1.0) && out (outGate1) < 0.1f, "the pitch stays when the gate falls");
    r.run (0.575);
    check (out (outCv1) > 1.3f && out (outCv1) < 1.7f, "a glide is half way at half the step");
    r.run (0.12);
    check (near (out (outCv1), 2.0, 0.02) && near (out (outCv1 + 1), 5.0), "and there at its end; velocity 127 is 5 V");
    int falls = 0;
    bool was = true;
    for (int i = 0; i < 2000; ++i)
    {
        r.engine.tick();
        const bool now = out (outGate1) > 2.5f;
        falls += was && ! now ? 1 : 0;
        was = now;
    }
    check (falls >= 1, "the gate falls between two notes that touch");

    Rig c;
    c.project.clockOut = 1;
    int pulses = 0;
    was = false;
    for (int i = 0; i < (int) (rate * 1.99); ++i)
    {
        c.engine.tick();
        const bool now = c.engine.patchBay().readOutput (outClock) > 2.5f;
        pulses += now && ! was ? 1 : 0;
        was = now;
    }
    check (pulses == 16, "CLOCK OUT: four pulses a beat");
}

void checkChords()
{
    const auto chordOf = [] (int type, int voicing, int spread, int root, bool bass = false)
    {
        Chord c;
        c.type = type; c.voicing = voicing; c.spread = spread;
        std::vector<int> all;
        const auto notes = notesOf (c, root, ScaleOnRoot (scales[1].noteMask, 0), bass); // C major
        for (int i = 0; i < Notes::count (notes); ++i)
            all.push_back (Notes::at (notes, i));
        return all;
    };
    using V = std::vector<int>;
    check (chordOf (0, 0, 0, 60) == V ({ 60, 64, 67 }) && chordOf (0, 0, 0, 62) == V ({ 62, 65, 69 }), "a triad is major or minor as the scale has it");
    check (chordOf (20, 0, 0, 62) == V ({ 62, 66, 69, 72 }), "a named chord is itself on any note");
    check (chordOf (0, Chord::first, 0, 60) == V ({ 64, 67, 72 }) && chordOf (0, Chord::open, 0, 60) == V ({ 60, 67, 76 }), "turned, and open");
    check (chordOf (0, 0, 2, 60) == V ({ 60, 64, 67, 72, 76 }) && chordOf (0, 0, 0, 60, true) == V ({ 48, 60, 64, 67 }), "spread, and a bass");
    const auto far = chordOf (0, Chord::automatic, 0, 71);
    check (far.size() == 3 && far.back() <= 72, "voiced by itself, a high chord comes down");
    bool good = true;
    for (int type = 0; type < numChordTypes; ++type)
        for (int voicing = 0; voicing < Chord::numVoicings; ++voicing)
            for (int root = 0; root < 128; root += 7)
                for (const int n : chordOf (type, voicing, root % 7, root, root & 1))
                    good = good && n >= 0 && n < 128;
    check (good, "every one of them within range");

    Rig r (false);
    auto& p = r.pattern (0);
    p.mode = (std::uint8_t) Mode::chord;
    p.scale = 1;
    p.steps[0][0].notes = Notes::only (60);
    p.steps[0][4].notes = Notes::only (65);
    p.steps[0][4].changeChord ([] (Chord& c) { c.strum = -60; });
    p.bass = 1;
    p.bassChannel = 9;
    r.engine.setRunning (true, true);
    r.run (2.0);
    std::vector<Event> on;
    for (const auto& e : r.events)
        if (e.on)
            on.push_back (e);
    check (on.size() == 8 && r.silent(), "two chords of four, and all of them end");
    if (on.size() == 8)
    {
        check (on[0].note == 48 && on[0].channel == 9 && on[1].channel == 1, "the bass on its own channel");
        check (on[4].note == 72 && on[7].note == 53 && on[7].beat - on[4].beat > 0.1 && on[7].beat - on[4].beat < 0.13, "strummed down from the top");
    }
    r.engine.setRunning (false, true);
    r.events.clear();
    r.engine.keyDown (0, 0, 60, 90);
    check (r.events.size() == 4, "a key plays the chord");
    r.engine.keyUp (0, 0, 60);
    check (r.silent(), "until it is let go");
}

// The pattern played differently each time, and the same again at the same place in the song.
void checkWandering()
{
    const auto played = [] (auto set)
    {
        Rig r;
        auto& p = r.pattern (0);
        for (int i = 0; i < 16; ++i)
            p.steps[0][(size_t) i].notes = Notes::only (60);
        set (p.wander);
        r.followSong (0.0);
        r.run (16.0);
        return r.events;
    };
    const auto count = [] (const std::vector<Event>& all, auto which) { int n = 0; for (const auto& e : all) n += e.on && which (e); return n; };
    const auto any = [] (const Event&) { return true; };
    const auto rests = played ([] (Wander& w) { w.trig = 50; }), again = played ([] (Wander& w) { w.trig = 50; });
    check (count (rests, any) > 16 && count (rests, any) < 48 && again.size() == rests.size(), "Trig%: about half of the steps, the same ones at the same place");
    const auto octaves = played ([] (Wander& w) { w.octave = 100; });
    check (count (octaves, [] (const Event& e) { return e.note == 48 || e.note == 72; }) == 64, "Oct: an octave up or down");
    const auto rolls = played ([] (Wander& w) { w.retrigger = 90; });
    check (count (rolls, any) > 70, "Retri: rolls");
    check (count (played ([] (Wander& w) { w.retrigger = -100; }), any) == 0, "or rests only");
    const auto loud = played ([] (Wander& w) { w.velocity = 100; });
    check (count (loud, [] (const Event& e) { return e.velocity != 75; }) > 50, "Vel");
    check (count (played ([] (Wander& w) { w.trig = 100; w.spared = 1; }), any) == 64, "a line that is spared plays on");
}

void checkArps()
{
    // C E G over one octave more.
    const auto notes = Notes::with (Notes::with (Notes::only (64), 60, 8), 67, 8);
    const auto first = [&] (int type, int octaves, int n) { std::vector<int> all; for (int i = 0; i < n; ++i) all.push_back (Arpeggio::note (type, notes, octaves, i, 0)); return all; };
    using V = std::vector<int>;
    check (first (Arpeggio::up, 0, 4) == V { 60, 64, 67, 60 } && first (Arpeggio::down, 0, 4) == V { 67, 64, 60, 67 } && first (Arpeggio::upDown, 0, 5) == V { 60, 64, 67, 64, 60 }, "up, down, and there and back");
    check (first (Arpeggio::up, 1, 7) == V { 60, 64, 67, 72, 76, 79, 60 } && first (Arpeggio::up, -1, 3) == V { 48, 52, 55 }, "over the octaves");
    check (first (Arpeggio::asPlayed, 0, 3) == V { 64, 60, 67 } && first (Arpeggio::twice, 0, 4) == V { 60, 60, 64, 64 } && first (Arpeggio::inwards, 0, 3) == V { 67, 60, 64 }, "as played, each twice, inwards");
    check (first (Arpeggio::thumb, 0, 4) == V { 60, 64, 60, 67 } && first (Arpeggio::pinky, 0, 4) == V { 60, 67, 64, 67 }, "thumb and little finger");
    bool within = true;
    for (int type = 1; type < Arpeggio::numTypes; ++type)
        for (int octaves = -7; octaves <= 7; ++octaves)
            for (int n = 0; n < 200; ++n)
                within = within && Arpeggio::note (type, Notes::only (60), octaves, n, 3) >= 0 && Arpeggio::note (type, notes, octaves, n, 3) <= 127;
    check (within, "every kind, over any octaves");

    // The chords of the steps, an eighth each while they sound.
    Rig r;
    auto& p = r.pattern();
    p.mode = (std::uint8_t) Mode::poly;
    for (int i = 0; i < 8; ++i)
    {
        r.step (i).notes = notes;
        r.step (i).changeSound ([&] (Sound& s) { s.gate = i < 7 ? (int) gate::tie : 90; });
    }
    p.gridArp.type = Arpeggio::up;
    p.gridArp.division = 3;
    r.run (3.9);
    auto on = r.ons (1);
    check (on.size() == 4 && on[0].note == 60 && on[1].note == 64 && on[2].note == 67 && on[3].note == 60 && std::abs (on[3].beat - 1.5) < 0.01, "a tied chord is played note by note");
    check (r.silent() && ! r.everDoubled, "and ends with it");

    // Keys, held; pulses with something after each.
    Rig k;
    k.project.latch = 1;
    k.pattern().keyArp.type = Arpeggio::up;
    k.pattern().keyArp.pulses = 1;
    k.pattern().keyArp.repeats = 8;
    k.run (0.01);
    k.engine.keyDown (0, 0, 60, 100);
    k.engine.keyDown (0, 0, 72, 100);
    k.engine.keyUp (0, 0, 60);
    k.engine.keyUp (0, 0, 72);
    k.run (3.95);
    on = k.ons (1);
    check (on.size() == 8 && on[0].note == 60 && on[1].note == 72, "LATCH holds the keys; one pulse and eight after it, of which the first had gone by");
    k.project.latch = 0;
    k.run (0.1);
    k.events.clear();
    k.run (4.0);
    check (k.ons (1).empty() && k.silent(), "let go, it stops");
    k.pattern().keyArp.type = Arpeggio::off;
    k.project.roll = 5;
    k.engine.keyDown (0, 0, 50, 100);
    k.run (2.0);
    k.engine.keyUp (0, 0, 50);
    k.run (0.5);
    check (k.ons (1).size() == 4 && k.silent(), "ROLL: an eighth note, over and over");
}

void checkDrumsAndLuck()
{
    const auto drummed = [] (int density, int x)
    {
        Rig r;
        auto& p = r.pattern();
        p.mode = (std::uint8_t) Mode::multitrack;
        p.drums.density[0] = (std::uint8_t) density;
        p.drums.x = (std::uint8_t) x;
        for (auto& t : p.tracks)
            t.end = 31;
        r.run (8.0);
        std::vector<double> at;
        for (const auto& e : r.ons (1))
            at.push_back (std::round (e.beat * 4.0));
        return at;
    };
    const auto few = drummed (12, 0), many = drummed (70, 0);
    check (few.size() >= 7 && few[1] == 4.0 && few[2] == 8.0 && many.size() > few.size() && drummed (0, 0).empty(), "drums made up: four to the bar first, then more");
    check (drummed (40, 127) != drummed (40, 0), "and another style at the other side");

    Rig r;
    auto& p = r.pattern();
    p.mode = (std::uint8_t) Mode::stochastic;
    p.scale = 1; // major
    p.tune.density = 8;
    p.tune.newPitch = p.tune.newRhythm = 0;
    p.tune.octaves = 1 << 3 | 1 << 4;
    p.tune.notes[0] = 0;
    r.run (3.99);
    const auto one = r.ons (1);
    r.events.clear();
    r.run (4.0);
    const auto two = r.ons (1);
    bool same = one.size() == 16 && two.size() == 16, allowed = true;
    for (size_t i = 0; i < one.size(); ++i)
    {
        same = same && one[i].note == two[i].note;
        allowed = allowed && p.scaleOnRoot().has (one[i].note) && one[i].note % 12 != 0 && one[i].note >= 48 && one[i].note < 72;
    }
    check (same, "a tune by luck comes again while nothing is new");
    check (allowed, "of the notes and octaves that are likely");
    p.tune.newPitch = 8;
    r.events.clear();
    r.run (4.0);
    int changed = 0;
    const auto three = r.ons (1);
    for (size_t i = 0; i < std::min (one.size(), three.size()); ++i)
        changed += three[i].note != one[i].note;
    check (changed > 8, "and another each time when everything is");
    for (auto& w : p.tune.notes)
        w = 0;
    r.run (4.0);
    r.events.clear();
    r.run (4.0);
    check (r.ons (1).empty(), "without a likely note it rests");
}

void checkFollowing()
{
    const auto from = [] (double beat, double length, bool mutesLeader)
    {
        Rig r;
        auto& lead = r.pattern (3);
        lead.mode = (std::uint8_t) Mode::chord;
        lead.scale = 1;
        lead.steps[0][0].notes = Notes::only (60); // C major, then A minor
        lead.steps[0][8].notes = Notes::only (57);
        auto& p = r.pattern (0);
        p.root = 48;
        p.leader = 4;
        for (int i = 0; i < 16; ++i)
            p.steps[0][(size_t) i].notes = Notes::only (48 + i % 4); // four degrees
        r.s.muted[3] = mutesLeader;
        r.followSong (beat);
        r.run (length);
        std::vector<int> all;
        for (const auto& e : r.ons (1))
            all.push_back (e.note);
        return all;
    };
    using V = std::vector<int>;
    check (from (0.0, 3.99, false) == V { 48, 52, 55, 60, 48, 52, 55, 60, 45, 48, 52, 57, 45, 48, 52, 57 }, "a follower plays the leader's chords, from the very first step");
    check (from (3.0, 0.95, false) == V { 45, 48, 52, 57 }, "also from the middle of the song");
    check (from (0.0, 0.95, true) == V { 48, 49, 50, 51 }, "a muted leader leads nobody");
}

void checkMatrix()
{
    const auto lane = [] (Pattern& p, int row, int kind) -> Lane& { return p.matrix[(size_t) row].lanes[(size_t) kind]; };
    const auto setUp = [&] (Rig& r) -> Pattern&
    {
        auto& p = r.pattern();
        p.mode = (std::uint8_t) Mode::matriceal;
        p.tracks[0].note = 48;
        for (int i = 0; i < 16; i += 4)
            lane (p, 0, Lane::trigger).steps[(size_t) i].value = 1;
        return p;
    };
    const auto notesOn = [] (const Rig& r) { std::vector<int> all; for (const auto& e : r.ons (1)) all.push_back (e.note); return all; };
    using V = std::vector<int>;
    {
        Rig r;
        auto& p = setUp (r);
        p.scale = 1;
        auto& notes = lane (p, 0, Lane::note);
        notes.end = 4; // five steps against sixteen
        notes.steps[4].value = 2;
        notes.steps[3].value = 1;
        r.run (4.95);
        check (notesOn (r) == V { 48, 52, 50, 48, 48 }, "a lane of its own length against the triggers");
    }
    {
        Rig r;
        auto& p = setUp (r);
        lane (p, 0, Lane::interval).steps[0].value = 3;
        r.run (12.9);
        const auto all = notesOn (r);
        check (all.size() == 13 && all[0] == 51 && all[3] == 51 && all[4] == 54 && all[8] == 41, "an interval climbs each time round, and turns over at the limit");
    }
    {
        Rig r;
        auto& p = setUp (r);
        lane (p, 0, Lane::pulses).steps[0].value = 3;
        r.run (4.4);
        const auto on = r.ons (1);
        check (on.size() == 6 && std::abs (on[2].beat - 0.5) < 0.01 && std::abs (on[3].beat - 1.5) < 0.01, "a step of three pulses lasts three times as long and sounds each");
        const auto again = [&r]
        {
            r.engine.setRunning (false, true);
            r.run (0.1);
            r.engine.setRunning (true, true);
            r.events.clear();
        };
        p.matrix[0].pulseType = Matrix::tied;
        again();
        r.run (1.4);
        check (r.ons (1).size() == 1 && r.events.size() == 2 && r.events[1].beat > 0.6 && r.events[1].beat < 0.7, "or once, held through them");
        p.matrix[0].pulseType = Matrix::firstOnly;
        p.matrix[0].restart = 6; // two on the first step, then the second begins again
        again();
        r.run (4.4);
        check (r.ons (1).size() == 3 && std::abs (r.ons (1)[1].beat - 1.5) < 0.01, "RLen sends every lane back to its beginning");
    }
    {
        // Started in the middle of a song, it is where it would have been.
        const auto from = [&] (double beat, double length)
        {
            Rig r;
            auto& p = setUp (r);
            lane (p, 0, Lane::pulses).end = 6;
            lane (p, 0, Lane::pulses).steps[2].value = 4;
            lane (p, 0, Lane::note).steps[4].value = 5;
            lane (p, 0, Lane::note).division = 4;
            lane (p, 0, Lane::octave).steps[8].value = 1;
            r.followSong (beat);
            r.run (length);
            std::vector<std::pair<long, int>> all;
            for (const auto& e : r.ons (1))
                if (e.beat > 605.0)
                    all.push_back ({ std::lround (e.beat * 100.0), e.note });
            return all;
        };
        const auto late = from (600.0, 20.0), early = from (560.0, 60.0);
        check (late.size() > 5 && late == early, "wherever the song is started, it is at the same place");
    }
}

// Everything at once, thrown at random: nothing may hang, sound for ever or run away.
// What the lanes, the LFOs and the inputs move, inside and outside.
void checkMods()
{
    {
        Rig r (false);
        auto& p = r.pattern();
        for (int i = 0; i < 16; ++i)
            r.put (i, 60);
        auto& lane = p.mods[0];
        lane.to[0] = (std::uint8_t) ModTo::velocity;
        lane.steps[1] = 40; lane.steps[2] = -100; lane.steps[3] = 100;
        lane.sends[0] = send::firstController + 74;
        lane.sends[1] = send::bend;
        r.engine.setRunning (true, true);
        r.run (3.9);
        const auto e = r.ons();
        check (e.size() >= 4 && e[0].velocity == 75 && e[1].velocity == 75 + 51 && e[2].velocity == 1 && e[3].velocity == 127, "a lane moves the velocity step by step, within its limits");
        std::vector<int> cc, bends;
        for (const auto& x : r.sent)
            (x.what == send::bend ? bends : cc).push_back (x.value);
        check (cc == std::vector<int> ({ 0, 51, 0, 127, 0 }), "a controller is sent only as it changes, and none below nought");
        check (bends == std::vector<int> ({ 8192, 11469, 0, 16383, 8192 }), "the wheel goes both ways");
        lane.offset = 50;
        r.run (0.1);
        check (r.sent.back().value == 12288 || r.sent.back().value == 64, "its offset moves the whole of it");
        r.engine.setRunning (false, true);
        r.run (0.1);
        check (r.sent.back().what == send::bend && r.sent.back().value == send::centre, "and goes back to its middle when it stops");
    }
    {
        Rig r (false);
        for (int i = 0; i < 16; ++i)
            r.put (i, 60);
        auto& p = r.pattern();
        p.scale = 1; p.root = 48; // major
        p.mods[2].to[1] = (std::uint8_t) ModTo::pitch;
        p.mods[2].amount[1] = 50;
        for (int i = 0; i < 16; ++i)
            p.mods[2].steps[(size_t) i] = (std::int8_t) (i % 2 ? 100 : 0);
        p.mods[3].to[0] = (std::uint8_t) ModTo::chance;
        p.mods[3].linked = 0; p.mods[3].init = 0; p.mods[3].end = 1; // two steps of its own
        p.mods[3].steps[0] = -100;
        r.engine.setRunning (true, true);
        r.run (3.9);
        const auto n = r.notes();
        check (n.size() == 8 && n[0] == 72, "a lane of its own length rests every other step, and half of a lane is an octave");
        p.mods[3].muted = 1; r.events.clear();
        r.run (2.0);
        check (r.ons().size() == 8, "a muted lane does nothing");
    }
    {
        // The song's place decides, so a render from the middle hears the same.
        const auto from = [] (double beat)
        {
            Rig r;
            for (int i = 0; i < 16; ++i)
                r.put (i, 60);
            auto& p = r.pattern();
            p.lfos[0].wave = waves::line; p.lfos[0].to = (std::uint8_t) ModTo::velocity; p.lfos[0].amount = 60; p.lfos[0].rate = -7;
            p.mods[1].random = 80; p.mods[1].to[0] = (std::uint8_t) ModTo::gate;
            r.followSong (beat);
            r.run (12.02 - beat);
            std::vector<int> v;
            for (const auto& e : r.ons())
                if (e.beat > 8.1)
                    v.push_back (e.velocity);
            return v;
        };
        const auto a = from (0.0), b = from (7.9);
        check (a.size() > 10 && a == b, "luck and LFOs give the same at the same place in the song");
    }
    {
        Rig r (false);
        auto& p = r.pattern();
        r.put (0, 60);
        r.project.cvs[0].type = CvSocket::firstSource + 0;
        r.project.cvs[1].sequencer = 1; r.project.cvs[1].type = CvSocket::firstSource + numModLanes;
        r.project.gates[0].type = GateSocket::over; r.project.gates[0].voice = 0; r.project.gates[0].threshold = 64;
        p.mods[0].steps[0] = 100; p.mods[0].steps[1] = 40;
        p.lfos[0].wave = waves::square; p.lfos[0].rate = -8; // a bar and more
        r.engine.setRunning (true, true);
        r.run (0.2);
        auto& bay = r.engine.patchBay();
        const auto volts = [&] (const char* id) { return bay.readOutput (bay.findOutput (id)); };
        check (near (volts ("cv1"), 5.0) && near (volts ("cv2"), 5.0) && volts ("gate1") > 4.0f, "a lane and an LFO at the sockets, and a gate while the lane is high");
        r.run (0.25);
        check (near (volts ("cv1"), 2.0) && volts ("gate1") < 1.0f, "and at the next step");
        check (std::abs (volts ("cv1")) < 5.1f, "within its volts");
    }
    {
        Rig r (false);
        for (int i = 0; i < 16; ++i)
            r.put (i, 60);
        auto& bay = r.engine.patchBay();
        bay.setExternal (0, 1);
        bay.resolveIfChanged();
        bay.writeExternal (0, 2.5f);
        r.project.inputs[0].to = (std::uint8_t) ModTo::octave;
        r.project.inputs[0].sends = send::firstController + 1;
        r.engine.setRunning (true, true);
        r.run (0.2);
        check (! r.notes().empty() && r.notes()[0] == 84 && ! r.sent.empty() && r.sent[0].value == 64, "volts at CV IN 1 move the octave and a controller");
    }
    {
        Rig r (false);
        r.put (0, 60);
        r.project.recording = 1;
        r.engine.setRunning (true, true);
        r.run (0.1);
        r.project.hands[4] = 70;
        r.run (0.5);
        const auto& lane = r.pattern().mods[4];
        check (lane.steps[0] == 70 && lane.steps[1] == 70 && lane.steps[2] == 70 && lane.steps[5] == 0, "a lane's knob turned while recording writes the steps it passes, and no more");
    }
}

void checkStages()
{
    const std::vector<double> none;
    const auto beats = [] (const Rig& r) { std::vector<double> b; for (const auto& e : r.ons()) b.push_back (e.beat); return b; };
    const auto are = [] (const std::vector<double>& a, const std::vector<double>& b) { return a.size() >= b.size() && std::equal (b.begin(), b.end(), a.begin(), [] (double x, double y) { return near (x, y); }); };
    const auto play = [] (Rig& r, double howLong) { r.engine.setRunning (false, true); r.run (0.02); r.engine.setRunning (true, true); r.events.clear(); r.run (howLong); };
    {
        // Three triggers over four notes: the tune goes round against the rhythm. One trigger strikes twice.
        Rig r;
        auto& p = r.pattern();
        p.mode = (std::uint8_t) Mode::domino;
        p.tracks[0].end = 7;
        p.tracks[1].end = 3;
        for (int at : { 0, 3, 6 }) r.put (at, 60);
        for (int i = 0; i < 4; ++i) r.put (i, 70 + i, 1);
        r.step (2, 1).changeSound ([] (Sound& s) { s.velocity = 33; });
        play (r, 3.9);
        check (r.notes() == std::vector<int> { 70, 71, 72, 73, 70, 71 } && are (beats (r), { 0.0, 0.75, 1.5, 2.0, 2.75, 3.5 }) && r.ons()[2].velocity == 33, "a domino's triggers move its notes on by one");
        r.step (3).changeSound ([] (Sound& s) { s.repeats = 2; });
        play (r, 1.9);
        check (r.notes() == std::vector<int> { 70, 71, 72, 73 } && are (beats (r), { 0.0, 0.75, 0.875, 1.5 }), "and so does each repeat");
        r.put (0, 77, 1); r.put (0, 79, 1); r.put (0, 81, 1);
        play (r, 0.2);
        check (r.ons().size() == 4, "a chord of up to four notes");
        r.step (1, 1) = Step();
        play (r, 0.8);
        check (r.ons().size() == 4, "a note that is not there is a rest");
        check (r.engine.playingStep (0, 0) == 3 && r.engine.playingStep (0, 1) == 1, "the panel sees both");
    }
    for (const bool lucky : { false, true })
    {
        // From the middle of the song it has the same notes as when it is played all the way.
        const auto tune = [lucky] (Rig& r)
        {
            auto& p = r.pattern();
            p.mode = (std::uint8_t) Mode::domino;
            p.tracks[0].end = 10;
            p.tracks[1].end = 6;
            for (int at : { 0, 2, 3, 7, 9 }) r.put (at, 60);
            for (int i = 0; i < 7; ++i) r.put (i, 50 + i, 1);
            r.step (3).changeSound ([] (Sound& s) { s.repeats = 3; s.duration = 5; }); // the step at 7 cuts them short
            if (lucky)
            {
                r.step (2).changeSound ([] (Sound& s) { s.trig = 50; });
                r.step (3).changeSound ([] (Sound& s) { s.repeatChance = 60; });
                r.step (9).changeSound ([] (Sound& s) { s.trig = when::before; });
                p.wander.trig = 20;
            }
        };
        Rig all, late;
        tune (all); tune (late);
        all.followSong (0.0); late.followSong (17.0);
        all.run (32.0); late.run (15.0);
        std::vector<int> a, b;
        for (const auto& e : all.ons()) if (e.beat > 19.0 && e.beat < 31.9) a.push_back (e.note);
        for (const auto& e : late.ons()) if (e.beat > 19.0 && e.beat < 31.9) b.push_back (e.note);
        check (a.size() > 10 && a == b, lucky ? "with luck as well" : "a domino started in the middle of the song falls to the same place");
    }
    {
        // Stages of 3, 1 and 2 steps, the second a rest.
        Rig r;
        auto& p = r.pattern();
        p.mode = (std::uint8_t) Mode::saga;
        p.tracks[0].end = 2;
        r.put (0, 60); r.put (0, 64); r.put (2, 62);
        const int lengths[] = { 3, 1, 2 };
        for (int i = 0; i < 3; ++i) r.step (i).changeSound ([&] (Sound& s) { s.duration = lengths[i]; });
        play (r, 2.9);
        check (r.notes() == std::vector<int> { 60, 64, 62, 60, 64, 62 } && are (beats (r), { 0.0, 0.0, 1.0, 1.5, 1.5, 2.5 }), "a saga's stages last as long as they say");
        check (near (r.endOf (60), 0.375) && near (r.endOf (62), 1.25), "and their gates are of their whole length");
        // One made longer while it plays moves all that come after it.
        r.step (1).changeSound ([] (Sound& s) { s.duration = 3; });
        r.events.clear();
        r.run (4.0);
        bool inPlace = ! r.ons().empty();
        for (const auto& e : r.ons())
        {
            const double within = std::fmod (e.beat + 1.0e-3, 2.0);
            inPlace = inPlace && within < 0.004 == (e.note != 62) && (within > 1.499 && within < 1.504) == (e.note == 62);
        }
        check (inPlace, "a stage made longer while it plays moves the rest, and nothing is out of place");
        for (int d = 0; d < (int) Direction::count; ++d)
        {
            p.tracks[0].direction = (std::uint8_t) d;
            Rig late;
            late.pattern().mode = (std::uint8_t) Mode::saga;
            for (int i = 0; i < 3; ++i) late.pattern().steps[0][(size_t) i] = p.steps[0][(size_t) i];
            late.pattern().tracks[0].end = 2;
            late.pattern().tracks[0].direction = (std::uint8_t) d;
            Rig first;
            first.pattern().tracks[0].end = 2;
            first.pattern().steps[0] = p.steps[0];
            first.pattern().mode = (std::uint8_t) Mode::saga;
            first.pattern().tracks[0].direction = (std::uint8_t) d;
            first.followSong (0.0); late.followSong (31.3);
            first.run (48.0); late.run (16.0);
            const auto from = [] (const Rig& rig) { std::vector<std::pair<int, int>> v; for (const auto& e : rig.ons()) if (e.beat > 36.0 && e.beat < 47.0) v.push_back ({ (int) std::lround (e.beat * 100.0), e.note }); return v; };
            check (from (first) == from (late) && ! from (first).empty(), directionNames[d]);
        }
    }
    {
        // A tune turned into stages or dominoes, and back, sounds the same.
        const auto tune = [] (Pattern& p)
        {
            for (const auto& [at, note] : { std::pair { 0, 60 }, { 3, 62 }, { 4, 64 }, { 10, 65 }, { 14, 67 } })
                p.steps[0][(size_t) at].notes = Notes::only (note);
            p.steps[0][4].changeSound ([] (Sound& s) { s.gate = gate::tie; s.velocity = 111; });
        };
        const auto heard = [&] (void (*to) (Pattern&), Mode mode, void (*back) (Pattern&))
        {
            Rig r;
            tune (r.pattern());
            if (to != nullptr) { to (r.pattern()); r.pattern().mode = (std::uint8_t) mode; }
            if (back != nullptr) { back (r.pattern()); r.pattern().mode = (std::uint8_t) Mode::mono; }
            play (r, 7.9);
            std::vector<std::array<int, 3>> v;
            for (const auto& e : r.ons()) v.push_back ({ (int) std::lround (e.beat * 100.0), e.note, e.velocity });
            return v;
        };
        const auto as = heard (nullptr, Mode::mono, nullptr);
        check (as.size() == 10 && heard (convert::toDomino, Mode::domino, nullptr) == as && heard (convert::toSaga, Mode::saga, nullptr) == as, "a tune made into a domino or a saga is the same tune");
        check (heard (convert::toDomino, Mode::domino, convert::fromDomino) == as && heard (convert::toSaga, Mode::saga, convert::fromSaga) == as, "and so it is when it is made back");
    }
    {
        // A MIDI file of one bar.
        Rig r;
        auto clip = std::make_shared<Clip>();
        clip->notes = { { 0, 24, 60, 90 }, { 0, 48, 64, 80 }, { 36, 6, 67, 70 }, { 95, 10, 72, 60 } };
        auto fresh = std::make_unique<Pattern>();
        fresh->mode = (std::uint8_t) Mode::player;
        fresh->clip = clip;
        r.project.playing.put (0, std::move (fresh));
        play (r, 7.98);
        check (r.notes() == std::vector<int> { 60, 64, 67, 72, 60, 64, 67, 72 } && are (beats (r), { 0.0, 0.0, 1.5, 95.0 / 24.0, 4.0, 4.0, 5.5, 4.0 + 95.0 / 24.0 }) && r.ons()[1].velocity == 80, "a MIDI file goes round, bar for bar");
        check (near (r.endOf (60), 1.0) && near (r.endOf (64), 2.0), "with its own lengths");
        Rig late;
        late.project.playing.put (0, std::make_unique<Pattern> (r.pattern()));
        late.s.transpose[0] = 12;
        late.followSong (13.0);
        late.run (1.0);
        check (late.notes() == std::vector<int> { 79 } && near (late.ons()[0].beat, 13.5), "from the middle of the song, and transposed");
        Rig empty;
        empty.pattern().mode = (std::uint8_t) Mode::player;
        empty.run (2.0);
        check (empty.events.empty(), "with no file it is silent");
    }
}

// Songs, loops, grooves and what PERFORM does.
void checkSongs()
{
    const auto at = [] (const Rig& r) { std::vector<std::pair<int, int>> v; for (const auto& e : r.ons()) v.push_back ({ (int) std::lround (e.beat * 4.0), e.note }); return v; };
    using Heard = std::vector<std::pair<int, int>>;
    const auto keep = [] (Rig& r, int s, int slot, int note, int steps)
    {
        auto p = std::make_unique<Pattern>();
        p->tracks[0].end = (std::uint8_t) (steps - 1);
        p->tracks[0].channel = (std::uint8_t) s;
        p->steps[0][0].notes = Notes::only (note);
        r.project.saved[(size_t) s][(size_t) slot] = std::move (p);
    };
    const auto make = [&] (Rig& r)
    {
        keep (r, 0, 0, 60, 16); keep (r, 0, 1, 62, 8); keep (r, 1, 0, 40, 16);
        auto& lane = r.project.song().lanes[0];
        lane[0] = { 1, 1 }; lane[1] = { 2, 2 }; lane[3] = { SongSlot::blank, 1 }; // the third is empty, and passed over
        r.project.songIsArmed = true;
        r.project.refreshSong();
    };
    const Heard once { { 0, 60 }, { 16, 62 }, { 24, 62 }, { 48, 60 }, { 64, 62 }, { 72, 62 } };
    {
        Rig r (false);
        make (r);
        r.put (0, 50, 0, 1); // the second sequencer has nothing in the song and goes on with its own
        r.engine.beginBlock (r.s);
        r.engine.setRunning (true, true);
        r.run (23.9);
        std::vector<std::pair<int, int>> own, song;
        for (const auto& e : at (r)) (e.second == 50 ? own : song).push_back (e);
        check (song == once && own.size() == 6, "a song goes from slot to slot, over an empty one, and round again");
        check (r.project.columnOn[0] == 3 && r.project.columnOn[1] == -1, "the panel knows the slot");
        r.engine.setRunning (false, true);
        r.run (0.05);
        check (r.project.columnOn[0] == -1 && ! r.project.inSong (0), "stopped, each sequencer shows its own pattern");
        r.events.clear();
        r.engine.setRunning (true, true);
        r.run (3.0);
        check (r.notes (1) == std::vector<int> { 60 }, "and it begins at the beginning");
    }
    for (const double from : { 5.1, 30.0, 47.3 })
    {
        Rig r;
        make (r);
        for (auto& slot : r.project.song().lanes[0])
            slot.then = SongSlot::random;
        r.project.refreshSong();
        Rig late;
        make (late);
        late.project.song() = r.project.song();
        late.project.refreshSong();
        r.followSong (0.0); late.followSong (from);
        r.run (64.0); late.run (64.0 - from);
        Heard a, b;
        for (const auto& e : at (r)) if (e.first > 200) a.push_back (e);
        for (const auto& e : at (late)) if (e.first > 200) b.push_back (e);
        check (! a.empty() && a == b, "from any place in the song it is where it would have been");
    }
    {
        Rig r;
        make (r);
        auto& song = r.project.song();
        song.lanes[1][1] = { 1, 7 };
        song.master = 1;
        song.lanes[0][1].program = 12; song.lanes[0][1].bank = 3;
        r.project.refreshSong();
        r.followSong (0.0);
        r.run (3.9);
        check (r.programs.empty(), "no program before its time");
        r.run (0.08);
        check (r.programs.size() == 1 && r.programs[0] == std::array { 1, 2, 11 }, "a slot's program goes out a little ahead of it");
        r.run (12.0);
        std::vector<std::pair<int, int>> second;
        for (const auto& e : r.ons (2)) second.push_back ({ (int) std::lround (e.beat * 4.0), e.note });
        check (second == Heard { { 16, 40 } }, "a master lane leads the others");
    }
    {
        Rig r;
        make (r);
        auto& lane = r.project.song().lanes[0];
        lane[0].repeats = 0; // for ever
        r.project.refreshSong();
        r.followSong (0.0);
        r.run (17.0);
        check (r.project.columnOn[0] == 0 && r.ons().size() == 5, "a slot without end goes on");
        r.project.actions.push ({ Action::playSlot, 0, 0, 1, 0 });
        r.run (0.5);
        check (r.project.columnNext[0] == 1 && r.project.columnOn[0] == 0, "one chosen by hand waits for the end of the pattern");
        r.events.clear();
        r.run (6.6);
        check (at (r) == Heard { { 80, 62 }, { 88, 62 } } && r.project.columnOn[0] == 3, "and then plays, and the song goes on from there");
        // Changed while it plays, it keeps its place.
        r.project.saved[0][1]->steps[0][4].notes = Notes::only (99);
        r.project.refreshSong();
        r.run (0.2);
        check (r.project.columnOn[0] == 3, "a change to the song keeps the place");
        r.project.songIsArmed = false;
        r.project.refreshSong();
        r.run (0.1);
        check (r.project.columnOn[0] == -1, "and without a song each has its own again");
    }
    {
        Rig r;
        for (int i = 0; i < 16; ++i) r.put (i, 40 + i);
        r.followSong (0.0);
        r.run (1.1);
        auto& loop = r.project.loops[0][0];
        loop.first = 4; loop.length = 3; loop.isOn = 1;
        r.events.clear();
        r.run (1.5);
        check (r.notes() == std::vector<int> { 46, 44, 45, 46, 44, 45 }, "a loop goes round in time with the song");
        loop.isOn = 0;
        r.events.clear();
        r.run (0.5);
        check (r.notes() == std::vector<int> { 51, 52 }, "and after it the line is where it would have been");
        loop.isOn = 1; loop.rate = 8; // 1/32
        r.events.clear();
        r.run (1.0);
        check (r.ons().size() >= 7 && r.ons().size() <= 9, "at a rate of its own");
        loop.isOn = 0;
        r.project.turned[0] = 2;
        r.run (0.3);
        r.events.clear();
        r.run (4.0);
        bool turned = r.ons().size() == 16;
        for (const auto& e : r.ons()) turned = turned && e.note == 40 + ((int) std::lround (e.beat * 4.0) + 14) % 16;
        check (turned, "a sequence turned by two steps");
    }
    {
        Rig r;
        for (int i = 0; i < 16; ++i) r.put (i, 60);
        r.project.groove = 2;
        r.followSong (0.0);
        r.run (3.9);
        const auto& g = grooves[1];
        bool right = r.ons().size() == 16;
        for (size_t i = 0; right && i < 16; ++i)
            right = near (r.ons()[i].beat, (double) i * 0.25 + g.late[i] * 0.0025, 0.003) && std::abs (r.ons()[i].velocity - 75.0 * (1.0 + g.accent[i] * 0.01)) < 1.01;
        check (right, "a groove moves the steps and shapes their loudness");
        r.project.grooveTime = 0; r.project.grooveAccent = 0;
        r.run (0.3);
        r.events.clear();
        r.run (3.9);
        bool plain = true;
        for (const auto& e : r.ons()) plain = plain && e.velocity == 75 && near (std::fmod (e.beat + 0.001, 0.25), 0.001);
        check (plain, "and none of it does nothing");
    }
}

void checkRandomUse()
{
    Rig r;
    omega::Random random (77);
    const auto upTo = [&random] (int n) { return (int) (random.nextU32() % (std::uint32_t) n); };
    r.followSong (0.0);
    for (int turn = 0; turn < 1500; ++turn)
    {
        const int q = upTo (8), row = upTo (8), at = upTo (maxSteps);
        auto& p = r.pattern (q);
        if (upTo (9) == 0)
        {
            auto& l = r.project.loops[(size_t) q][(size_t) row];
            l.first = (std::uint8_t) upTo (maxSteps); l.length = (std::uint8_t) upTo (20); l.rate = (std::uint8_t) upTo (12); l.isOn = (std::uint8_t) upTo (2);
            r.project.turned[(size_t) q] = (std::int8_t) (upTo (15) - 7); r.project.fill[(size_t) q] = (std::uint8_t) (upTo (2) * upTo (13));
            r.project.groove = (std::uint8_t) upTo (16); r.project.grooveLength = (std::uint8_t) upTo (20);
        }
        if (upTo (20) == 0)
        {
            auto& slot = r.project.song().lanes[(size_t) q][(size_t) upTo (6)];
            slot = { upTo (numSlots + 2), upTo (3), upTo (SongSlot::numNexts), upTo (3), upTo (3) };
            r.project.saved[(size_t) q][(size_t) upTo (numSlots)] = std::make_unique<Pattern> (p);
            r.project.song().master = upTo (4) == 0 ? upTo (9) : 0;
            r.project.songIsArmed = upTo (4) != 0;
            r.project.refreshSong();
        }
        if (upTo (20) == 0)
            r.project.actions.push ({ Action::playSlot, (std::uint8_t) q, 0, (std::uint8_t) upTo (8), 0 });
        switch (upTo (17))
        {
            case 0: p.mode = (std::uint8_t) (upTo (3) == 0 ? (Mode) ((int) Mode::domino + upTo (3)) : upTo (4) == 0 ? Mode::matriceal : upTo (4) == 0 ? Mode::stochastic : upTo (3) == 0 ? Mode::multitrack : upTo (3) == 0 ? Mode::chord : upTo (2) ? Mode::poly : Mode::mono); p.bass = (std::uint8_t) upTo (2); p.leader = (std::uint8_t) (upTo (2) * upTo (9)); break;
            case 1: p.tracks[(size_t) row].division = (std::uint8_t) upTo (numDivisions); break;
            case 2: p.tracks[(size_t) row].init = (std::uint8_t) upTo (maxSteps); p.tracks[(size_t) row].end = (std::uint8_t) upTo (maxSteps); break;
            case 3: p.tracks[(size_t) row].direction = (std::uint8_t) upTo ((int) Direction::count); break;
            case 4: r.songBeat = upTo (64) + 0.13 * upTo (9); break;
            case 5: { auto f = std::make_unique<Pattern> (p);
                auto clip = std::make_shared<Clip>();
                clip->bars = 1 + upTo (2);
                for (int n = 0, tick = 0; n < 30; ++n)
                    clip->notes.push_back ({ (std::uint16_t) (tick = std::min (tick + upTo (8), clip->ticks() - 1)), (std::uint16_t) (1 + upTo (60)), (std::uint8_t) upTo (128), 90 });
                f->clip = clip;
                upTo (2) ? r.project.playing.put ((size_t) q, std::move (f)) : r.project.playing.launch ((size_t) q, std::move (f)); break; }
            case 9: *p.wander.all()[(size_t) upTo (7)] = (std::int8_t) (upTo (201) - 100); break;
            case 10:
                (upTo (2) ? p.gridArp : p.keyArp).type = (std::uint8_t) upTo (Arpeggio::numTypes);
                (upTo (2) ? p.gridArp : p.keyArp).division = (std::uint8_t) upTo (numDivisions);
                p.keyArp.octaves = (std::int8_t) (upTo (15) - 7);
                p.gridArp.pulses = (std::uint8_t) upTo (33);
                r.project.latch = (std::uint8_t) upTo (2);
                r.project.roll = (std::uint8_t) (upTo (2) * upTo (9));
                r.project.recording = (std::uint8_t) (upTo (4) == 0);
                break;
            case 11:
            {
                auto& m = p.matrix[(size_t) upTo (numMatrixTracks)];
                for (auto& l : m.lanes)
                {
                    l.steps[(size_t) upTo (16)].value = (std::int8_t) (upTo (256) - 128);
                    l.steps[(size_t) upTo (16)].chance = (std::uint8_t) upTo (101);
                    l.direction = (std::uint8_t) upTo ((int) Direction::count);
                    l.init = (std::uint8_t) upTo (16);
                    l.end = (std::uint8_t) upTo (16);
                    l.division = (std::uint8_t) upTo (numDivisions + 1);
                }
                m.restart = (std::uint8_t) (upTo (2) * upTo (40));
                m.pulseType = (std::uint8_t) upTo (3);
                break;
            }
            case 12: p.drums.density[(size_t) upTo (3)] = (std::uint8_t) upTo (101); p.drums.x = (std::uint8_t) upTo (128); p.tune.newPitch = (std::uint8_t) upTo (9); p.tune.newRhythm = (std::uint8_t) upTo (9); break;
            case 13:
            {
                auto& m = p.mods[(size_t) upTo (numModLanes)];
                m.steps[(size_t) at] = (std::int8_t) (upTo (256) - 128);
                m.to[(size_t) upTo (2)] = (std::uint8_t) upTo (256);
                m.sends[(size_t) upTo (2)] = (std::uint8_t) upTo (256);
                m.low = (std::int8_t) (upTo (256) - 128);
                m.init = (std::uint8_t) upTo (256); m.end = (std::uint8_t) upTo (256); m.division = (std::uint8_t) upTo (256); m.linked = (std::uint8_t) upTo (2);
                m.smooth = (std::uint8_t) upTo (101); m.random = (std::int8_t) (upTo (256) - 128);
                r.project.hands[(size_t) upTo (numModLanes)] = (std::int16_t) (upTo (400) - 200);
                break;
            }
            case 14:
            {
                auto& l = p.lfos[(size_t) upTo (numLfos)];
                l.wave = (std::uint8_t) upTo (256); l.to = (std::uint8_t) upTo (256); l.sends = (std::uint8_t) upTo (256); l.rate = (std::int8_t) (upTo (256) - 128);
                l.amount = (std::int8_t) (upTo (256) - 128); l.retrigger = (std::uint8_t) upTo (2); l.phase = (std::uint8_t) upTo (256);
                r.project.cvs[(size_t) upTo (numCvs)].type = (std::uint8_t) upTo (256);
                r.project.gates[(size_t) upTo (numGates)].type = (std::uint8_t) upTo (GateSocket::numTypes);
                r.project.inputs[(size_t) upTo (2)].to = (std::uint8_t) upTo (256);
                break;
            }
            case 6: r.s.muted[(size_t) q] = upTo (2) != 0; break;
            case 7: r.engine.keyDown (q, row, 40 + upTo (30), 80); break;
            case 8: r.engine.keyUp (q, row, 40 + upTo (30)); break;
            default:
                p.steps[(size_t) row][(size_t) at].notes = Notes::with (p.steps[(size_t) row][(size_t) at].notes, 30 + upTo (60), 7);
                p.steps[(size_t) row][(size_t) at].sound = ((std::uint64_t) random.nextU32() << 32 | random.nextU32());
                p.steps[(size_t) row][(size_t) at].climb = ((std::uint64_t) random.nextU32() << 32 | random.nextU32());
                p.steps[(size_t) row][(size_t) at].chord = random.nextU32();
        }
        r.run (0.07);
    }
    const auto played = r.events.size();
    r.engine.allNotesOff();
    r.engine.setRunning (false, true);
    r.run (0.1);
    check (played > 200 && r.silent() && ! r.everDoubled, "1500 random turns: it plays on, and every note that began has ended");
}
} // namespace

int main()
{
    checkWords();
    checkScales();
    checkClimbs();
    checkDirections();
    checkPlaying();
    checkGates();
    checkTiming();
    checkConditions();
    checkRepeats();
    checkModes();
    checkSong();
    checkSwapping();
    checkRecording();
    checkSockets();
    checkWandering();
    checkChords();
    checkArps();
    checkDrumsAndLuck();
    checkMatrix();
    checkFollowing();
    checkMods();
    checkStages();
    checkSongs();
    checkRandomUse();
    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
