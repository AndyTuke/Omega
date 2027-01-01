// The SP-12's circuit, recordings, memory, player, front panel, recorder and sampler, without a window or a host.
#include "Audio/Sp12Engine.h"
#include "Audio/Sp12Recordings.h"
#include "Sequencer/Sp12Patterns.h"

#include <Sequencer/Random.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace omega::sp12;

namespace
{
int failures = 0;
constexpr double rate = 96000.0;

Settings plain()
{
    Settings s;
    s.hostSync = false;
    s.knobs[tempo] = 120.0f;
    return s;
}

struct Rig
{
    std::unique_ptr<Sp12Engine> owner = std::make_unique<Sp12Engine>();
    Sp12Engine& engine = *owner;
    double sampleRate;
    Settings settings;
    explicit Rig (const Settings& s = plain(), bool empty = true, double r = rate) : sampleRate (r), settings (s)
    {
        engine.setRunning (false, true);
        engine.setSettings (s);
        engine.prepare (r);
        if (empty)
        {
            auto m = std::make_unique<Memory>();
            m->playsSong = 0;
            engine.setMemory (*m);
        }
    }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((std::size_t) (seconds * sampleRate));
        for (auto& x : out)
            x = engine.tick();
        return out;
    }
    void set (int knob, float to) { settings.knobs[(std::size_t) knob] = to; engine.setSettings (settings); }
    void slide (int slider, float to) { set (slider, to > 0.5f ? 0.0f : 1.0f); set (slider, to); }
    void key (int k, bool together = false) { engine.pressKey ((Key) k, together); play (0.002); engine.releaseKey ((Key) k); }
    void keys (std::initializer_list<int> all) { for (const int k : all) key (k); }
    void pad (int i, bool together = false) { key (keyPlay + i, together); }
    std::string shows() const { const auto d = engine.display(); return { d.text.begin(), d.text.end() }; }
    bool says (const std::string& words) const
    {
        if (shows().find (words) != std::string::npos)
            return true;
        auto now = shows();
        for (auto& c : now) if (c > 0 && c < ' ') c = '#';
        std::printf ("  shows [%s|%s], not \"%s\"\n", now.substr (0, 16).c_str(), now.substr (16).c_str(), words.c_str());
        return false;
    }
    bool lit (int lamp) const { return (engine.lamps() >> lamp & 1u) != 0; }
    const Memory& memory() const { return engine.memory(); }
};

double loudness (const std::vector<float>& x)
{
    double sum = 0.0;
    for (const float v : x)
        sum += (double) v * v;
    return std::sqrt (sum / std::max<std::size_t> (1, x.size()));
}
float top (const std::vector<float>& x)
{
    float most = 0.0f;
    for (const float v : x)
        most = std::max (most, std::fabs (v));
    return most;
}
bool isFinite (const std::vector<float>& x) { for (const float v : x) if (! std::isfinite (v)) return false; return true; }

// ---- The circuit

double levelAt (int channel, double hz)
{
    // A tone stored at the machine's rate, played through a channel, measured at its own frequency.
    std::vector<std::int16_t> tone (20000);
    for (std::size_t i = 0; i < tone.size(); ++i)
        tone[i] = (std::int16_t) (16000.0 * std::sin (6.283185307179586 * hz * (double) i / circuit::machineRate));
    auto c = std::make_unique<Sp12Channel>();
    c->prepare (rate, channel);
    Blow b;
    b.recording = tone;
    b.end = (int) tone.size();
    c->strike (b);
    double re = 0.0, im = 0.0;
    const int from = 20000, count = 40000;
    for (int i = 0; i < from + count; ++i)
    {
        const double v = c->next();
        if (i < from)
            continue;
        re += v * std::cos (6.283185307179586 * hz * i / rate);
        im += v * std::sin (6.283185307179586 * hz * i / rate);
    }
    return 20.0 * std::log10 (std::max (1.0e-9, 2.0 * std::sqrt (re * re + im * im) / count / (16000.0 / 32768.0)));
}

