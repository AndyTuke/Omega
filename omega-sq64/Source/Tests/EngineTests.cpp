// Unit tests for the SQ-64's engine and patterns: JUCE-free, so a plain executable run by CTest.

#include "Audio/Sq64Engine.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <cstdio>
#include <map>
#include <vector>

namespace
{
using namespace omega::sq64;
using omega::NoteSet;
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

struct Rig : Sq64Engine::Listener
{
    std::unique_ptr<Project> held = std::make_unique<Project>();
    Project& project = *held;
    Settings settings;
    std::vector<Event> events;
    struct Change { double beat; int channel, number, value; };
    std::vector<Change> changes;
    std::unique_ptr<Sq64Engine> engine;
    std::map<std::pair<int, int>, int> down;
    bool isBalanced = true;

    Rig()
    {
        settings.source = omega::StepClock::fromClock;
        engine = std::make_unique<Sq64Engine> (project, *this);
        engine->prepare (rate);
    }
    void noteChanged (int channel, int note, bool on, int velocity) override
    {
        events.push_back ({ engine->beatNow(), channel, note, velocity, on });
        auto& n = down[{ channel, note }];
        n += on ? 1 : -1;
        isBalanced = isBalanced && (n == 0 || n == 1) && note >= 0 && note < 128 && (! on || (velocity > 0 && velocity < 128));
    }
    void controllerChanged (int channel, int number, int value) override { changes.push_back ({ engine->beatNow(), channel, number, value }); }
    Pattern& pattern (int line, int which = 0) { return project.content().patterns[(size_t) line][(size_t) which]; }
    Step& on (int line, int step, int note = 60, int which = 0)
    {
        auto& s = pattern (line, which).steps[(size_t) step];
        s.notes = NoteSet::only (note);
        s.change ([] (Sound& x) { x.isOn = true; });
        return s;
    }
    void start() { engine->beginBlock (settings); engine->setRunning (true, true); }
    void run (double beats)
    {
        const auto samples = (long) (beats * 60.0 / settings.tempo * rate);
        for (long i = 0; i < samples; ++i)
        {
            if (i % 64 == 0)
                engine->beginBlock (settings);
            engine->tick();
        }
    }
    bool nothingRings() const { for (const auto& [key, n] : down) if (n != 0) return false; return true; }
    std::vector<Event> ons (int channel = 0) const { std::vector<Event> all; for (const auto& e : events) if (e.on && (channel == 0 || e.channel == channel)) all.push_back (e); return all; }
    std::vector<int> notes (int channel = 0) const { std::vector<int> all; for (const auto& e : ons (channel)) all.push_back (e.note); return all; }
    std::vector<double> times (int channel = 0) const { std::vector<double> all; for (const auto& e : ons (channel)) all.push_back (e.beat); return all; }
    double lengthOf (size_t which) const
    {
        size_t n = 0;
        for (size_t i = 0; i < events.size(); ++i)
            if (events[i].on && n++ == which)
                for (size_t j = i + 1; j < events.size(); ++j)
                    if (! events[j].on && events[j].note == events[i].note && events[j].channel == events[i].channel)
                        return events[j].beat - events[i].beat;
        return -1.0;
    }
    float volts (Output o) { return engine->patchBay().readOutput (o); }
};
bool near (double a, double b, double by = 0.002) { return std::abs (a - b) < by; }
bool near (const std::vector<double>& a, const std::vector<double>& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (! near (a[i], b[i]))
            return false;
    return true;
}
using Ints = std::vector<int>;
using Beats = std::vector<double>;

void checkWords()
{
    Sound s;
    s.isOn = true; s.gate = gates::longestSlide; s.offset = -50; s.plays = playsWhen[0]; s.slice = slices::of (slices::up, 16); s.mod = 254; s.modLuck = 100; s.modRange = 77;
    const auto t = Sound::from (s.packed());
    check (t.packed() == s.packed() && t.isOn && t.gate == 201 && t.offset == -50 && t.plays == playsWhen[0] && slices::number (t.slice) == 16 && slices::kind (t.slice) == slices::up && t.mod == 254
           && t.modLuck == 100 && t.modRange == 77, "a step's word holds all of it");
    const auto wild = Sound::from (~0ull);
    check (wild.gate <= 201 && wild.plays < when::numConditions && wild.offset <= 49 && wild.slice < slices::count && wild.mod <= 254, "nonsense comes out in range");
    check (Pattern().isPlain() && playsWhen.back() == when::always && slices::number (slices::of (slices::flat, 2)) == 2 && slices::of (slices::down, 1) == 0, "nothing is where it should be");
    bool all = true;
    for (const int c : playsWhen)
        all = all && c > 0 && c < when::before;
    check (all, "every way to play is one there is");
    check (Name::letter (Name::of ("BASS LINE"), 7) == 'N' && Name::letter (Name::with (Name::of ("BASS"), 1, 'O'), 1) == 'O' && Name::letter (0, 3) == ' ', "a name is eight letters");
}

void checkSteps()
{
    {
        Rig r;
        r.on (0, 0, 60); r.on (0, 4, 62); r.on (0, 15, 64);
        r.start();
        r.run (8.0 - 0.01);
        check (near (r.times(), { 0.0, 1.0, 3.75, 4.0, 5.0, 7.75 }) && r.notes() == Ints ({ 60, 62, 64, 60, 62, 64 }), "steps play in time, round and round");
        check (near (r.lengthOf (0), 0.125) && r.ons()[0].velocity == 100 && r.ons()[0].channel == 1, "half a step long, at 100, on channel 1");
        r.engine->setRunning (false, true);
        r.run (0.1);
        check (r.nothingRings() && r.isBalanced, "nothing rings on after a stop");
    }
    {
        Rig r;
        for (int i = 0; i < 4; ++i)
            r.on (0, i, 60 + i);
        auto& p = r.pattern (0);
        p.isFree = 1; p.length = 4;
        p.isReversed = 1;
        r.start(); r.run (0.99);
        check (r.notes() == Ints ({ 63, 62, 61, 60 }), "REVERSE goes backwards");
        Rig b;
        for (int i = 0; i < 4; ++i)
            b.on (0, i, 60 + i);
        b.pattern (0).length = 4; b.pattern (0).isFree = 1; b.pattern (0).order = (std::uint8_t) Order::bounce;
        b.start(); b.run (2.24);
        check (b.notes() == Ints ({ 60, 61, 62, 63, 63, 62, 61, 60, 60 }), "BOUNCE goes there and back");
        Rig s;
        for (int i = 0; i < 8; ++i)
            s.on (0, i, 60 + i);
        s.pattern (0).length = 8; s.pattern (0).order = (std::uint8_t) Order::stochastic;
        s.start(); s.run (31.99);
        bool fine = true;
        const auto n = s.notes();
        for (size_t i = 1; i < n.size(); ++i)
            if (i % 8 != 0) // it sets out from the first again each time round
                fine = fine && (((n[i] - n[i - 1]) % 8 + 8) % 8 <= 2 || ((n[i] - n[i - 1]) % 8 + 8) % 8 == 7);
        check (fine && n.size() == 128, "STOCH goes back one, stays, goes on or skips one");
    }
}

void checkPolyrhythm()
{
    // Three steps against sixteen: they begin again with the longest, unless free.
    Rig r;
    r.on (0, 0, 60); r.on (1, 0, 40);
    r.pattern (0).length = 3;
    r.start(); r.run (4.6);
    check (near (r.times (1), { 0.0, 0.75, 1.5, 2.25, 3.0, 3.75, 4.0 }), "a short track begins again with the longest");
    Rig f;
    f.on (0, 0, 60); f.on (1, 0, 40);
    f.pattern (0).length = 3; f.pattern (0).isFree = 1;
    f.start(); f.run (4.6);
    check (near (f.times (1), { 0.0, 0.75, 1.5, 2.25, 3.0, 3.75, 4.5 }), "POLYRHYTHM lets it run on");
    Rig t;
    t.on (0, 0, 60); t.on (0, 1, 61); t.on (0, 2, 62);
    t.pattern (0).length = 3; t.pattern (0).division = 5; // eighth triplets
    t.start(); t.run (1.9);
    check (near (t.times(), { 0.0, 1.0 / 3, 2.0 / 3, 1.0, 4.0 / 3, 5.0 / 3 }), "triplets are three to a beat");
}

void checkGates()
{
    Rig r;
    r.on (0, 0, 60).change ([] (Sound& s) { s.gate = gates::tie; });
    r.on (0, 1, 60);
    r.on (0, 4, 60).change ([] (Sound& s) { s.gate = 100; });
    r.on (0, 5, 60);
    r.start(); r.run (2.0);
    check (r.ons().size() == 3 && near (r.lengthOf (0), 0.375), "a tie rings on through the next step");
    check (near (r.lengthOf (1), 0.25), "a full step ends as the next begins");

    Rig s;
    s.on (0, 0, 48).change ([] (Sound& x) { x.gate = gates::tie + 100; });
    s.on (0, 1, 60);
    s.start(); s.run (0.37);
    check (near (s.volts ((Output) (outMelody + 1)), 1.48, 0.03) && s.volts ((Output) (outMelody + 2)) == 10.0f, "SLIDE is half way there after half a step, and the gate stays up");
    s.run (0.2);
    check (near (s.volts ((Output) (outMelody + 1)), 2.0, 0.01), "and then it is there");

    Rig o;
    o.on (0, 2, 60).change ([] (Sound& x) { x.offset = -40; });
    o.on (0, 4, 60).change ([] (Sound& x) { x.offset = 49; });
    o.start(); o.run (2.0);
    check (near (o.times(), { 0.4, 1.1225 }), "a step may be early or late");
    Rig w;
    w.on (0, 0); w.on (0, 1); w.on (0, 2); w.on (0, 3);
    w.settings.swing = 66.0;
    w.start(); w.run (0.99);
    check (near (w.times(), { 0.0, 0.33, 0.5, 0.83 }), "swing makes every second step late");
}

void checkConditions()
{
    Rig r;
    r.on (0, 0, 60).change ([] (Sound& s) { s.plays = (std::uint8_t) (when::firstRatio + 2); });    // first of three
    r.on (0, 1, 61).change ([] (Sound& s) { s.plays = (std::uint8_t) (when::firstNotRatio + 2); }); // second and third
    r.on (0, 2, 62).change ([] (Sound& s) { s.plays = 0; });
    r.pattern (0).length = 4; r.pattern (0).isFree = 1;
    r.start(); r.run (5.9);
    check (r.notes() == Ints ({ 60, 61, 61, 60, 61, 61 }), "alternations count the times round");
    Rig p;
    p.on (0, 0).change ([] (Sound& s) { s.plays = 25; });
    p.pattern (0).length = 1; p.pattern (0).isFree = 1;
    p.start(); p.run (100.0);
    const auto n = p.ons().size();
    check (n > 70 && n < 130, "25 percent is about a quarter of 400");
    Rig f;
    f.on (0, 0, 60);
    f.pattern (0).fill = 50;
    f.start(); f.run (3.99);
    const auto first = f.notes().size();
    f.run (4.0);
    check (first == 1 + 8 && f.notes().size() == 2 * first, "FILL plays some of the steps that are off, the same each time");
    f.pattern (0).fill = 100;
    f.events.clear(); f.run (4.0);
    check (f.ons().size() == 16, "and at 100 percent all of them");
}

void checkSlicesAndArp()
{
    Rig r;
    r.on (0, 0).change ([] (Sound& s) { s.slice = slices::of (slices::down, 4); s.mod = 254; });
    r.start(); r.run (1.0);
    const auto e = r.ons();
    check (e.size() == 4 && near (r.times(), { 0.0, 0.0625, 0.125, 0.1875 }) && e[0].velocity == 127 && e[1].velocity < 127 && e[3].velocity < e[2].velocity && e[3].velocity > 25, "a step in four slices that get softer");
    Rig a;
    auto& s = a.on (0, 0, 67);
    s.notes = NoteSet::with (NoteSet::with (s.notes, 60, 8), 64, 8);
    a.on (0, 1, 67).notes = s.notes.get();
    a.pattern (0).voicing = (std::uint8_t) Voicing::arp; a.pattern (0).arpRate = 2;
    a.start(); a.run (0.5);
    check (a.notes() == Ints ({ 60, 64, 67, 60 }), "ARP plays the chord's notes from the lowest, two to a step");
    Rig c;
    c.on (0, 0, 67).notes = s.notes.get();
    c.start(); c.run (0.5);
    check (c.ons().size() == 3, "CHORD plays them all");
    c.pattern (0).voicing = (std::uint8_t) Voicing::mono;
    c.events.clear(); c.run (4.0);
    check (c.notes() == Ints ({ 60 }), "MONO only the lowest");
    c.pattern (0).scale = 1; c.pattern (0).root = 1; // C sharp major has no C natural's neighbours but C
    c.on (0, 0, 62);
    c.events.clear(); c.run (4.0);
    check (c.notes().size() == 1 && c.pattern (0).scaleOnRoot().has (c.notes()[0]), "notes are kept to the scale");
}

void checkModulation()
{
    Rig r;
    r.on (0, 0); r.on (0, 1).change ([] (Sound& s) { s.mod = 0; });
    r.pattern (0).steps[2].change ([] (Sound& s) { s.mod = 254; });
    r.start(); r.run (0.1);
    check (near (r.volts ((Output) outMelody), 200.0 / 254 * 5, 0.01), "MOD is on its socket");
    r.run (0.5);
    check (near (r.volts ((Output) outMelody), 5.0, 0.01), "of steps that do not sound too");
    check (r.ons()[1].velocity == 1, "and is how loud they are");
    Rig l;
    l.on (0, 0);
    for (int i = 0; i < 16; ++i)
        l.pattern (0).steps[(size_t) i].change ([i] (Sound& s) { s.mod = (i & 1) * 254; });
    l.pattern (0).modShape = (std::uint8_t) ModShape::linear; l.pattern (0).modGoes = 75; // controller 74
    l.start(); l.run (0.125);
    check (near (l.volts ((Output) outMelody), 2.5, 0.05), "LINEAR moves there in a straight line");
    l.run (0.5);
    check (l.changes.size() > 20 && l.changes[0].number == 74 && l.ons()[0].velocity == 100, "a controller goes along with it");
}

void checkDrums()
{
    Rig r;
    r.on (3, 0); r.on (4, 4); r.on (18, 8);
    r.settings.muted[4] = false;
    r.start(); r.run (0.05);
    check (r.volts ((Output) outTrig) == 10.0f && r.volts ((Output) (outTrig + 1)) == 0.0f, "the first drum's socket goes up");
    r.run (3.0);
    check (r.notes (10) == Ints ({ 36, 38, 54 }), "drums play their own notes on channel 10");
    r.settings.muted[4] = true;
    r.events.clear(); r.run (4.0);
    check (r.notes (10) == Ints ({ 36, 54 }), "a muted one does not");
    r.project.globals.drums[0].gateFalls = 1;
    r.run (0.5);
    check (r.volts ((Output) outTrig) == 10.0f, "an S-trigger rests high");
}

void checkPatternsAndChains()
{
    Rig r;
    r.on (0, 0, 60); r.on (0, 0, 72, 1);
    r.start(); r.run (1.0);
    r.project.actions.push ({ Action::playPattern, 0, 1 });
    r.run (6.9);
    check (near (r.times(), { 0.0, 4.0 }) && r.notes() == Ints ({ 60, 72 }) && r.project.content().chosen[0] == 1, "a pattern takes over at the end of the one before");
    r.project.launch = launchAt::beat;
    r.project.actions.push ({ Action::playPattern, 0, 0 });
    r.events.clear(); r.run (1.0);
    check (near (r.times(), { 8.0 }), "or on the next beat");

    Rig c;
    for (int i = 0; i < 3; ++i)
    {
        c.on (1, 0, 50 + i, i);
        c.pattern (1, i).length = 8; c.pattern (1, i).isFree = 1;
    }
    auto& chain = c.project.content().chains[1];
    chain[0] = 1; chain[1] = 3; chain[2] = 2;
    c.project.content().isChained[1] = 1;
    c.start(); c.run (7.9);
    check (c.notes() == Ints ({ 50, 52, 51, 50 }) && near (c.times(), { 0.0, 2.0, 4.0, 6.0 }), "a chain plays one pattern after another");
    check (c.project.slotOn[1] == 0, "and says which");
    c.project.slotLaunch = launchAt::beat;
    c.project.actions.push ({ Action::playSlot, 1, 2 });
    c.events.clear(); c.run (3.0);
    check (c.notes() == Ints ({ 51, 50 }) && near (c.times(), { 8.0, 10.0 }), "a slot asked for comes, and the chain goes on from there");
    c.project.content().isChained[1] = 0;
    c.run (4.0); c.events.clear(); c.run (4.0);
    check (! c.ons().empty() && c.notes()[0] == 50, "without its chain it plays its own pattern");
    check (c.isBalanced, "and nothing hangs");
}

void checkLoops()
{
    Rig r;
    for (int i = 0; i < 16; ++i)
        r.on (0, i, 60 + i);
    r.start(); r.run (0.9);
    r.project.loops[0].steps = 0b1100; // the third and fourth
    r.events.clear(); r.run (1.0);
    check (r.notes() == Ints ({ 62, 63, 62, 63 }), "a loop of two steps");
    r.project.loops[0].rate = loopRates::usual + 1;
    r.events.clear(); r.run (1.0);
    check (r.notes().size() >= 7 && r.notes().size() <= 9, "twice as fast");
    r.project.loops[0].steps = 0;
    r.events.clear(); r.run (1.0);
    check (r.notes().size() >= 3 && r.notes().back() == 60 + 15, "let go, it is where it would have been");
    Rig f;
    for (int i = 0; i < 16; ++i)
        f.on (0, i, 60 + i);
    f.project.loops[0].goesOnFromThere = 1;
    f.project.loops[0].steps = 0b10001; // SELECT: the first and the fifth
    f.start(); f.run (1.95);
    check (f.notes() == Ints ({ 60, 64, 60, 64, 60, 64, 60, 64 }), "only the steps chosen");
    f.project.loops[0].steps = 0;
    f.events.clear(); f.run (0.75);
    check (f.notes() == Ints ({ 65, 66, 67 }), "FREE goes on from there");
    f.project.actions.push ({ Action::resync, 0 });
    f.events.clear(); f.run (0.5);
    check (f.notes().size() == 2 && f.notes()[0] == 60, "RESYNC goes to the first step");
}

void checkKeys()
{
    Rig r;
    r.project.globals.keysDo = (std::uint8_t) KeysDo::overdub;
    r.start(); r.run (0.97);
    r.project.isRecording = 1;
    r.run (0.0);
    r.engine->beginBlock (r.settings);
    r.engine->keyDown (0, 64, 80);
    r.run (0.6);
    r.engine->keyUp (0, 64);
    const auto& four = r.pattern (0).steps[4];
    check (four.isOn() && four.notes == NoteSet::only (64) && four.getSound().mod == 160 && four.getSound().offset == -12, "a key is written on the step it is nearest to, as early as it was");
    check (r.ons().size() == 1 && four.getSound().gate == gates::tie && r.pattern (0).steps[5].getSound().gate == gates::tie && r.pattern (0).steps[6].getSound().gate == 40, "once, and as long as it was held");
    Rig q;
    q.project.globals.keysDo = (std::uint8_t) KeysDo::overdub;
    q.project.globals.recordTo = 4;
    q.project.isRecording = 1;
    q.start(); q.run (0.6);
    q.engine->keyDown (4, 1, 100);
    q.run (0.05);
    q.engine->keyUp (4, 1);
    check (q.pattern (4).steps[2].isOn() && q.pattern (4).steps[2].getSound().offset == 0, "Rec Quantize puts it on the step");

    Rig t;
    t.on (0, 0, 60);
    t.start(); t.run (1.0);
    t.engine->keyDown (0, 50, 100);
    t.run (4.0);
    check (t.notes() == Ints ({ 60, 62 }), "TRANSPOSE moves the sequence");

    Rig s;
    s.project.stepLine = 0;
    s.engine->beginBlock (s.settings);
    s.engine->keyDown (0, 60, 100); s.engine->keyDown (0, 64, 100);
    check (s.project.stepAt == 0, "a step waits until its chord is let go");
    s.engine->keyUp (0, 60); s.engine->keyUp (0, 64);
    s.engine->keyDown (0, 67, 100); s.engine->keyUp (0, 67);
    check (NoteSet::count (s.pattern (0).steps[0].notes) == 2 && s.pattern (0).steps[1].notes == NoteSet::only (67) && s.project.stepAt == 2, "notes one step after another");
    for (int i = 2; i < 16; ++i) { s.engine->keyDown (0, 60, 100); s.engine->keyUp (0, 60); }
    check (s.project.stepLine == -1 && s.nothingRings() && s.isBalanced, "and it is done after the last");
    Rig m;
    m.engine->midiNote (2, 55, 90);
    m.engine->midiNote (10, 38, 90);
    m.engine->midiNote (7, 38, 90);
    check (m.ons().size() == 2 && m.ons()[0].channel == 2 && m.ons()[1].channel == 10, "MIDI goes to the track of its channel, and a drum by its note");
    m.engine->midiNote (2, 55, 0); m.engine->midiNote (10, 38, 0);
    check (m.nothingRings(), "and ends");
    m.engine->keyDown (0, 61, 90);
    m.pattern (0).scale = 1; m.pattern (0).root = 2; // the same key would now sound another note
    m.engine->keyUp (0, 61);
    check (m.nothingRings() && m.isBalanced, "a held key ends the note it began, whatever the scale is by then");
}

void checkSong()
{
    // The same place in the song, reached by playing or by jumping, plays the same.
    const auto fill = [] (Rig& r)
    {
        for (int line = 0; line < numLines; ++line)
        {
            auto& p = r.pattern (line);
            p.length = (std::uint8_t) (5 + line * 3 % 23);
            p.order = (std::uint8_t) (line % 4);
            p.isFree = (std::uint8_t) (line % 3 == 0);
            p.division = (std::uint8_t) (2 + line % 6);
            for (int i = 0; i < p.length; i += 2)
                r.on (line, i, 40 + i).change ([i] (Sound& s) { s.plays = playsWhen[(size_t) (i * 3 % 35)]; s.offset = i * 7 % 60 - 30; });
        }
        r.settings.source = omega::StepClock::fromSong;
    };
    const auto song = [] (Rig& r, double from, double beats)
    {
        const auto blocks = (long) (beats / 2.0 * rate / 64);
        for (long b = 0; b < blocks; ++b)
        {
            r.engine->setHostTransport (from + (double) (b * 64) / rate * 2.0, 120.0, true);
            r.engine->beginBlock (r.settings);
            r.engine->setRunning (true, true);
            for (int i = 0; i < 64; ++i)
                r.engine->tick();
        }
    };
    Rig a, b;
    fill (a); fill (b);
    song (a, 0.0, 96.0);
    song (b, 64.0, 32.0);
    const auto after = [] (const Rig& r) { std::map<std::pair<int, int>, std::vector<double>> all; for (const auto& e : r.ons()) if (e.beat > 66.0 && e.beat < 95.0) all[{ e.channel, e.note }].push_back (e.beat); return all; };
    const auto x = after (a), y = after (b);
    bool same = x.size() == y.size() && x.size() > 20;
    for (const auto& [key, times] : x)
        same = same && y.contains (key) && near (times, y.at (key));
    check (same && a.isBalanced && b.isBalanced, "a jump into the song plays what playing up to it does");
}

void checkWildLife()
{
    // Anything at any time: every note that begins ends, and nothing is out of range.
    std::srand (4);
    const auto any = [] (int n) { return std::rand() % n; };
    Rig r;
    r.start();
    bool fine = true;
    for (int turn = 0; turn < 3000; ++turn)
    {
        const int line = any (numLines), which = any (3);
        auto& p = r.pattern (line, which);
        switch (any (15))
        {
            case 0: p.length = (std::uint8_t) (1 + any (64)); break;
            case 1: p.order = (std::uint8_t) any (4); p.isReversed = (std::uint8_t) any (2); break;
            case 2: p.division = (std::uint8_t) any (numDivisions); break;
            case 3: p.isFree = (std::uint8_t) any (2); p.fill = (std::uint8_t) any (101); break;
            case 4: r.project.actions.push ({ Action::playPattern, (std::uint8_t) line, (std::uint8_t) which }); break;
            case 5: r.project.loops[(size_t) line].steps = any (3) ? 0 : (std::uint64_t) std::rand() << any (40); r.project.loops[(size_t) line].rate = (std::uint8_t) any (14); r.project.loops[(size_t) line].luck = (std::uint8_t) any (101); break;
            case 6: r.project.content().chains[(size_t) any (4)][(size_t) any (4)] = (std::uint8_t) any (4); break;
            case 7: r.project.content().isChained[(size_t) any (4)] = (std::uint8_t) any (2); break;
            case 8: r.project.actions.push ({ any (2) ? Action::playSlot : Action::resync, (std::uint8_t) any (numLines), (std::uint8_t) any (4) }); break;
            case 9: r.engine->keyDown (line, any (128), 1 + any (127)); break;
            case 10: r.engine->keyUp (line, any (128)); break;
            case 11: r.project.isRecording = (std::uint8_t) any (2); r.project.globals.keysDo = (std::uint8_t) any (3); r.project.stepLine = (std::int8_t) (any (4) ? -1 : line); break;
            case 12: r.engine->setRunning (any (6) != 0, true); break;
            case 13: r.settings.muted[(size_t) line] = any (2) != 0; p.voicing = (std::uint8_t) any (3); p.arpRate = (std::uint8_t) (1 + any (4)); break;
            default: if (any (12) == 0) { auto fresh = std::make_unique<Content> (r.project.content()); any (2) ? r.project.shelf.put (0, std::move (fresh)) : r.project.shelf.launch (0, std::move (fresh)); } break;
        }
        for (int i = 0; i < 3; ++i)
        {
            auto& s = p.steps[(size_t) any (64)];
            s.notes = NoteSet::with (s.notes, any (128), 8);
            const auto word = ((std::uint64_t) std::rand() << 45) ^ ((std::uint64_t) std::rand() << 30) ^ ((std::uint64_t) std::rand() << 15) ^ (std::uint64_t) std::rand();
            s.sound = any (3) ? Sound::from (word).packed() : Sound().packed();
        }
        r.run (0.02 * any (20));
        for (int o = 0; o < numOutputs; ++o)
            fine = fine && std::isfinite (r.volts ((Output) o)) && std::abs (r.volts ((Output) o)) <= 11.0f;
        fine = fine && r.isBalanced;
    }
    r.project.actions.push ({ Action::allOff });
    r.engine->beginBlock (r.settings);
    r.engine->setRunning (false, true);
    r.run (0.1);
    check (fine && r.nothingRings() && r.events.size() > 5000, "3000 random turns leave nothing hanging");
}
} // namespace

int main()
{
    checkWords();
    checkSteps();
    checkPolyrhythm();
    checkGates();
    checkConditions();
    checkSlicesAndArp();
    checkModulation();
    checkDrums();
    checkPatternsAndChains();
    checkLoops();
    checkKeys();
    checkSong();
    checkWildLife();
    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
