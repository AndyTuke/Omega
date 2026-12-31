// Unit tests for the shared 16-key drum sequencer. Plain executable, run by CTest.

#include <Sequencer/DrumPerformance.h>
#include <Sequencer/DrumPlayer.h>
#include <Sequencer/DrumSequencer.h>
#include <Sequencer/DrumSongs.h>

#include "TestSupport.h"

#include <memory>
#include <cmath>
#include <string>
#include <vector>
#include <thread>

namespace
{
int failures = 0;

using omega::DrumPattern;
using omega::DrumSequencer;
using omega::DrumSongs;
using omega::DrumSongWriter;

DrumPattern patternOf (int length, const char* voice0, const char* voice1 = "")
{
    DrumPattern p;
    p.length = length;
    p.hits[0] = omega::drumRow (voice0);
    p.hits[1] = omega::drumRow (voice1);
    return p;
}

// What a voice plays over a number of pulses, as text.
std::string played (DrumSequencer& s, int pulses, int voice = 0)
{
    std::string out;
    for (int i = 0; i < pulses; ++i)
        out += s.pulse().has (voice) ? 'x' : '.';
    return out;
}

void rowsReadAsWritten()
{
    static_assert (omega::drumRow ("x..x") == 0b1001);
    CHECK (omega::drumRow ("") == 0);
    CHECK (omega::drumRow (std::string (80, 'x').c_str()) == ~std::uint64_t { 0 }); // no more than 64 steps
}

void playsFromStepOneAndGoesRound()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (5, "x..x.", ".x..x"));
    CHECK (s->playingStep() == -1);
    CHECK (played (*s, 12) == "x..x.x..x.x.");
    s->rewind();
    CHECK (played (*s, 10, 1) == ".x..x.x..x");
}

void aNewPatternWaitsForTheBarLine()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (4, "xxxx"));
    s->setPattern (7, patternOf (3, "..x"));
    played (*s, 2);
    s->selectPattern (7);
    CHECK (played (*s, 2) == "xx" && s->playingPattern() == 0);
    CHECK (played (*s, 6) == "..x..x" && s->playingPattern() == 7);
}

void aShorterLengthTakesEffectWhilePlaying()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (16, "x..............."));
    played (*s, 10); // on step 10
    s->setLength (0, 4);
    CHECK (s->pulse().step == 0);
    CHECK (played (*s, 4) == "...x");
}

void placedWhereTheTimelineIs()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (12, "x"));
    for (const auto& [last, next] : { std::pair { -1, 0 }, { 0, 1 }, { 11, 0 }, { 12, 1 }, { 1000, 1001 % 12 }, { -5, 0 } })
    {
        s->place (last);
        CHECK (s->pulse().step == next);
    }
}

void accentsAndEdits()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (4, "...."));
    s->setHit (0, 0, 2, true);
    s->setAccent (0, 2, true);
    s->setHit (0, 0, 64, true);  // out of range: nothing happens
    s->setHit (0, 16, 0, true);
    s->setHit (99, 0, 0, true);  // the last pattern, never memory outside the bank
    s->pulse();
    s->pulse();
    const auto hit = s->pulse();
    CHECK (hit.has (0) && hit.accent && hit.step == 2);
    CHECK (! s->pulse().accent);
    auto p = s->pattern (0);
    CHECK (p.hits[0] == omega::drumRow ("..x.") && p.accents == p.hits[0]);
    s->setPattern (3, p);
    CHECK (s->pattern (3) == p);
    p.length = 0;
    p.stepsPerQuarter = 1000;
    s->setPattern (4, p); // a damaged save
    CHECK (s->pattern (4).length == 1 && s->pattern (4).stepsPerQuarter <= 24);
}

void editedWhilePlaying()
{
    // The window writes a voice's steps while the audio thread plays: other steps and voices are never disturbed.
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (16, "x.x.x.x.x.x.x.x."));
    std::atomic<bool> done { false };
    std::thread window ([&]
    {
        for (int i = 0; i < 200000; ++i)
            s->setHit (0, 0, 1 + i % 8 * 2, (i & 8) != 0);
        done = true;
    });
    int wrong = 0;
    while (! done)
    {
        const auto h = s->pulse();
        if (h.step % 2 == 0 && ! h.has (0))
            ++wrong;
        if (h.has (1))
            ++wrong;
    }
    window.join();
    CHECK (wrong == 0);
}

