// Unit tests for the Drumtraks driven as a host drives it. Run by CTest.

#include "Plugin/DrumtraksFactoryPresets.h"
#include "Plugin/DrumtraksProcessor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>
#include <string>

namespace
{
int failures = 0;

using namespace omega::drumtraks;
constexpr double rate = 48000.0;
constexpr int block = 256;

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (playing);
        return p;
    }
};

void set (DrumtraksProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float run (DrumtraksProcessor& p, int blocks = 1, const juce::MidiBuffer& first = {})
{
    float loudest = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi (i == 0 ? first : juce::MidiBuffer());
        p.processBlock (b, midi);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    return loudest;
}
void key (DrumtraksProcessor& p, Key k, bool together = false)
{
    p.keyMoved (k, true, together);
    run (p, 2);
    p.keyMoved (k, false, false);
    run (p);
}
std::string shows (DrumtraksProcessor& p) { const auto d = p.view().display; return { d.begin(), d.end() }; }

std::unique_ptr<DrumtraksProcessor> make()
{
    auto p = std::make_unique<DrumtraksProcessor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

void followsTheSong()
{
    auto p = make();
    Host host;
    p->setPlayHead (&host);
    p->startSequencer();
    float loudest = 0.0f;
    bool inTime = true;
    for (int i = 0; i < 500; ++i) // more than a bar, 96 ticks to it
    {
        loudest = std::max (loudest, run (*p));
        host.ppq += block / rate * 2.0;
        const int tick = p->playingTick() & 0xffff, wanted = (int) (host.ppq * 24.0) % 96;
        inTime = inTime && p->playingTick() >= 0 && std::min ((tick - wanted + 96) % 96, (wanted - tick + 96) % 96) <= 1;
    }
    CHECK (loudest > 0.05f && inTime && p->view().plays);
    host.playing = false;
    run (*p, 1500); // what rang has ended
    CHECK (run (*p, 20) < 1.0e-4f && ! p->view().plays && p->playingTick() == -1);
    p->setPlayHead (nullptr);
}

// Every drum's key sounds and takes the two knobs; a note plays the drum of its number, and velocity counts.
void keysAndNotesPlay()
{
    auto p = make();
    for (int d = 0; d < numDrums; ++d)
    {
        p->keyMoved (keyOf (d), true, false);
        const float loudest = run (*p, 20);
        p->keyMoved (keyOf (d), false, false);
        CHECK (loudest > 0.005f && p->view().chosenDrum == d);
        if (loudest <= 0.005f)
            std::printf ("  %s: %.4f\n", drumNames[d], (double) loudest);
        run (*p, 800);
    }
    const auto note = [&] (float velocity)
    {
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (10, 36, velocity), 7);
        const float loudest = run (*p, 20, midi);
        run (*p, 800);
        return loudest;
    };
    const float soft = note (0.3f), hard = note (1.0f);
    CHECK (soft > 0.005f && hard > 1.5f * soft);
}

// What is recorded is in the project, and a sound chosen leaves it alone.
void everythingIsSaved()
{
    auto a = make();
    set (*a, hostSyncId, 0.0f);
    key (*a, (Key) 4);
    key (*a, (Key) 0); // pattern 40, which is empty
    const auto empty = shows (*a);
    key (*a, keyPatterns); // RECORD MODE
    key (*a, keyRun);
    key (*a, keyOf (cowbell));
    run (*a, 20);
    key (*a, keyRun);
    set (*a, "cowbellTuning", 12.0f);
    run (*a, 2);
    a->applyFactoryPreset (1);
    run (*a, 40);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = std::make_unique<DrumtraksProcessor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    b->prepareToPlay (rate, block);
    CHECK (run (*b, 100) < 1.0e-3f); // it does not start by itself
    CHECK (empty == "  40" && shows (*b) == empty);
    if (shows (*b) != "  40")
        std::printf ("  shows %s, before %s\n", shows (*b).c_str(), empty.c_str());
    key (*b, keyRun);
    CHECK (run (*b, 400) > 0.01f); // the cowbell
}

void everyPresetPlays()
{
    for (const auto& preset : factoryPresets())
    {
        auto p = make();
        for (const auto& [id, value] : preset.values)
            set (*p, id, value);
        set (*p, hostSyncId, 0.0f);
        const float before = run (*p, 40);
        key (*p, keyRun);
        const float during = run (*p, 400);
        CHECK (before < 2.0e-3f && during > 0.05f && during < 1.0f);
        if (before >= 2.0e-3f || during <= 0.05f || during >= 1.0f)
            std::printf ("  %s: %.4f before, %.3f playing\n", preset.name, (double) before, (double) during);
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
    followsTheSong();
    keysAndNotesPlay();
    everythingIsSaved();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All Drumtraks processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
