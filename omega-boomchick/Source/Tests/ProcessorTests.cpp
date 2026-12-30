// Unit tests for the Boom Chick driven as a host drives it. Run by CTest.

#include "Plugin/BoomChickFactoryPresets.h"
#include "Plugin/BoomChickProcessor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega;
using namespace omega::boomchick;
constexpr double rate = 48000.0;
constexpr int block = 480; // a hundredth of a second

void set (BoomChickProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float run (BoomChickProcessor& p, int blocks = 1, juce::MidiBuffer* sent = nullptr, const juce::MidiBuffer& received = {})
{
    float loudest = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi (i == 0 ? received : juce::MidiBuffer());
        p.processBlock (b, midi);
        if (sent != nullptr)
            sent->addEvents (midi, 0, block, i * block);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    return loudest;
}

std::unique_ptr<BoomChickProcessor> make()
{
    auto p = std::make_unique<BoomChickProcessor>();
    p->setCanSyncToHost (false);
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

// Another sequence is taken when the longest track comes round, at once while stopped, and never by loading a project.
void sequencesAreTakenInTime()
{
    auto p = make();
    auto& s = p->sequences();
    s.setStep (4, snareTrack, 5, { true, 0.0f, 3 });
    s.setStep (Tracks::working, snareTrack, 1, { true });
    set (*p, "sequence", 4.0f);
    run (*p, 2);
    CHECK (s.step (Tracks::working, snareTrack, 5).rolls == 3 && ! s.step (Tracks::working, snareTrack, 1).on);

    p->startSequencer();
    run (*p, 20);
    set (*p, "sequence", 0.0f);
    run (*p, 40);
    CHECK (s.step (Tracks::working, snareTrack, 5).on); // still the one before
    run (*p, 200);
    CHECK (s.get (Tracks::working) == s.get (0));

    // What has been changed and not saved comes back with the project, whatever the number says.
    s.setStep (Tracks::working, drum2Track, 9, { true, 0.25f, 5, 30 });
    juce::MemoryBlock saved;
    p->getStateInformation (saved);
    auto q = make();
    q->setStateInformation (saved.getData(), (int) saved.getSize());
    run (*q, 300);
    CHECK (q->sequences().get (Tracks::working) == s.get (Tracks::working) && q->sequences().get (4) == s.get (4));
}

void projectsKeepEverything()
{
    auto a = make();
    auto& s = a->sequences();
    s.setStep (63, openTrack, 63, { true, -0.5f, 8, 55 });
    s.setSetting (63, openTrack, trackLength, 64);
    s.setSetting (63, openTrack, trackDivision, 7);
    s.setSetting (Tracks::working, kickTrack, trackSwing, 5);
    a->memory().setPart (15, 0, 63);
    a->memory().setPart (15, 1, 2);
    a->memory().setLoops (15, false);
    a->memory().setLoops (3, false);
    a->memory().channels[snareTrack] = 3;
    a->memory().rolls = 7;
    a->memory().chance = 40;
    a->memory().rolledTracks = 5;
    a->memory().doubtedTracks = 9;
    juce::MemoryBlock saved, again;
    a->getStateInformation (saved);
    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    auto& m = b->memory();
    CHECK (b->sequences().get (63) == s.get (63) && b->sequences().get (Tracks::working) == s.get (Tracks::working));
    CHECK (m.songParts (15) == 2 && m.part (15, 0) == 63 && m.part (15, 1) == 2 && ! m.loops (15) && ! m.loops (3) && m.loops (4));
    CHECK (m.channels[snareTrack] == 3 && m.channels[kickTrack] == 10 && m.rolls == 7 && m.chance == 40 && m.rolledTracks == 5u && m.doubtedTracks == 9u);
    b->getStateInformation (again);
    CHECK (saved == again);
    // What is changed after loading is what the next save has.
    b->sequences().setStep (Tracks::working, kickTrack, 3, { true, 0.0f, 6 });
    m.setPart (15, 2, 11);
    b->getStateInformation (again);
    a->setStateInformation (again.getData(), (int) again.getSize());
    CHECK (s.step (Tracks::working, kickTrack, 3).rolls == 6 && a->memory().songParts (15) == 3);
}

// Every drum struck sends its note, on its channel, and ends it; and its notes play it.
void notesGoOutAndComeIn()
{
    auto p = make();
    for (int t = 0; t < numTracks; ++t)
        p->sequences().clearSteps (Tracks::working, t);
    p->sequences().setStep (Tracks::working, kickTrack, 0, { true });
    p->sequences().setStep (Tracks::working, openTrack, 2, { true });
    p->memory().channels[openTrack] = 4;
    p->startSequencer();
    juce::MidiBuffer sent;
    run (*p, 50, &sent);
    int kicks = 0, opens = 0, ends = 0;
    for (const auto e : sent)
    {
        const auto m = e.getMessage();
        kicks += m.isNoteOn() && m.getNoteNumber() == 36 && m.getChannel() == 10;
        opens += m.isNoteOn() && m.getNoteNumber() == 46 && m.getChannel() == 4;
        ends += m.isNoteOff();
    }
    CHECK (kicks == 1 && opens == 1 && ends == 2);
    p->stopSequencer();
    run (*p, 400);
    for (const int note : { 35, 38, 45, 60, 42, 44 })
    {
        juce::MidiBuffer in;
        in.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 10);
        CHECK (run (*p, 5, nullptr, in) > 0.01f);
        run (*p, 400);
    }
    juce::MidiBuffer in;
    in.addEvent (juce::MidiMessage::noteOn (1, 100, 1.0f), 10);
    CHECK (run (*p, 5, nullptr, in) < 1.0e-4f);
}

// STOP drops out and counts on; PLAY brings it back on step 1, and pressed twice at once; STOP twice stops.
void droppingOutAndIn()
{
    auto p = make();
    p->playPressed();
    run (*p, 30);
    CHECK (p->runIsOn());
    p->stopPressed();
    run (*p, 60);
    CHECK (p->runIsOn() && p->isDroppedOut() && run (*p, 20) < 0.01f && p->playingStep (kickTrack) >= 0);
    p->playPressed();
    run (*p, 2);
    CHECK (p->isDroppedOut());
    p->playPressed();
    run (*p, 2);
    CHECK (! p->isDroppedOut());
    p->stopPressed();
    run (*p, 2);
    p->playPressed();
    run (*p, 210);
    CHECK (! p->isDroppedOut() && p->runIsOn());
    p->stopPressed();
    run (*p, 2);
    p->stopPressed();
    run (*p, 2);
    CHECK (! p->runIsOn() && p->playingStep (kickTrack) < 0);
}

// On INT CLOCK it keeps its own time and takes no notice of a MIDI clock.
void internalClockIsItsOwn()
{
    for (const bool synced : { false, true })
    {
        auto p = std::make_unique<BoomChickProcessor>();
        set (*p, "hostSync", synced ? 1.0f : 0.0f);
        set (*p, "tempo", 60.0f);
        p->prepareToPlay (rate, block);
        p->startSequencer();
        int steps = 0, last = -1;
        for (int i = 0; i < 200; ++i) // two seconds, with a clock at 300 a minute
        {
            juce::MidiBuffer clock;
            if (i % 5 < 4)
                clock.addEvent (juce::MidiMessage::midiClock(), (i % 5) * 80);
            run (*p, 1, nullptr, clock);
            const int now = p->playingStep (kickTrack);
            steps += now >= 0 && now != last;
            last = now;
        }
        CHECK (synced ? steps > 20 : steps >= 7 && steps <= 10);
        if (synced ? steps <= 20 : steps < 7 || steps > 10)
            std::printf ("  sync %d: %d steps\n", (int) synced, steps);
    }
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        p->getPresets().loadFactory (i);
        run (*p, 4);
        CHECK (p->sequences().isUsed (0) && p->sequences().isUsed (1) && p->memory().songParts (0) == 4);
        set (*p, "run", 1.0f);
        const float loudest = run (*p, 400);
        CHECK (loudest > 0.03f && loudest < 1.0f);
        if (loudest <= 0.03f || loudest >= 1.0f)
            std::printf ("  %s: %.3f\n", factoryPresets()[(size_t) i].name, (double) loudest);
    }
}

void nothingOverlaps()
{
    auto p = make();
    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor != nullptr)
        for (const auto& o : editor->overlaps())
            std::printf ("overlap: %s\n", o.toRawUTF8());
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    sequencesAreTakenInTime();
    projectsKeepEverything();
    notesGoOutAndComeIn();
    droppingOutAndIn();
    internalClockIsItsOwn();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All Boom Chick processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