void softHitsBelongToTheirSteps()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (4, "...."));
    s->setHit (0, 0, 0, true, true);
    s->setHit (0, 0, 1, true);
    auto h = s->pulse();
    CHECK (h.has (0) && h.isSoft (0));
    h = s->pulse();
    CHECK (h.has (0) && ! h.isSoft (0));
    s->setHit (0, 0, 0, false); // taking a hit off takes its softness too
    CHECK (s->pattern (0) == patternOf (4, ".x.."));
}

// When each step sounds, in samples, from a player at 120 bpm: 1000 samples a sixteenth.
std::vector<int> soundedAt (omega::DrumPlayer& p, int samples)
{
    std::vector<int> at;
    for (int i = 0; i < samples; ++i)
        if (p.next (120.0, false, 0.0f) && p.hits().has (0))
            at.push_back (i);
    return at;
}

void swingHoldsBackEverySecondStep()
{
    for (const auto& [stepsPerQuarter, step] : { std::pair { 4, 1000 }, { 8, 500 }, { 3, 1333 }, { 6, 667 } })
    {
        auto p = std::make_unique<omega::DrumPlayer>();
        p->prepare (8000.0);
        auto pattern = patternOf (8, "xxxxxxxx");
        pattern.stepsPerQuarter = stepsPerQuarter;
        p->patterns().setPattern (0, pattern);
        p->setSettings ({ true, false, 0.3f });
        const auto at = soundedAt (*p, 6 * step + step / 2);
        CHECK (at.size() == 7);
        const int late = stepsPerQuarter % 3 == 0 ? 0 : 3 * step / 10; // triplets have no second step to hold back
        for (size_t i = 0; i < at.size(); ++i)
            CHECK (std::abs (at[i] - (int) i * step - (i % 2 == 1 ? late : 0)) <= 6);
    }
}

// A preset with a pattern of another length, loaded in the middle of a song, plays on from the song's step of it.
void newPatternsJoinTheSong()
{
    auto p = std::make_unique<omega::DrumPlayer>();
    p->prepare (8000.0);
    p->patterns().setLength (0, 16);
    p->setSettings ({ true, true, 0.0f });
    constexpr int block = 100; // at 120 bpm a sixteenth is 1000 samples
    for (int b = 0; b < 1000; ++b)
    {
        const int now = b * block;
        if (b == 415 || b == 703)
        {
            p->patterns().setLength (0, b == 415 ? 48 : 7);
            p->rejoinHost();
        }
        p->setHostTransport (now / 4000.0, 120.0, true);
        for (int i = 0; i < block; ++i)
            p->next (120.0, false, 0.0f);
        const int length = b < 415 ? 16 : b < 703 ? 48 : 7;
        if (b < 415 || (b > 430 && b < 703) || b > 720)
            CHECK (p->playingStep() == now / 1000 % length);
    }
}

void aDrumPlayedByHandFindsItsStep()
{
    auto p = std::make_unique<omega::DrumPlayer>();
    p->prepare (8000.0);
    p->patterns().setPattern (0, patternOf (4, "xx.."));
    p->setSettings ({ true, false, 0.4f });
    CHECK (p->stepForHit (0) == -1); // not running yet
    soundedAt (*p, 600);
    CHECK (p->stepForHit (3) == 0);  // step 2 sounds at 1400: half way is 700
    soundedAt (*p, 200);
    CHECK (p->stepForHit (0) == 1);  // early for step 2, which now keeps quiet once
    CHECK (soundedAt (*p, 3000).empty());
    CHECK (soundedAt (*p, 2600).size() == 2);
    p->setSettings ({ false, false, 0.4f });
    CHECK (soundedAt (*p, 5000).empty() && p->stepForHit (0) == -1);
}

