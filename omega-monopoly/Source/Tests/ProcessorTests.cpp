// Unit tests for the MonoPoly driven as a host drives it. Run by CTest.

#include "Plugin/MonoPolyFactoryPresets.h"
#include "Plugin/MonoPolyProcessor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::monopoly;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (MonoPolyProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float run (MonoPolyProcessor& p, juce::MidiMessage message = juce::MidiMessage::midiClock(), bool send = false)
{
    juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    if (send)
        midi.addEvent (message, 0);
    p.processBlock (b, midi);
    return b.getMagnitude (0, block);
}

std::unique_ptr<MonoPolyProcessor> make()
{
    auto p = std::make_unique<MonoPolyProcessor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

// The remembered chord is in the project, and a project loads without sounding, even one that was held.
void theChordIsSaved()
{
    auto a = make();
    set (*a, choiceSpecs[keyAssign].id, (float) assignPoly);
    run (*a);
    for (const int note : { 50, 54, 57 })
        run (*a, juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), true);
    CHECK ((a->lights() & 15) == 7);
    set (*a, choiceSpecs[keyAssign].id, (float) assignChord);
    set (*a, choiceSpecs[hold].id, 1.0f);
    run (*a);
    run (*a);
    CHECK (a->chord().count == 3);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = std::make_unique<MonoPolyProcessor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    b->prepareToPlay (rate, block);
    float loudest = 0.0f;
    for (int i = 0; i < 100; ++i)
        loudest = std::max (loudest, run (*b));
    CHECK (loudest < 1.0e-3f && (b->lights() & 15) == 0);
    const auto c = b->chord();
    CHECK (c.count == 3 && c.up[1] == 4 && c.up[2] == 7);
    run (*b, juce::MidiMessage::noteOn (1, 40, (juce::uint8) 100), true);
    CHECK ((b->lights() & 15) == 7);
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
    theChordIsSaved();
    everyPresetSoundsWithAKeyAndIsQuietWithout();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All MonoPoly processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
