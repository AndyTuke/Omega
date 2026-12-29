// Unit tests for the Grind driven as a host drives it. Run by CTest.

#include "Plugin/GrindFactoryPresets.h"
#include "Plugin/GrindProcessor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <memory>

namespace
{
int failures = 0;

using namespace omega::grind;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (GrindProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float run (GrindProcessor& p, int blocks = 1)
{
    float loudest = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        p.processBlock (b, midi);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    return loudest;
}

void press (GrindProcessor& p, omega::grind::PanelButton button)
{
    set (p, buttonId (button), 1.0f);
    run (p, 2);
    set (p, buttonId (button), 0.0f);
    run (p, 2);
}

std::unique_ptr<GrindProcessor> make()
{
    auto p = std::make_unique<GrindProcessor>();
    p->setCanSyncToHost (false); // the sequencer runs from its own tempo
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

void playStartsAndStops()
{
    auto p = make();
    CHECK (run (*p, 40) < 2.0e-3f && ! p->view().running);
    press (*p, omega::grind::PanelButton::playStop);
    CHECK (p->view().running && run (*p, 100) > 0.02f);
    press (*p, omega::grind::PanelButton::playStop);
    CHECK (! p->view().running);
    run (*p, 200);
    CHECK (run (*p, 40) < 2.0e-3f);
}

// A step changed on the panel is in the project, and a project loads silent.
void editedPatternsAreSaved()
{
    auto a = make();
    const auto openStep = [] (GrindProcessor& p)
    {
        set (p, ids::shift, 1.0f);
        run (p, 2);
        set (p, keyId (2), 1.0f);
        run (p, 2);
        set (p, keyId (2), 0.0f);
        set (p, ids::shift, 0.0f);
        run (p, 2);
    };
    openStep (*a);
    CHECK (a->view().editStep >= 0);
    press (*a, omega::grind::PanelButton::ratchetUp);
    const auto wrote = a->view();
    CHECK (wrote.step.ratchet == 2);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (run (*b, 40) < 2.0e-3f);
    openStep (*b);
    CHECK (b->view().editStep == wrote.editStep && b->view().step.ratchet == 2);
}

void everyPresetPlays()
{
    for (const auto& preset : factoryPresets())
    {
        auto p = make();
        for (const auto& [id, value] : preset.values)
            set (*p, id, value);
        run (*p, 4);
        press (*p, omega::grind::PanelButton::playStop);
        const float loudest = run (*p, 300);
        CHECK (loudest > 0.03f && loudest < 1.0f);
        if (loudest <= 0.03f || loudest >= 1.0f)
            std::printf ("  %s: %.3f\n", preset.name, (double) loudest);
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
    playStartsAndStops();
    editedPatternsAreSaved();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All Grind processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