// A voice with a length of its own goes round by itself, and keeps its place in the song wherever the song is started.
void aVoiceCanHaveItsOwnLength()
{
    auto s = std::make_unique<DrumSequencer>();
    DrumPattern p;
    p.length = 4;
    p.hits[0] = omega::drumRow ("x...");
    p.hits[1] = omega::drumRow ("x..");
    p.lengths[1] = 3;
    s->setPattern (0, p);
    CHECK (s->pattern (0) == p);
    s->rewind();
    for (int i = 0; i < 24; ++i)
    {
        const auto h = s->pulse();
        CHECK (h.has (0) == (i % 4 == 0) && h.has (1) == (i % 3 == 0));
    }
    s->place (8); // the song's tenth step is next: the first of the voice's fourth time round
    CHECK (s->pulse().has (1));
    CHECK (! s->pulse().has (1));
    CHECK (! s->pulse().has (1));
    CHECK (s->pulse().has (1));
}

// Steps a voice leaves out by itself: it closes over them, so it goes round sooner, and is where it should be from any place in the song.
void aVoiceCanLeaveStepsOut()
{
    auto s = std::make_unique<DrumSequencer>();
    DrumPattern p;
    p.length = 8;
    p.hits[0] = omega::drumRow ("x.......");
    p.hits[1] = omega::drumRow ("x..xx...");
    p.leftOut[1] = omega::drumRow (".xx....x"); // plays 1 4 5 6 7
    s->setPattern (0, p);
    CHECK (s->pattern (0) == p && s->stepsPlayedBy (0, 0) == 8 && s->stepsPlayedBy (0, 1) == 5);
    constexpr int order[] = { 0, 3, 4, 5, 6 };
    s->rewind();
    CHECK (s->placeNow (1) == -1);
    for (int i = 0; i < 40; ++i)
    {
        const auto h = s->pulse();
        CHECK (h.has (0) == (i % 8 == 0) && s->placeNow (0) == i % 8 && s->placeNow (1) == order[i % 5] && h.has (1) == (i % 5 < 3));
    }
    s->place (12);
    CHECK (s->placeNow (1) == order[2]);
    p.leftOut[1] = ~std::uint64_t { 0 }; // all of them: then none
    s->setPattern (0, p);
    CHECK (s->stepsPlayedBy (0, 1) == 8);
}

// Chance, flams and repeats: what a step asks for is what is struck, and when.
void aStepCanAskForMore()
{
    auto s = std::make_unique<DrumSequencer>();
    DrumPattern p;
    for (size_t v = 0; v < 5; ++v)
        p.hits[v] = 1;
    s->setPattern (0, p);
    s->setChance (0, 0, 0, true);
    s->setFlam (0, 1, 0, true);
    s->setTimes (0, 2, 0, 2);
    s->setTimes (0, 3, 0, 8);
    s->setTimes (0, 4, 0, 8);
    s->setTimes (0, 4, 0, 1);
    s->rewind();
    const auto h = s->pulse();
    CHECK (h.times (1) == 1 && h.times (2) == 2 && h.times (3) == 8 && h.times (4) == 1);

    omega::StepExtras extras;
    std::uint32_t dice = 12345;
    int struck[5] {}, graces = 0;
    for (int round = 0; round < 1000; ++round)
    {
        extras.play (h, 0.3f, 100, 800, dice, [&] (int v, bool grace) { ++struck[v]; graces += grace ? 1 : 0; });
        for (int i = 1; i <= 800; ++i)
            extras.tick ([&] (int v)
            {
                ++struck[v];
                CHECK (v == 1 ? i == 100 : v == 2 ? i == 400 : i % 100 == 0);
            });
    }
    CHECK (struck[0] > 240 && struck[0] < 360);
    CHECK (struck[1] == 2000 && graces == 1000 && struck[2] == 2000 && struck[3] == 8000 && struck[4] == 1000);

    s->setHit (0, 3, 0, false); // taken away with all it asked for
    s->setHit (0, 3, 0, true);
    CHECK (s->pattern (0).twice[3] == 0 && s->pattern (0).often[3] == 0);
}