void testFilters()
{
    for (int c = 2; c < 8; ++c)
        CHECK (std::fabs (levelAt (c, 300.0)) < 1.0);
    const double third = levelAt (2, 9000.0), fifth = levelAt (4, 9000.0), last = levelAt (7, 9000.0);
    CHECK (third < fifth - 2.0); // each pair lets more through than the one before
    CHECK (fifth < last);
    CHECK (levelAt (0, 6000.0) < levelAt (2, 6000.0) - 15.0); // shut again after the blow

    // The input's filter: level to 12 kHz, and far down where the converter would fold.
    const auto inputLevel = [] (double hz)
    {
        InputFilter f;
        f.prepare (rate);
        double re = 0.0, im = 0.0;
        for (int i = 0; i < 40000; ++i)
        {
            const double v = f.process ((float) std::sin (6.283185307179586 * hz * i / rate));
            if (i >= 8000)
            {
                re += v * std::cos (6.283185307179586 * hz * i / rate);
                im += v * std::sin (6.283185307179586 * hz * i / rate);
            }
        }
        return 20.0 * std::log10 (2.0 * std::sqrt (re * re + im * im) / 32000.0);
    };
    for (const double hz : { 100.0, 1000.0, 5000.0, 9000.0, 11000.0 })
        CHECK (std::fabs (inputLevel (hz)) < 1.5);
    CHECK (inputLevel (16000.0) < -35.0);
}

void testSounds()
{
    Rig r;
    for (int s = 0; s < user1; ++s)
    {
        r.engine.noteOn (36, 0.0f);
        const auto x = recording (s);
        CHECK (x.size() > 2000 && x.size() < 60000);
        r.engine.allNotesOff();
        r.play (0.05);
    }
    // Every note plays a sound, and no two the same.
    std::uint32_t seen = 0;
    for (int n = 36; n < 68; ++n)
        seen |= 1u << Sp12Engine::soundOfNote (n);
    CHECK (seen == 0xffffffffu);
    CHECK (Sp12Engine::soundOfNote (35) == -1 && Sp12Engine::soundOfNote (68) == -1);
    for (int n = 36; n < 60; ++n)
    {
        r.engine.noteOn (n, 1.0f);
        const auto x = r.play (0.3);
        CHECK (isFinite (x) && loudness (x) > 0.005 && top (x) < 1.5f);
    }
    r.play (2.0);
    CHECK (loudness (r.play (0.1)) < 1.0e-4); // and all die away

    // Tuned down it lasts longer, and a decay set short ends it sooner.
    const auto lasts = [&] (int slider) { r.slide (0, (float) slider / 15.0f); r.pad (0); int n = 0; while (r.engine.isSounding (0) && n < 300) { r.play (0.01); ++n; } return n; };
    r.key (keyEnter);
    r.key (keyPerform);
    CHECK (r.lit (Sp12Engine::tuneLamp));
    const int low = lasts (0), high = lasts (15);
    CHECK (low > high);
}

void testRetriggers()
{
    Rig r;
    for (const int s : { (int) bass2, (int) tom4, (int) crash, (int) hihat3 })
    {
        const int note = [s] { int n = 36; while (Sp12Engine::soundOfNote (n) != s) ++n; return n; }();
        r.play (2.5);
        r.engine.noteOn (note, 1.0f);
        const auto once = r.play (0.05);
        const float alone = top (once);
        r.engine.noteOn (note, 1.0f);
        const auto again = r.play (0.05);
        float jump = 0.0f, usual = 0.0f;
        for (std::size_t i = 1; i < 200; ++i) // the join is no steeper than a blow of its own
        {
            jump = std::max (jump, std::fabs (again[i] - again[i - 1]));
            usual = std::max (usual, std::fabs (once[i] - once[i - 1]));
        }
        CHECK (jump < 2.0f * usual + 0.02f);
        CHECK (top (again) < 2.0f * alone + 0.05f);
    }
}

// ---- Segments

