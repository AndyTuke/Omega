// Unit tests for the shared 16-key drum sequencer. Plain executable, run by CTest.

#include <Sequencer/DrumPlayer.h>
#include <Sequencer/DrumSequencer.h>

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
    aDrumPlayedByHandFindsItsStep();

    std::printf (failures == 0 ? "All drum sequencer tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