void aPatternClosesOverStepsLeftOut()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (8, "x..xx.x."));
    for (const int step : { 1, 2, 7 })
        s->setSkipped (0, step, true);
    CHECK (s->stepsPlayed (0) == 5);
    CHECK (played (*s, 11) == "xxx.xxxx.xx"); // steps 1, 4, 5, 6, 7

    // Placed on the timeline it is where playing would have taken it.
    auto t = std::make_unique<DrumSequencer>();
    t->setPattern (0, s->pattern (0));
    s->rewind();
    for (int pulse = 0; pulse < 23; ++pulse)
    {
        s->pulse();
        t->place (pulse);
        CHECK (t->playingStep() == s->playingStep() && t->timesRound() == s->timesRound());
    }

    s->setSkipped (0, 0, true); // the first can go too
    s->rewind();
    CHECK (s->pulse().step == 3 && s->nextStep() == 4);
    for (int step = 0; step < 8; ++step)
        s->setSkipped (0, step, true);
    s->rewind();
    CHECK (s->stepsPlayed (0) == 8 && s->pulse().step == 0); // with none left, all play
    s->skipNone (0);
    CHECK (! s->isSkipped (0, 3));

    s->setPattern (0, patternOf (64, "x")); // the longest one, to its last step
    s->rewind();
    CHECK (played (*s, 66) == "x" + std::string (63, '.') + "x.");
}

void aSongPlaysItsPatternsInOrder()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (2, "x."));
    s->setPattern (1, patternOf (3, ".xx"));
    s->setPattern (2, patternOf (4, "xxxx"));
    s->setSkipped (2, 0, true);
    const int order[] { 1, 0, 0, 2 }; // 3 + 2 + 2 + 3 pulses
    CHECK (s->pulse().step == 0);
    s->setSong (order);
    CHECK (s->pulse().step == 1 && s->playingPattern() == 0 && s->playingSongPart() == -1); // the pattern ends first
    CHECK (played (*s, 13) == ".xxx.x.xxx.xx");

    auto t = std::make_unique<DrumSequencer>();
    for (int i = 0; i < 3; ++i)
        t->setPattern (i, s->pattern (i));
    t->setSong (order);
    s->rewind();
    for (int pulse = 0; pulse < 35; ++pulse)
    {
        s->pulse();
        t->place (pulse);
        CHECK (t->playingPattern() == s->playingPattern() && t->playingStep() == s->playingStep() && t->playingSongPart() == s->playingSongPart());
        CHECK (t->timesRound() == pulse / 10);
    }

    s->selectPattern (2);
    s->setSong ({});
    s->rewind();
    CHECK (! s->hasSong() && s->pulse().step == 1 && s->playingPattern() == 2);
}

void aSongStartsAndLeapsWhereAsked()
{
    auto s = std::make_unique<DrumSequencer>();
    for (int i = 0; i < 4; ++i)
        s->setPattern (i, patternOf (2, "x"));
    const int order[] { 0, 1, 2, 3 };
    s->setSong (order);
    s->setSongStart (2);
    s->rewind();
    const auto bar = [&] { s->pulse(); s->pulse(); return s->playingSongPart(); };
    CHECK (bar() == 2 && bar() == 3 && bar() == 0 && bar() == 1);
    s->pulse();
    s->leapToSongPart (1);
    CHECK (s->playingSongPart() == 2); // not before its end
    s->pulse();
    CHECK (bar() == 1 && bar() == 2);
}

// Patterns of plain sixteenths, triplets and eighths one after another: the timeline finds the step that playing would have.
void aMixedSongIsPlacedInTime()
{
    auto s = std::make_unique<DrumSequencer>();
    const std::pair<int, int> sizes[] { { 16, 4 }, { 12, 3 }, { 8, 2 }, { 24, 6 } }; // four quarters each
    for (int i = 0; i < 4; ++i)
    {
        auto p = patternOf (sizes[i].first, "x");
        p.stepsPerQuarter = sizes[i].second;
        s->setPattern (i, p);
    }
    const int order[] { 0, 1, 2, 3, 1 };
    s->setSong (order);
    for (int round = 0; round < 2; ++round)
        for (int part = 0; part < 5; ++part)
        {
            const auto [steps, rate] = sizes[order[part]];
            for (int step = 0; step < steps; ++step)
            {
                s->place ((std::int64_t) (4 * (5 * round + part) * rate + step - 1), rate); // this step is the next pulse
                CHECK (s->pulse().step == step && s->playingSongPart() == part);
            }
        }
}