void testRecording()
{
    Rig r;
    CHECK (r.says ("Seg 00"));
    CHECK (r.says ("120.0"));
    CHECK (r.says ("Empty"));
    r.key (keyRun); // nothing there: it beeps and stops
    r.play (0.1);
    CHECK (! r.engine.isPlaying());

    r.key (keyRun, true); // with RECORD
    CHECK (r.engine.isPlaying() && r.engine.isRecording());
    r.pad (0);
    r.play (0.49); // a beat at 120
    r.pad (2);
    r.play (1.02);
    r.key (keyRun);
    CHECK (! r.engine.isPlaying() && ! r.engine.isRecording());
    CHECK (r.memory().current().count == 2);
    CHECK (r.memory().hits[0].tick == 0 && r.memory().hits[0].sound == bass1);
    CHECK (r.memory().hits[1].tick == 96 && r.memory().hits[1].sound == snare1);
    CHECK (r.says ("02 bars"));

    // Playing it back: two blows in two bars, then again.
    r.key (keyRun);
    CHECK (r.lit (Sp12Engine::runLamp) || r.engine.isPlaying());
    r.play (0.02);
    CHECK (r.engine.isSounding (0));
    r.play (4.0);
    CHECK (r.engine.isPlaying());
    r.key (keyRun);

    // A roll at the rate of auto correct while it records.
    r.keys ({ 0, 1 });
    CHECK (r.says ("Seg 01"));
    r.key (keyRecord);
    r.key (keyRun);
    r.engine.pressKey (keyPlay, true);
    r.play (1.0);
    r.engine.releaseKey (keyPlay);
    r.play (0.2);
    CHECK (r.memory().current().count >= 7 && r.memory().current().count <= 9); // sixteenths for two beats

    // ERASE takes them out while it goes round.
    r.key (keyErase);
    r.engine.pressKey (keyPlay, false);
    r.play (4.1);
    r.engine.releaseKey (keyPlay);
    CHECK (r.memory().current().count == 0);
    r.key (keyRun);
}

void testSegmentKeys()
{
    Rig r;
    r.key (keyCorrect);
    CHECK (r.says ("1/16"));
    r.keys ({ keyLess, keyLess });
    CHECK (r.says ("1/8"));
    r.key (keyEnter);
    CHECK (r.memory().correction == 2);
    r.keys ({ keyMetronome, keyMore, keyMore, keyEnter });
    CHECK (r.memory().metronome == 3);
    r.keys ({ keySwing, keyMore, keyMore });
    CHECK (r.says ("58%"));
    r.key (keyEnter);

    r.keys ({ keySignature, 0, 7, keyEnter, keyMore });
    CHECK (r.says ("07/8"));
    r.key (keyEnter);
    r.keys ({ keyLength, 0, 3, keyEnter, 0, 2, keyEnter });
    CHECK (r.memory().current().ticks == (3u * 7 + 2) * 48);
    CHECK (r.says ("Seg 00"));

    // A half typed number goes back with ENTER.
    r.keys ({ 5, keyEnter });
    CHECK (r.memory().segment == 0 && r.says ("Seg 00"));

    // Step by step.
    r.keys ({ 0, 2, keyStep });
    CHECK (r.says ("01.01"));
    r.pad (0);
    CHECK (r.says ("Bs1"));
    r.key (keyMore);
    r.pad (1);
    r.pad (2);
    CHECK (r.says ("Bs2 Sn1"));
    CHECK (r.memory().current().count == 3 && r.memory().hits[1].tick == 48);
    r.key (keyErase);
    r.pad (1);
    CHECK (r.memory().current().count == 2);
    r.key (keyErase);
    r.key (keyLess);
    CHECK (r.says ("Bs1"));
    r.key (keyLess); // round to the end
    CHECK (r.says ("02.04"));
    r.key (keyStep);
    r.key (keySignature);
    CHECK (r.says ("recorded")); // it has its length for good
    r.key (keyEnter);

    // Copy, append, erase.
    r.keys ({ keyCopy, keyEnter, 0, 9, keyEnter });
    CHECK (r.memory().segments[9].count == 2);
    r.keys ({ keyCopy, 0, 9, keyEnter, 0, 9, keyEnter, 0, 3, keyEnter });
    CHECK (r.memory().segments[9].count == 6 && r.memory().segments[9].bars == 6);
    r.keys ({ keyCopy, 0, 9, keyEnter, 0, 2, keyEnter });
    CHECK (r.says ("Overwrite"));
    r.key (keyNo);
    CHECK (r.memory().segments[2].count == 2);
    r.keys ({ keyCopy, 4, 4, keyEnter });
    CHECK (r.says ("Segment Empty"));
    r.key (keyEnter);
    r.key (keyErase);
    r.pad (0);
    CHECK (r.says ("Erase Bass 1"));
    r.key (keyYes);
    CHECK (r.memory().segments[2].count == 1);
    r.keys ({ keyErase, 0, 9, keyYes });
    CHECK (r.memory().segments[9].count == 0 && r.memory().segments[9].recorded == 0);

    // Counted out in time: a bar and a beat at 120.
    r.keys ({ 0, 3, keyLength });
    r.key (keyRun);
    r.play (2.5);
    r.key (keyRun);
    CHECK (r.memory().segments[3].ticks == 5u * 96 && r.memory().segments[3].bars == 1 && r.memory().segments[3].extraBeats == 1);
    r.key (keyEnter);
    r.key (keyEnter);

    // Tempo: typed, stepped, slid and tapped.
    r.keys ({ keyTempo, 0, 9, 8, 5 });
    CHECK (r.engine.tempoNow() == 985);
    r.key (keyMore);
    CHECK (r.engine.tempoNow() == 995);
    r.slide (0, 1.0f);
    CHECK (r.engine.tempoNow() == 2400);
    r.key (keyTap);
    r.play (0.498);
    r.key (keyTap);
    CHECK (std::abs (r.engine.tempoNow() - 1200) < 5);
    r.key (keyEnter);
}

