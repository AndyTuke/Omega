// Unit tests for the SY-1 driven as a host drives it. Run by CTest.

#include "Plugin/Sy1FactoryPresets.h"
#include "Plugin/Sy1Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <algorithm>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::sy1;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (Sy1Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float run (Sy1Processor& p, std::initializer_list<juce::MidiMessage> messages = {})
{
    juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    for (const auto& m : messages)
        midi.addEvent (m, 0);
    p.processBlock (b, midi);
    return b.getMagnitude (0, block);
}

float loudest (Sy1Processor& p, int blocks)
{
    float most = 0.0f;
    for (int i = 0; i < blocks; ++i)
        most = std::max (most, run (p));
    return most;
}

juce::MidiMessage note (int number, int channel = 1) { return juce::MidiMessage::noteOn (channel, number, (juce::uint8) 100); }

std::unique_ptr<Sy1Processor> make()
{
    auto p = std::make_unique<Sy1Processor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

void notesStrikeTheirChannel()
{
    auto p = make();
    CHECK (loudest (*p, 20) < 1.0e-4f);
    run (*p, { note (36) });
    CHECK (p->isSounding (0) && ! p->isSounding (1));
    loudest (*p, 300);
    CHECK (! p->isSounding (0));
    run (*p, { note (38) });
    CHECK (! p->isSounding (0) && p->isSounding (1));
    loudest (*p, 300);

    set (*p, "midiNotes", 1.0f);
    run (*p, { note (38) }); // with pitch, the MIDI channel says which
    CHECK (p->isSounding (0) && ! p->isSounding (1));
    loudest (*p, 300);
    run (*p, { note (36, 2) });
    CHECK (! p->isSounding (0) && p->isSounding (1));
}

// Controller 80 at its least makes channel 1 shorter than at its middle.
void aControllerMovesTheDecay()
{
    const auto lengthAt = [] (int value)
    {
        auto p = make();
        run (*p, { juce::MidiMessage::controllerEvent (1, 80, value) });
        run (*p, { note (36) });
        int blocks = 1;
        while (blocks < 1000 && p->isSounding (0))
        {
            run (*p);
            ++blocks;
        }
        return blocks;
    };
    const int least = lengthAt (0), middle = lengthAt (64), most = lengthAt (127);
    CHECK (least * 2 < middle && middle * 2 < most && most < 1000);
}

// TRIG strikes once per press, and a project saved with it held loads silent.
void trigIsAPress()
{
    auto p = make();
    set (*p, "ch.1.trig", 1.0f);
    CHECK (loudest (*p, 4) > 0.05f);
    CHECK (loudest (*p, 300) > 0.0f);
    CHECK (loudest (*p, 20) < 1.0e-3f);
    juce::MemoryBlock saved;
    p->getStateInformation (saved);
    auto q = std::make_unique<Sy1Processor>();
    q->setStateInformation (saved.getData(), (int) saved.getSize());
    q->prepareToPlay (rate, block);
    CHECK (loudest (*q, 50) < 1.0e-3f);
}

void everythingIsSaved()
{
    auto a = make();
    for (auto* parameter : a->getParameters())
        if (! parameter->getName (64).contains ("press"))
            parameter->setValueNotifyingHost (0.8f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);
    auto b = std::make_unique<Sy1Processor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    for (int i = 0; i < a->getParameters().size(); ++i)
        CHECK (std::abs (a->getParameters()[i]->getValue() - b->getParameters()[i]->getValue()) < 1.0e-5f);
}

void everyPresetSoundsOnBothChannels()
{
    for (const auto& preset : factoryPresets())
    {
        auto p = make();
        for (const auto& [id, value] : preset.values)
            set (*p, id, value);
        const float before = loudest (*p, 40);
        float heard[numChannels] {};
        for (int c = 0; c < numChannels; ++c)
        {
            heard[c] = std::max (run (*p, { note (c == 0 ? 36 : 38) }), loudest (*p, 40));
            loudest (*p, 500);
        }
        const bool right = before < 1.0e-3f && std::min (heard[0], heard[1]) > 0.02f && std::max (heard[0], heard[1]) < 1.0f;
        CHECK (right);
        if (! right)
            std::printf ("  %s: %.4f before, %.3f and %.3f struck\n", preset.name, (double) before, (double) heard[0], (double) heard[1]);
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
    notesStrikeTheirChannel();
    aControllerMovesTheDecay();
    trigIsAPress();
    everythingIsSaved();
    everyPresetSoundsOnBothChannels();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All SY-1 processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