void songsAreWrittenBarByBar()
{
    auto songs = std::make_unique<DrumSongs>();
    DrumSongWriter w;
    w.goTo (*songs, 3, 0);
    for (const int p : { 5, 5, 7, 1 })
        CHECK (w.write (*songs, 3, p));
    const auto is = [&] (std::initializer_list<int> wanted)
    {
        int i = 0;
        for (const int p : wanted)
            if (songs->pattern (3, i++) != p)
                return false;
        return songs->length (3) == i && songs->length (2) == 0;
    };
    CHECK (is ({ 5, 5, 7, 1 }) && w.bar() == 4);
    // Round it without choosing anything, as the panel does: each bar's own pattern goes back in.
    w.goTo (*songs, 3, 0);
    for (int i = 0; i < 9; ++i)
        CHECK (! w.write (*songs, 3, songs->pattern (3, w.bar())));
    CHECK (is ({ 5, 5, 7, 1 }) && w.bar() == 1);
    CHECK (w.write (*songs, 3, 9) && is ({ 5, 9, 7, 1 }) && w.bar() == 2);
    songs->insertBar (3, 0, 2);
    songs->removeBar (3, 3);
    CHECK (is ({ 2, 5, 9, 1 }));
    songs->setSign (3, 3);
    w.goTo (*songs, 3, 1);
    w.endWithNext();
    CHECK (w.write (*songs, 3, 5) && is ({ 2, 5 }) && w.bar() == 0 && songs->sign (3) == -1);
    w.goTo (*songs, 3, 200);
    CHECK (w.bar() == 2 && w.write (*songs, 3, 4) && is ({ 2, 5, 4 }));
    for (int i = 0; i < 400; ++i) // as long as it can be, and no further
        songs->insertBar (3, 0, 1);
    w.goTo (*songs, 3, 249);
    w.write (*songs, 3, 6);
    CHECK (songs->length (3) == DrumSongs::maxBars && songs->pattern (3, 249) == 6 && w.bar() == 0);

    auto s = std::make_unique<DrumSequencer>();
    songs->play (*s, 3, 0);
    CHECK (s->hasSong());
    songs->play (*s, -1, 0);
    CHECK (! s->hasSong());
}

void aPatternCanBeEnteredAnywhere()
{
    auto s = std::make_unique<DrumSequencer>();
    s->setPattern (0, patternOf (8, "x"));
    s->pulse();
    s->jumpTo (5);
    CHECK (s->pulse().step == 5 && s->pulse().step == 6);
    s->jumpTo (0);
    CHECK (s->pulse().step == 0 && s->pulse().step == 1);
    s->setSkipped (0, 4, true);
    s->jumpTo (4); // not one it plays
    CHECK (s->pulse().step == 2);
    s->jumpTo (12);
    CHECK (s->pulse().step == 3);
}
} // namespace

int main()
{
    rowsReadAsWritten();
    playsFromStepOneAndGoesRound();
    aNewPatternWaitsForTheBarLine();
    aShorterLengthTakesEffectWhilePlaying();
    placedWhereTheTimelineIs();
    accentsAndEdits();
    editedWhilePlaying();
    softHitsBelongToTheirSteps();
    swingHoldsBackEverySecondStep();
    newPatternsJoinTheSong();
    aDrumPlayedByHandFindsItsStep();
    aVoiceCanHaveItsOwnLength();
    aVoiceCanLeaveStepsOut();
    aStepCanAskForMore();
    aPatternClosesOverStepsLeftOut();
    aSongPlaysItsPatternsInOrder();
    aPatternCanBeEnteredAnywhere();
    aSongStartsAndLeapsWhereAsked();
    aMixedSongIsPlacedInTime();
    songsAreWrittenBarByBar();

    std::printf (failures == 0 ? "All drum sequencer tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