// ---- Songs

void testSongs()
{
    Rig r;
    // Three segments of one bar with a sound each.
    for (const int s : { 1, 2, 3 })
    {
        r.keys ({ 0, s, keyLength, 0, 1, keyEnter, keyEnter });
        r.key (keyStep);
        r.pad (s);
        r.key (keyStep);
    }
    r.key (keyMode);
    CHECK (r.lit (Sp12Engine::songLamp) && r.says ("Song 00"));
    r.key (keyRecord);
    CHECK (r.lit (Sp12Engine::recordLamp));
    r.keys ({ 0, 1, keyEnter });             // 1: segment 01
    r.keys ({ keyRepeat, keyEnter });        // 2
    r.keys ({ 0, 2, keyMore });              // 3
    r.key (keyRepeat);                       // 4: three times
    r.keys ({ 0, 3, keyEnter });
    r.keys ({ keyTempoChange, 1, 2, 0, keyEnter, 0, 4, keyEnter }); // 5: +20 in four beats
    r.keys ({ 0, 3, keyEnter });             // 6
    r.keys ({ keyEnd, keyEnd });             // 7
    const auto& s = r.memory().songs[0];
    CHECK (s.count == 7);
    CHECK (s.steps[1].kind == Step::repeat && s.steps[3].kind == Step::endRepeat && s.steps[3].number == 3);
    CHECK (s.steps[4].kind == Step::tempo && s.steps[4].number == 20 && s.steps[4].beats == 4);
    CHECK (s.steps[6].kind == Step::end);
    r.key (keyLess);
    CHECK (r.says ("Step 06: Seg 03"));
    r.key (keyInsert);
    CHECK (s.count == 8 && s.steps[5].kind == Step::blank);
    r.key (keyDelete);
    CHECK (s.count == 7);
    r.key (keyRecord);

    // 1 2 2 2 3, a bar of two seconds each, then it stops. The last goes faster.
    std::vector<int> order;
    r.key (keyRun);
    for (int i = 0; i < 1200 && r.engine.isPlaying(); ++i)
    {
        r.play (0.01);
        if (const int now = r.engine.song().segment(); now >= 0 && (order.empty() || r.engine.song().isAtStart()))
            if (order.empty() || order.back() != now)
                order.push_back (now);
    }
    CHECK ((order == std::vector<int> { 1, 2, 3 }));
    CHECK (! r.engine.isPlaying());

    // The player alone: how often, sub-songs, links and endless ones.
    auto m = std::make_unique<Memory> (r.memory());
    const auto through = [&m]
    {
        Sp12Player p;
        p.start (*m, false);
        std::vector<int> all;
        for (int i = 0; i < 384 * 40 && p.advance (*m); ++i)
            if (p.isAtStart())
                all.push_back (p.segment());
        return all;
    };
    CHECK ((through() == std::vector<int> { 1, 2, 2, 2, 3 }));
    m->songs[0] = {};
    m->songs[0].steps[0] = { Step::subSong, 1 };
    m->songs[0].steps[1] = { Step::segment, 3 };
    m->songs[0].count = 2;
    m->songs[1].steps[0] = { Step::segment, 1 };
    m->songs[1].steps[1] = { Step::segment, 2 };
    m->songs[1].count = 2;
    CHECK ((through() == std::vector<int> { 1, 2, 3 }));
    m->songs[0].steps[1] = { Step::link, 1 };
    CHECK ((through() == std::vector<int> { 1, 2, 1, 2 }));
    m->songs[0].steps[1] = { Step::loop };
    CHECK (through().size() == 40);
    m->songs[0].steps[0] = { Step::loop };
    CHECK (through().empty()); // nothing but loops: it ends and does not hang
    m->songs[0].steps[0] = { Step::segment, 1 };
    m->songs[0].steps[1] = { Step::segment, 2 };
    m->songs[0].first = 1;
    CHECK ((through() == std::vector<int> { 2 }));

    // Placed in the middle it is where it would have come to.
    m->songs[0].first = 0;
    Sp12Player a, b;
    a.start (*m, false);
    for (int i = 0; i <= 500; ++i)
        a.advance (*m);
    b.placeAt (*m, 500, false);
    b.advance (*m);
    CHECK (a.segment() == b.segment() && a.tick() == b.tick());
}

