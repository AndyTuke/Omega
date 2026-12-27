// Unit tests for the RS-9 engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/Rs9Engine.h"
#include "Sequencer/Rs9Patterns.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

namespace
{
using namespace omega::rs9;
int failures = 0;
constexpr double sr = 96000.0;
constexpr int perStep = 12000; // a sixteenth at 120 bpm

struct Rig
{
    std::unique_ptr<Rs9Engine> engine = std::make_unique<Rs9Engine>();
    Settings settings;
    // A line for each socket watched: the samples its pulses began on, and how long they were.
    struct Pulses { std::vector<int> starts, lengths; bool high = false; };
    std::vector<Pulses> out = std::vector<Pulses> ((size_t) numOutputs);
    std::vector<float> cv;
    int now = 0;

    Rig()
    {
        for (size_t i = 0; i < numKnobs; ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.hostSync = false;
        settings.run = false;
        engine->prepare (sr);
        engine->setSettings (settings);
    }
    void pattern (const omega::DrumPattern& p) { engine->sequencer().setPattern (0, p); }
    void start() { settings.run = true; engine->setSettings (settings); }
    void send() { engine->setSettings (settings); }
    void play (int samples)
    {
        for (int i = 0; i < samples; ++i, ++now)
        {
            engine->tick();
            for (int o = 0; o < numOutputs; ++o)
            {
                auto& p = out[(size_t) o];
                const bool high = volts (o) > 2.5f;
                if (high && ! p.high)
                {
                    p.starts.push_back (now);
                    p.lengths.push_back (0);
                }
                if (high)
                    ++p.lengths.back();
                p.high = high;
            }
            cv.push_back (volts (outCv));
        }
    }
    float volts (int output) const { return engine->patchBay().readOutput (output); }
    const Pulses& trig (int track) const { return out[(size_t) (firstTrigger + track - 1)]; }
    const Pulses& acc (int track) const { return out[(size_t) (firstAccent + track - 1)]; }
};

void triggersAndAccents()
{
    Rig r;
    r.pattern (trackBeat (16, 4, { { 1, "X...x...x...X..." }, { 10, "..x............." } }));
    r.start();
    r.play (16 * perStep - 100);
    CHECK (r.trig (1).starts.size() == 4 && r.acc (1).starts.size() == 2);
    CHECK (r.trig (10).starts.size() == 1 && r.acc (10).starts.empty());
    for (int t = 2; t < 10; ++t)
        CHECK (r.trig (t).starts.empty());
    if (r.trig (1).starts.size() == 4)
    {
        CHECK (std::abs (r.trig (1).starts[1] - r.trig (1).starts[0] - 4 * perStep) <= 2);
        CHECK (std::abs (r.trig (1).lengths[0] - 960) <= 2); // 10 ms
        CHECK (r.acc (1).starts[0] == r.trig (1).starts[0]);
    }
    CHECK (r.out[outSync].starts.size() == 16);
}

void triggerTimes7()
{
    for (const auto& [choice, length] : { std::pair { 0, 96 }, { 2, 480 }, { 4, perStep / 4 }, { 6, perStep * 3 / 4 } })
    {
        Rig r;
        r.settings.triggerTime = choice;
        r.pattern (trackBeat (16, 4, { { 1, "xxxxxxxxxxxxxxxx" } }));
        r.start();
        r.play (4 * perStep - 100);
        CHECK (r.trig (1).starts.size() == 4 && std::abs (r.trig (1).lengths[1] - length) <= 3);
    }
    // Repeats closer together than the trigger is long are still so many triggers.
    Rig r;
    r.settings.triggerTime = 6;
    auto p = trackBeat (16, 4, { { 1, "x..............." } });
    p.twice[0] = p.often[0] = 1;
    r.pattern (p);
    r.start();
    r.play (perStep);
    CHECK (r.trig (1).starts.size() == 8);
}

void theVoltageIsRecordedAndPlayed()
{
    Rig r;
    r.pattern (trackBeat (16, 4, { { 1, "x..............." } }, "0---9-----------"));
    r.start();
    r.play (16 * perStep - 100);
    CHECK (r.cv[2 * perStep] < 0.05f && std::abs (r.cv[(size_t) (6 * perStep)] - 5.0f) < 0.05f);
    // LEVEL turned with RECORD on writes on the step playing.
    r.settings.recording = true;
    r.settings.knobs[level] = 0.5f;
    r.play (2 * perStep + 3000); // well into a step
    r.settings.knobs[level] = 0.25f;
    r.send();
    r.play (perStep / 2);
    CHECK (std::abs (r.cv.back() - 1.25f) < 0.05f);
    CHECK (std::abs (r.engine->sequencer().levelOn (0, r.engine->playingStep()) - 0.25f) < 0.01f);
    // Not playing it: LEVEL alone counts.
    r.settings.recording = false;
    r.settings.playsCv = false;
    r.settings.knobs[level] = 0.8f;
    r.send();
    r.play (16 * perStep);
    CHECK (std::abs (r.cv.back() - 4.0f) < 0.05f);
}

void syncInSetsThePaceAndResetGoesBack()
{
    Rig r;
    r.pattern (trackBeat (16, 4, { { 1, "x..............." }, { 2, "....x..........." } }));
    r.start();
    auto& bay = r.engine->patchBay();
    bay.setExternal (inSync, 1);
    bay.setExternal (inReset, 1);
    bay.resolveIfChanged();
    const auto pulse = [&] (int input, int samples)
    {
        bay.writeExternal (input, 5.0f);
        r.play (200);
        bay.writeExternal (input, 0.0f);
        r.play (samples - 200);
    };
    r.play (4 * perStep);
    CHECK (r.trig (1).starts.empty()); // nothing comes in, nothing goes on
    for (int i = 0; i < 5; ++i)
        pulse (inSync, 5000);
    CHECK (r.engine->isFollowingTrigger() && r.trig (1).starts.size() == 1 && r.trig (2).starts.size() == 1);
    if (! r.trig (2).starts.empty())
        CHECK (std::abs (r.trig (2).starts[0] - r.trig (1).starts[0] - 20000) < 10);
    pulse (inReset, 5000);
    pulse (inSync, 5000);
    CHECK (r.trig (1).starts.size() == 2);
}

void notesInPlayTheirTrackAndAreNotSentBack()
{
    Rig r;
    r.engine->noteOn (38, 1.0f);
    r.engine->noteOn (61, 1.0f); // nobody's
    r.play (2000);
    CHECK (r.trig (2).starts.size() == 1 && r.acc (2).starts.size() == 1 && r.trig (1).starts.empty());
    CHECK (r.engine->sent (1).strike == 1 && r.engine->sent (1).note == -1);
    r.engine->play (0, 1.0f); // the panel's own
    r.play (2000);
    CHECK (r.engine->sent (0).note == 36 && ! r.engine->sent (0).accented && r.acc (1).starts.empty());
}

void chanceMuteAndOwnLengths()
{
    Rig r;
    r.pattern (trackBeat (16, 4, { { 1, "????????????????" }, { 2, "x..", 3 }, { 3, "xxxxxxxxxxxxxxxx" } }));
    r.settings.muted = 1u << 2;
    r.settings.knobs[chance] = 0.5f;
    r.start();
    r.play (64 * perStep - 100);
    const auto played = r.trig (1).starts.size();
    CHECK (played > 18 && played < 46);
    CHECK (r.trig (2).starts.size() == 22); // every third of 64
    CHECK (r.trig (3).starts.empty());
}
} // namespace

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    triggersAndAccents();
    triggerTimes7();
    theVoltageIsRecordedAndPlayed();
    syncInSetsThePaceAndResetGoesBack();
    notesInPlayTheirTrackAndAreNotSentBack();
    chanceMuteAndOwnLengths();
    if (failures == 0)
        std::printf ("All RS-9 engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
