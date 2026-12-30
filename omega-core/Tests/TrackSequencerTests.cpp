#include "TestSupport.h"

#include <Sequencer/BeatMaker.h>
#include <Sequencer/TrackPlayer.h>

#include <bit>
#include <memory>
#include <vector>

// Tracks that go round by themselves: when each step sounds, under a tempo of its own, a host and a clock jack.
using namespace omega;

namespace
{
int failures = 0;
constexpr double rate = 48000.0;
constexpr int clockLength = 6000; // samples, at 120 bpm
using Player = TrackPlayer<3, 4>;
using Tracks = Player::Sequencer;

struct Hit { int track; long at; };

std::unique_ptr<Player> made (bool hostSync = false)
{
    auto p = std::make_unique<Player>();
    p->prepare (rate);
    p->setSettings ({ .run = true, .hostSync = hostSync });
    return p;
}
std::vector<Hit> run (Player& p, long samples, long from = 0)
{
    std::vector<Hit> hits;
    for (long i = 0; i < samples; ++i)
        if (const auto struck = p.next (120.0, false, 0.0f); struck != 0)
            for (int t = 0; t < 3; ++t)
                if ((struck >> t & 1u) != 0)
                    hits.push_back ({ t, from + i });
    return hits;
}
std::vector<long> of (const std::vector<Hit>& hits, int track)
{
    std::vector<long> out;
    for (const auto& h : hits)
        if (h.track == track)
            out.push_back (h.at);
    return out;
}
bool near (long a, long b, long by = 3) { return std::abs (a - b) <= by; }
void put (Player& p, int track, int step, TrackStep s = {}) { s.on = true; p.sequences().setStep (Tracks::working, track, step, s); }

void testStepsPack()
{
    CHECK (TrackStep().packed() == 0);
    bool same = true;
    for (int rolls = 1; rolls <= 8; ++rolls)
        for (int chance = 0; chance < TrackChance::count; ++chance)
            for (const float shift : { -0.5f, -0.25f, 0.0f, 0.1f, 0.5f })
            {
                const auto s = TrackStep::unpacked (TrackStep { true, shift, rolls, chance }.packed());
                same = same && s.on && s.rolls == rolls && s.chance == chance && std::fabs (s.shift - shift) < 0.005f;
            }
    CHECK (same);
    CHECK (TrackChance::of (10).skipPercent == 50 && TrackChance::of (20).skipPercent == 100);
    CHECK (TrackChance::of (21).which == 0 && TrackChance::of (21).outOf == 2);
    CHECK (TrackChance::of (55).which == 7 && TrackChance::of (55).outOf == 8);
    bool back = true;
    for (int c = 21; c < TrackChance::count; ++c)
        back = back && TrackChance::codeFor (TrackChance::of (c).which, TrackChance::of (c).outOf) == c;
    CHECK (back);
}

void testTracksKeepTheirOwnTime()
{
    auto p = made();
    auto& s = p->sequences();
    for (int t = 0; t < 3; ++t)
        put (*p, t, 0);
    s.setSetting (Tracks::working, 0, trackLength, 4);
    s.setSetting (Tracks::working, 1, trackLength, 3);
    s.setSetting (Tracks::working, 2, trackLength, 4);
    s.setSetting (Tracks::working, 2, trackDivision, 2);
    const auto hits = run (*p, 24 * clockLength);
    const auto a = of (hits, 0), b = of (hits, 1), c = of (hits, 2);
    CHECK (a.size() == 6 && b.size() == 8 && c.size() == 3);
    CHECK (a.size() == 6 && a[0] == 0 && near (a[1], 4 * clockLength) && near (a[5], 20 * clockLength));
    CHECK (b.size() == 8 && near (b[7], 21 * clockLength));
    CHECK (c.size() == 3 && near (c[2], 16 * clockLength));
    CHECK (s.clocksRound (Tracks::working) == 8);
}

void testShiftSwingAndRolls()
{
    auto p = made();
    auto& s = p->sequences();
    s.setSetting (Tracks::working, 0, trackLength, 4);
    put (*p, 0, 1, { true, -0.25f });
    put (*p, 0, 2, { true, 0.5f });
    put (*p, 1, 0, { true, 0.0f, 4 });
    s.setSetting (Tracks::working, 1, trackLength, 4);
    put (*p, 2, 1);
    s.setSetting (Tracks::working, 2, trackLength, 4);
    s.setSetting (Tracks::working, 2, trackSwing, 16);
    auto hits = run (*p, 4 * clockLength);
    const auto a = of (hits, 0), b = of (hits, 1), c = of (hits, 2);
    CHECK (a.size() == 2 && near (a[0], (long) (0.75 * clockLength), 40) && near (a[1], (long) (2.5 * clockLength), 40));
    CHECK (b.size() == 4 && b[0] == 0 && near (b[1], clockLength / 4) && near (b[3], 3 * clockLength / 4));
    CHECK (c.size() == 1 && near (c[0], (long) (1.5 * clockLength)));

    s.setSetting (Tracks::working, 0, trackQuantize, 16); // all the way: no shift left
    const auto straight = of (run (*p, 4 * clockLength), 0);
    CHECK (straight.size() == 2 && near (straight[0], clockLength) && near (straight[1], 2 * clockLength));

    // The first step shifted to before the beat: at once when starting, early from then on.
    auto q = made();
    put (*q, 0, 0, { true, -0.5f });
    q->sequences().setSetting (Tracks::working, 0, trackLength, 4);
    const auto early = of (run (*q, 9 * clockLength), 0);
    CHECK (early.size() == 3 && early[0] == 0 && near (early[1], (long) (3.5 * clockLength), 40) && near (early[2], (long) (7.5 * clockLength), 40));

    // Late by a whole swing on a slow track: the clocks in between do not lose it.
    auto slow = made();
    put (*slow, 0, 1);
    slow->sequences().setSetting (Tracks::working, 0, trackLength, 2);
    slow->sequences().setSetting (Tracks::working, 0, trackDivision, 8);
    slow->sequences().setSetting (Tracks::working, 0, trackSwing, 16);
    const auto late = of (run (*slow, 16 * clockLength), 0);
    CHECK (late.size() == 1 && near (late[0], 12 * clockLength));
}

void testChance()
{
    auto p = made();
    for (int t = 0; t < 3; ++t)
        p->sequences().setSetting (Tracks::working, t, trackLength, 1);
    put (*p, 0, 0, { true, 0.0f, 1, 10 });
    put (*p, 1, 0, { true, 0.0f, 1, TrackChance::codeFor (1, 3) });
    put (*p, 2, 0, { true, 0.0f, 1, 20 });
    const auto hits = run (*p, 600L * clockLength);
    const auto often = of (hits, 0).size();
    CHECK (often > 240 && often < 360);
    const auto thirds = of (hits, 1);
    CHECK (thirds.size() == 200 && near (thirds[0], clockLength) && near (thirds[1], 4 * clockLength));
    CHECK (of (hits, 2).empty());

    auto again = made();
    again->sequences().copyTrack (Tracks::working, 0, Tracks::working, 0);
    for (int t = 0; t < 3; ++t)
        p->sequences().copyTrack (Tracks::working, t, Tracks::working, t);
    again->sequences().set (Tracks::working, p->sequences().get (Tracks::working));
    const auto same = run (*again, 600L * clockLength);
    CHECK (same.size() == hits.size()); // the same luck each time a song is written out
}

void testLoadingWaitsForTheEnd()
{
    auto p = made();
    auto& s = p->sequences();
    put (*p, 0, 0);
    s.setSetting (Tracks::working, 0, trackLength, 4);
    s.setSetting (Tracks::working, 1, trackLength, 8);
    s.setSetting (Tracks::working, 2, trackLength, 4);
    s.setStep (2, 1, 0, { true });
    for (int t = 0; t < 3; ++t)
        s.setSetting (2, t, trackLength, 4);
    run (*p, 2 * clockLength);
    p->load (2);
    const auto hits = run (*p, 10 * clockLength, 2 * clockLength);
    const auto a = of (hits, 0), b = of (hits, 1);
    CHECK (a.size() == 1 && near (a[0], 4 * clockLength));
    CHECK (b.size() == 1 && near (b[0], 8 * clockLength));
    CHECK (s.get (Tracks::working) == s.get (2));

    auto still = made();
    still->sequences().setStep (1, 0, 3, { true });
    still->setSettings ({ .run = false, .hostSync = false });
    still->load (1);
    run (*still, 10);
    CHECK (still->sequences().step (Tracks::working, 0, 3).on);
}

void testSongsAndFills()
{
    auto p = made();
    auto& s = p->sequences();
    for (int slot = 0; slot < 2; ++slot)
    {
        for (int t = 0; t < 3; ++t)
            s.setSetting (slot, t, trackLength, 2);
        s.setStep (slot, slot, 0, { true });
    }
    const std::int8_t order[] = { 0, 1, 1 };
    p->setSong (order, false);
    auto hits = run (*p, 12 * clockLength);
    CHECK (of (hits, 0).size() == 1 && of (hits, 1).size() == 2);
    auto round = made();
    round->sequences().set (0, s.get (0));
    round->sequences().set (1, s.get (1));
    round->setSong (order, true);
    hits = run (*round, 12 * clockLength);
    CHECK (of (hits, 0).size() == 2 && of (hits, 1).size() == 4);

    auto f = made();
    for (int t = 0; t < 3; ++t)
        f->sequences().setSetting (Tracks::working, t, trackLength, 4);
    put (*f, 0, 0);
    put (*f, 1, 0);
    run (*f, clockLength);
    f->sequences().copy (Tracks::working, Tracks::spare);
    f->sequences().clearSteps (Tracks::spare, 0);
    f->sequences().setStep (Tracks::spare, 0, 2, { true });
    f->fill (1u, false);
    hits = run (*f, 11 * clockLength, clockLength);
    const auto a = of (hits, 0);
    CHECK (a.size() == 2 && near (a[0], 6 * clockLength) && near (a[1], 8 * clockLength)); // once, then as before
    CHECK (of (hits, 1).size() == 2);
    f->fill (1u, true);
    run (*f, 5 * clockLength);
    CHECK (f->sequences().step (Tracks::working, 0, 2).on && ! f->sequences().step (Tracks::working, 0, 0).on);
}

void testDropOut()
{
    auto p = made();
    for (int t = 0; t < 3; ++t)
        p->sequences().setSetting (Tracks::working, t, trackLength, 4);
    for (int i = 0; i < 4; ++i)
        put (*p, 0, i);
    run (*p, clockLength + 100);
    p->setSettings ({ .run = true, .hostSync = false, .droppedOut = true });
    CHECK (run (*p, 5 * clockLength).empty());
    p->setSettings ({ .run = true, .hostSync = false });
    const auto hits = run (*p, 4 * clockLength, 6 * clockLength + 100);
    CHECK (hits.size() == 3 && near (hits[0].at, 8 * clockLength)); // it comes back in on step 1
    p->setSettings ({ .run = true, .hostSync = false, .droppedOut = true });
    run (*p, clockLength);
    p->setSettings ({ .run = true, .hostSync = false });
    p->dropIn();
    CHECK (run (*p, clockLength).size() == 1);
}

void testTheHostPlacesIt()
{
    // Starting in the middle of the song plays what playing up to there would, and a jump sounds nothing twice.
    const auto play = [] (Player& p, double from, int blocks)
    {
        std::vector<Hit> hits;
        double ppq = from;
        for (int b = 0; b < blocks; ++b, ppq += 480.0 * 2.0 / rate)
        {
            p.setHostTransport (ppq, 120.0, true);
            for (const auto& h : run (p, 480, 480L * b))
                hits.push_back (h);
        }
        return hits;
    };
    auto p = made (true);
    const auto fill = [] (Player& q)
    {
        q.sequences().setSetting (Tracks::working, 0, trackLength, 7);
        q.sequences().setSetting (Tracks::working, 1, trackLength, 5);
        q.sequences().setSetting (Tracks::working, 1, trackDivision, 3);
        put (q, 0, 3, { true, -0.3f });
        put (q, 1, 2);
        put (q, 2, 9, { true, 0.0f, 3 });
    };
    fill (*p);
    const auto whole = play (*p, 0.0, 1600); // 32 quarter notes
    auto q = made (true);
    fill (*q);
    const auto half = play (*q, 16.0, 800);
    std::vector<Hit> second;
    for (const auto& h : whole)
        if (h.at >= 16 * 24000L)
            second.push_back (h);
    CHECK (second.size() == half.size());
    bool same = second.size() == half.size();
    for (size_t i = 0; same && i < half.size(); ++i)
        same = half[i].track == second[i].track && near (half[i].at + 16 * 24000L, second[i].at);
    CHECK (same);
    CHECK (! half.empty());
}

void testAClockJack()
{
    // Uneven clocks: every step sounds exactly once, early ones too.
    auto p = made();
    for (int i = 0; i < 16; ++i)
        put (*p, 0, i, { true, i % 2 == 1 ? -0.4f : 0.3f });
    int count = 0;
    for (int clock = 0; clock < 64; ++clock)
    {
        const int length = 5000 + (clock * 1733) % 2500;
        for (int i = 0; i < length; ++i)
            count += (p->next (120.0, true, i < 200 ? 5.0f : 0.0f) & 1u) != 0 ? 1 : 0;
    }
    CHECK (count == 64 || count == 65); // the 65th may be early
    CHECK (p->isRunning());
}

void testPlayedByHand()
{
    auto p = made();
    for (int t = 0; t < 3; ++t)
        p->sequences().setSetting (Tracks::working, t, trackLength, 4);
    run (*p, clockLength + clockLength / 4);
    int step = -1;
    float shift = 0.0f;
    CHECK (p->stepForHit (0, step, shift) && step == 1 && std::fabs (shift - 0.25f) < 0.01f);
    run (*p, clockLength / 2);
    CHECK (p->stepForHit (0, step, shift) && step == 2 && std::fabs (shift + 0.25f) < 0.01f);
    put (*p, 0, 2, { true, shift });
    CHECK (run (*p, clockLength).empty()); // it has been heard already
    const auto next = run (*p, 4 * clockLength);
    CHECK (next.size() == 1);
}

void testRhythms()
{
    CHECK (euclid (4, 16) == 0x1111u && euclid (0, 16) == 0 && euclid (16, 16) == 0xFFFFu);
    CHECK (euclid (3, 8) == 0b01001001u);
    for (int steps = 1; steps <= 64; ++steps)
        for (int hits = 0; hits <= steps; ++hits)
            if (std::popcount (euclid (hits, steps)) != hits)
                CHECK (false);
    for (const auto feel : { BeatFeel::straight, BeatFeel::syncopated, BeatFeel::odd, BeatFeel::counted })
        for (std::uint32_t seed = 1; seed < 20; ++seed)
        {
            const auto kick = makeBeat (BeatRole::kick, feel, 0.5f, 16, seed), snare = makeBeat (BeatRole::snare, feel, 0.5f, 16, seed);
            CHECK (feel == BeatFeel::counted || (kick & 1u) != 0);
            CHECK (kick < 65536u && snare < 65536u && kick != 0);
            CHECK (kick == makeBeat (BeatRole::kick, feel, 0.5f, 16, seed));
        }
    CHECK ((makeBeat (BeatRole::kick, BeatFeel::straight, 0.0f, 16, 5) & 0x1111u) == 0x1111u);
}

// A MIDI stop holds when the sender's clock falls silent, until RUN is switched off and on.
void testAMidiStopHolds()
{
    auto p = made();
    for (int step = 0; step < 16; ++step)
        put (*p, 0, step);
    p->transport().midiClockPulse();
    run (*p, 500);
    p->transport().midiStop();
    CHECK (run (*p, 96000).empty());
    p->setSettings ({ .run = false, .hostSync = false });
    run (*p, 100);
    p->setSettings ({ .run = true, .hostSync = false });
    CHECK (run (*p, 96000).size() > 8);
}
} // namespace

int main()
{
    testStepsPack();
    testTracksKeepTheirOwnTime();
    testShiftSwingAndRolls();
    testChance();
    testLoadingWaitsForTheEnd();
    testSongsAndFills();
    testDropOut();
    testTheHostPlacesIt();
    testAClockJack();
    testPlayedByHand();
    testRhythms();
    testAMidiStopHolds();
    std::printf (failures == 0 ? "omega-core track sequencer tests: all passed\n" : "omega-core track sequencer tests: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