// ---- The modules

void testSetUp()
{
    Rig r;
    r.key (keySetUp);
    CHECK (r.says ("Set-up Function?") && r.lit (Sp12Engine::setUpLamp));
    r.keys ({ 1, 1 });
    r.pad (7); // the cowbell at eight pitches
    CHECK (r.lit (Sp12Engine::multiLamp));
    CHECK (r.engine.currentKit().multis[0].sound == cowbell && r.engine.currentKit().multis[0].tunes[0] > r.engine.currentKit().multis[0].tunes[7]);
    r.slide (7, 0.0f);
    CHECK (r.engine.currentKit().multis[0].tunes[7] == 0);
    r.keys ({ keyEnter, 1, 3, keyYes });
    CHECK (! r.lit (Sp12Engine::multiLamp));
    r.keys ({ 1, 4, keyYes });
    CHECK (r.engine.currentKit().dynamicKeys == 1);
    r.keys ({ 1, 7 });
    r.pad (0);
    r.key (8);
    CHECK (r.engine.currentKit().now[bass1].output() == 7 && r.says ("Ch 8"));
    r.keys ({ keyEnter, 1, 8 });
    r.pad (0);
    r.key (1);
    CHECK (r.engine.currentKit().now[bass1].usesDecay());
    r.key (keyEnter);

    // A mix kept, the sliders moved, and the mix called up again.
    r.keys ({ 1, 5, 3, keyEnter });
    r.keys ({ keySetUp });
    r.key (keyPerform); // back to MIX
    r.slide (0, 0.0f);
    CHECK (r.engine.currentKit().now[bass1].level == 0);
    r.keys ({ keyEnter, keySetUp, 1, 6, 3, keyEnter });
    CHECK (r.engine.currentKit().now[bass1].level == 24);

    r.keys ({ 2, 3 });
    CHECK (r.says ("Catalog"));
    r.slide (0, 1.0f);
    CHECK (r.says ("20 Dk/Tune Range"));
    r.keys ({ 1, 3 });
    CHECK (r.says ("100%") && r.says ("5.00s"));
    r.keys ({ keyEnter, 1, 7 });
    r.pad (7);
    r.pad (6);
    CHECK (r.says ("Confirm? Y/N"));
    r.key (keyYes);
    Order o;
    CHECK (r.engine.takeOrder (o) && o.kind == Order::copy && o.sound == cowbell && o.to == rim);
    r.key (keySetUp);
    CHECK (! r.lit (Sp12Engine::setUpLamp) && r.says ("Seg 00"));

    // A swap changes the notes.
    r.key (keyStep);
    r.pad (2);
    r.key (keyStep);
    r.keys ({ keySetUp, 2, 3, 1, 8 });
    r.pad (2);
    r.pad (4);
    r.key (keyYes);
    CHECK (r.memory().hits[0].sound == elSnare1);
    r.keys ({ 1, 6, keyYes });
    CHECK (r.memory().numHits() == 0);
    r.key (keySetUp);

    r.keys ({ keySync, 3, keyEnter });
    CHECK (r.engine.takeOrder (o) && o.kind == Order::followSong);
    r.key (keySync);
    r.keys ({ keyDisk, 2, 6 });
    r.pad (1);
    CHECK (r.engine.takeOrder (o) && o.kind == Order::openFile && o.sound == bass2);
    r.key (keyDisk);
    CHECK (r.says ("Seg 00"));
}

