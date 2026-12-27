// Unit tests for the Pro-1 driven as a host drives it. Run by CTest.

#include "Plugin/Pro1FactoryPresets.h"
#include "Plugin/Pro1Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::pro1;
constexpr double rate = 48000.0;
constexpr int block = 512;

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

void set (Pro1Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float run (Pro1Processor& p, juce::MidiMessage message = juce::MidiMessage::midiClock(), bool send = false)
{
    juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    if (send)
        midi.addEvent (message, 0);
    p.processBlock (b, midi);
    return b.getMagnitude (0, block);
}

std::unique_ptr<Pro1Processor> make()
{
    auto p = std::make_unique<Pro1Processor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

void followsTheSong()
{
    auto p = make();
    Host host;
    p->setPlayHead (&host);
    set (*p, ids::bank, (float) bank1);
    const auto stepAt = [&] (double ppq)
    {
        host.ppq = ppq;
        run (*p);
        return p->playingStep();
    };
    CHECK (stepAt (0.0) == 0);
    CHECK (stepAt (5.25) == 1);  // step 21 of the song, of a bank of 20
    CHECK (stepAt (1.75) == 7);
    host.playing = false;
    run (*p);
    for (int i = 0; i < 100; ++i)
        run (*p);
    CHECK (! p->gateIsOn());
    p->setPlayHead (nullptr);
}

// Notes recorded are in the project, and a project loads with its sequencer as it was left but not playing by itself.
void everythingIsSaved()
{
    auto a = make();
    set (*a, ids::hostSync, 0.0f);
    set (*a, switchSpecs[record].id, 1.0f);
    set (*a, ids::bank, (float) bank2);
    run (*a);
    for (const int note : { 50, 57, 45 })
    {
        run (*a, juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), true);
        run (*a, juce::MidiMessage::noteOff (1, note), true);
    }
    set (*a, switchSpecs[record].id, 0.0f);
    set (*a, ids::oscAOctave, 3.0f);
    run (*a);
    run (*a);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = std::make_unique<Pro1Processor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    const auto notes = b->savedNotes();
    CHECK (notes.count (1) == 3 && notes.notes[1][0] == 50 && notes.notes[1][1] == 57 && notes.notes[1][2] == 45);
    CHECK (notes.notes[0] == startingNotes().notes[0]);
    CHECK (std::lround (b->getState().getRawParameterValue (ids::oscAOctave)->load()) == 3);
    b->prepareToPlay (rate, block);
    float loudest = 0.0f;
    for (int i = 0; i < 100; ++i)
        loudest = std::max (loudest, run (*b));
    CHECK (loudest < 1.0e-3f && ! b->gateIsOn());
}

void everyPresetSoundsWithAKeyAndIsQuietWithout()
{
    for (const auto& preset : factoryPresets())
    {
        auto p = make();
        for (const auto& [id, value] : preset.values)
            set (*p, id, value);
        set (*p, ids::hostSync, 0.0f);
        float before = 0.0f, during = 0.0f;
        for (int i = 0; i < 40; ++i)
            before = std::max (before, run (*p));
        during = run (*p, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), true);
        for (int i = 0; i < 160; ++i)
            during = std::max (during, run (*p));
        CHECK (before < 2.0e-3f && during > 0.05f && during < 1.0f);
        if (before >= 2.0e-3f || during <= 0.05f || during >= 1.0f)
            std::printf ("  %s: %.4f without a key, %.3f with one\n", preset.name, (double) before, (double) during);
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
    everythingIsSaved();
    everyPresetSoundsWithAKeyAndIsQuietWithout();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All Pro-1 processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
