#include "Plugin/MonoPolyProcessor.h"
#include "Plugin/MonoPolyFactoryPresets.h"
#include "UI/MonoPolyEditor.h"

namespace omega::monopoly
{
namespace
{
const juce::Identifier stateType { "OmegaMonoPoly" };
const juce::Identifier chordProperty { "chord" };
constexpr int hostStepChoices[] = { 1, 2, 4, 8 };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout MonoPolyProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    for (const auto& c : choiceSpecs)
        addChoice (layout, c.id, c.name, juce::StringArray (c.labels, c.count), c.initially);
    addToggle (layout, ids::hostSync, "Sync To Host", true);
    addChoice (layout, ids::hostSteps, "Host Steps Per Quarter", { "1", "2", "4", "8" }, 2);
    addCableParameters (layout, MonoPolyEngine::makePatchBay());
    return layout;
}

MonoPolyProcessor::MonoPolyProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        choiceParameters[i] = parameterPointer (choiceSpecs[i].id);
    hostSync = parameterPointer (ids::hostSync);
    hostSteps = parameterPointer (ids::hostSteps);
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* MonoPolyProcessor::createEditor() { return new MonoPolyEditor (*this); }
const std::vector<omega::FactoryPreset>& MonoPolyProcessor::presetTable() const { return factoryPresets(); }

void MonoPolyProcessor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        s.choices[i] = juce::jlimit (0, choiceSpecs[i].count - 1, (int) std::lround (choiceParameters[i]->load()));
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.hostPulsesPerQuarter = hostStepChoices[juce::jlimit (0, 3, (int) std::lround (hostSteps->load()))];
    engine.setSettings (s);
    applyCables (engine.patchBay());
    if (const auto waiting = chordWaiting.exchange (0); waiting != 0) // after the settings, which can make a chord of held keys
        engine.setChord (Chord::unpacked (waiting));
}

void MonoPolyProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isControllerOfType (1))          engine.setModWheel ((float) m.getControllerValue() / 127.0f);
    else if (m.isMidiClock())                   engine.midiClockPulse();
    else if (m.isMidiStart())                   engine.midiStart();
    else if (m.isMidiContinue())                engine.midiContinue();
    else if (m.isMidiStop())                    engine.midiStop();
}

void MonoPolyProcessor::endBlock()
{
    std::uint32_t now = (engine.mg1IsHigh() ? mg1Light : 0) | (engine.mg2IsHigh() ? mg2Light : 0);
    for (int v = 0; v < numVcos; ++v)
        now |= engine.vcoIsOn (v) ? 1u << v : 0u;
    lightsView.store (now, std::memory_order_relaxed);
    if (chordWaiting.load (std::memory_order_relaxed) == 0)
        chordView.store (engine.chord().packed(), std::memory_order_relaxed);
}

void MonoPolyProcessor::offer (const Chord& c) noexcept
{
    chordView.store (c.packed(), std::memory_order_relaxed);
    chordWaiting.store (c.packed());
}

void MonoPolyProcessor::writeExtraState (juce::ValueTree& state) const { state.setProperty (chordProperty, (juce::int64) chord().packed(), nullptr); }

void MonoPolyProcessor::readExtraState (const juce::ValueTree& state)
{
    if (const auto saved = (std::uint32_t) (juce::int64) state.getProperty (chordProperty, 0); saved != 0)
        offer (Chord::unpacked (saved));
}
} // namespace omega::monopoly