void testSampling()
{
    Rig r;
    const auto feed = [&] (double seconds, float level)
    {
        for (int i = 0; i < (int) (seconds * rate); ++i)
        {
            r.engine.takeInput (level * (float) std::sin (6.283185307 * 440.0 * i / rate));
            r.engine.tick();
        }
    };
    r.key (keySample);
    CHECK (r.says ("User 1") && r.says ("+00dB"));
    r.keys ({ 5 });
    r.slide (0, 0.0f);
    CHECK (r.says ("0.1s"));
    r.keys ({ keyEnter, 7 });
    CHECK (r.says ("Sample Armed"));
    feed (0.1, 0.0f);
    CHECK (r.says ("Sample Armed"));
    feed (0.05, 0.5f);
    CHECK (r.says ("Sampling"));
    feed (0.1, 0.5f);
    CHECK (r.engine.sampler().stateNow() == Sp12Sampler::State::done && r.says ("Sample is good"));
    CHECK (r.engine.sampledInto() == user1);
    static std::vector<std::int16_t> mine;
    mine = r.engine.sampler().recording();
    r.engine.sampler().fetched();
    CHECK (std::abs ((int) mine.size() - 2604) < 10);
    int most = 0;
    bool twelve = true;
    for (const auto v : mine)
    {
        most = std::max (most, std::abs ((int) v));
        twelve = twelve && (v & 15) == 0;
    }
    CHECK (twelve && most > 13000 && most < 18500);

    // Into its place, played, cut and looped.
    r.engine.setSound (user1, mine, true);
    r.key (keySample);
    for (int i = 0; i < 3; ++i)
        r.key (keySelect);
    r.pad (0);
    CHECK (loudness (r.play (0.05)) > 0.01);
    r.keys ({ keySetUp, 1, 9, keyEnter });
    CHECK (r.says ("S=00000 User 1") && r.says ("L=NONE"));
    r.slide (0, 0.25f);
    r.slide (4, 0.5f);
    const auto& c = r.engine.currentKit().cuts[user1];
    CHECK (c.start > 500 && c.start < 760 && c.loop > 1000);
    r.pad (0);
    r.play (1.0);
    CHECK (r.engine.isSounding (6)); // it goes round for ever
    r.keys ({ keyEnter });
    CHECK (r.says ("Permanent"));
    r.key (keyYes);
    Order o;
    CHECK (r.engine.takeOrder (o) && o.kind == Order::trim && o.start == c.start && o.end == (std::uint32_t) mine.size());
    static std::vector<std::int16_t> kept;
    kept.assign (mine.begin() + o.start, mine.begin() + o.end);
    r.engine.setSound (user1, kept, true);
    CHECK (c.start == 0 && c.end == kept.size() && c.loop > 0);
    r.keys ({ 2, 0, 1, keyYes });
    CHECK (r.engine.takeOrder (o) && o.kind == Order::remove && o.sound == user1);

    // In the rack there is nothing to listen to, and it says so.
    r.key (keySetUp);
    r.engine.setHasInput (false);
    r.keys ({ keySample, 7 });
    CHECK (r.says ("No audio input"));
}

// Another segment chosen while it records: that one is recorded into, and plays afterwards.
void testRecordingOnward()
{
    Rig r;
    r.key (keyRun, true);
    r.pad (0);
    r.play (0.5);
    r.keys ({ 1, 7 });
    CHECK (r.says (">17"));
    r.play (4.0);
    CHECK (r.says ("Seg 17"));
    r.pad (2);
    r.play (0.1);
    r.key (keyRun);
    CHECK (r.memory().segment == 17 && r.memory().current().count == 1);
    r.key (keyRun);
    r.play (1.0);
    CHECK (r.engine.isPlaying());
}

// ---- With a host, damaged memories, and any key at any time

void testMidiClock()
{
    Rig r (plain(), false);
    r.key (keyMode); // segment 00, two bars
    r.keys ({ keySync, 2, keyEnter, keySync });
    r.engine.setSettings (r.settings); // as the plugin does in every block
    r.engine.setRunning (true, true);
    r.engine.midiStart();
    // So many pulses, and the pulse it is at: 24 to a beat, each four ticks.
    const auto pulses = [&] (int n)
    {
        for (int i = 0; i < n; ++i)
        {
            r.engine.midiClockPulse();
            r.play (0.01);
        }
        return (int) r.engine.song().tick() / 4;
    };
    const int all = (int) r.memory().segments[0].ticks / 4;
    CHECK (pulses (25) == 24);
    CHECK (pulses (all - 24) == 0); // and round again
    CHECK (pulses (30) == 30);
    r.engine.midiStop();
    CHECK (pulses (10) == 30);
    r.engine.midiContinue();
    CHECK (pulses (1) == 31);
    r.engine.midiStop();
    r.engine.midiStart();
    CHECK (pulses (1) == 0);
}

void testHost()
{
    auto s = plain();
    s.hostSync = true;
    Rig r (s, false);
    r.engine.setHostTransport (0.0, 100.0, false);
    r.engine.setRunning (false, false);
    r.play (0.05);
    double ppq = 9.0 * 4.0; // the tenth bar
    r.engine.setRunning (true, true);
    for (int i = 0; i < 400; ++i)
    {
        r.engine.setHostTransport (ppq, 100.0, true);
        r.play (0.005);
        ppq += 0.005 * 100.0 / 60.0;
    }
    CHECK (r.engine.isPlaying() && r.engine.tempoNow() == 1000);
    // Bars 1 to 3 and their answer, then the two-bar pair three times: bar 10 is the end of the third of those.
    CHECK (r.engine.song().segment() == 2);
    const double inSegment = std::fmod (ppq - 16.0, 8.0) * 96.0;
    CHECK (std::fabs ((double) r.engine.song().tick() - inSegment) < 4.0);
}

void testDamage()
{
    omega::Random random (7);
    for (int round = 0; round < 60; ++round)
    {
        auto m = std::make_unique<Memory> (startingMemory());
        auto* bytes = reinterpret_cast<unsigned char*> (m.get());
        for (int i = 0; i < 400; ++i)
            bytes[4 + (std::size_t) (random.nextUnit() * (float) (sizeof (Memory) - 5))] = (unsigned char) (random.nextUnit() * 255.0f);
        Kit k;
        auto* kit = reinterpret_cast<unsigned char*> (&k);
        for (int i = 0; i < 200; ++i)
            kit[4 + (std::size_t) (random.nextUnit() * (float) (sizeof (Kit) - 5))] = (unsigned char) (random.nextUnit() * 255.0f);
        if (! m->repair() || ! k.repair())
            continue;
        Rig r;
        r.engine.setMemory (*m);
        r.engine.setKit (k);
        r.key (keyRun);
        CHECK (isFinite (r.play (0.2)));
        r.engine.display();
    }
}

void testAnyKeys()
{
    omega::Random random (11);
    for (int round = 0; round < 12; ++round)
    {
        Rig r (plain(), round % 2 == 0);
        for (int i = 0; i < 1500; ++i)
        {
            const int k = std::min ((int) (random.nextUnit() * (float) numKeys), numKeys - 1);
            if (random.nextUnit() < 0.15f)
                r.slide (std::min (7, (int) (random.nextUnit() * 8.0f)), random.nextUnit());
            r.engine.pressKey ((Key) k, random.nextUnit() < 0.1f, random.nextUnit());
            if (random.nextUnit() < 0.9f)
                r.engine.releaseKey ((Key) k);
            r.engine.takeInput (random.nextUnit());
            r.play (0.0007);
            const auto d = r.engine.display();
            if (d.cursor > 31 || std::any_of (d.text.begin(), d.text.end(), [] (char c) { return c <= 0 || c > 126; }))
                CHECK (false);
            Order o;
            while (r.engine.takeOrder (o)) {}
            if (r.engine.sampler().stateNow() == Sp12Sampler::State::done)
                r.engine.sampler().fetched();
        }
        auto m = std::make_unique<Memory> (r.memory());
        const auto before = std::make_unique<Memory> (*m);
        CHECK (m->repair());
        CHECK (std::memcmp (m.get(), before.get(), sizeof (Memory)) == 0); // the keys never leave anything that needs mending
    }
}
} // namespace

int main()
{
    testFilters();
    testSounds();
    testRetriggers();
    testRecording();
    testRecordingOnward();
    testSegmentKeys();
    testSongs();
    testSetUp();
    testSampling();
    testHost();
    testMidiClock();
    testDamage();
    testAnyKeys();
    std::printf (failures == 0 ? "All passed.\n" : "%d failed.\n", failures);
    return failures == 0 ? 0 : 1;
}
