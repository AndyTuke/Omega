#include "Plugin/Mc202Processor.h"
#include "Plugin/Mc202FactoryPresets.h"
#include "UI/Mc202Editor.h"

namespace omega::mc202
{
namespace
{
const juce::Identifier stateType { "OmegaMc202" };
const juce::Identifier notesProperty { "notes" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Mc202Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    for (const auto& c : choiceSpecs)
    {
        juce::StringArray labels;
        for (int i = 0; i < c.count; ++i)
            labels.add (c.labels[i]);
        addChoice (layout, c.id, c.name, labels, c.initially);
    }
    addToggle (layout, hostSyncId, "Sync To Host", true);
    addCableParameters (layout, Mc202Engine::makePatchBay());
    return layout;
}

Mc202Processor::Mc202Processor() : SynthProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        choiceParameters[i] = parameterPointer (choiceSpecs[i].id);
    hostSync = parameterPointer (hostSyncId);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    notes.startWith (engine.memory());
    publish();
    captureDefaultState();
}

juce::AudioProcessorEditor* Mc202Processor::createEditor() { return new Mc202Editor (*this); }
const std::vector<omega::FactoryPreset>& Mc202Processor::presetTable() const { return factoryPresets(); }

void Mc202Processor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    notes.prepare();
    noteOut = -1;
}

Settings Mc202Processor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        s.choices[i] = juce::jlimit (0, choiceSpecs[i].count - 1, (int) std::lround (choiceParameters[i]->load()));
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    return s;
}

void Mc202Processor::readPanel()
{
    notes.exchange ([this] (const Memory& loaded) { engine.setMemory (loaded); }, [this]() -> const Memory& { return engine.memory(); }, [this] { return engine.editCounter(); });
    engine.setSettings (readSettings());
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
    KeyMove k;
    while (keysMoved.pop (k))
        k.down ? engine.pressKey ((Key) k.key, k.together) : engine.releaseKey ((Key) k.key);
}

// The channel the voice does not play also goes to the host, a tied note over the one before it, as a player would.
omega::StereoSample Mc202Processor::tickEngine() noexcept
{
    const float v = engine.tick();
    if (const int now = engine.otherNote(); now != noteOut)
    {
        if (now >= 0)
            sendNote (notesOutChannel, now, true, engine.otherIsAccented() ? 127 : 100);
        if (noteOut >= 0)
            sendNote (notesOutChannel, noteOut, false);
        noteOut = now;
    }
    return { v, v };
}

void Mc202Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isMidiClock())                   engine.midiClockPulse();
    else if (m.isMidiStart())                   engine.midiStart();
    else if (m.isMidiContinue())                engine.midiContinue();
    else if (m.isMidiStop())                    engine.midiStop();
}

void Mc202Processor::endBlock()
{
    publish();
    publishRunning (engine.isSwitchedOn());
}

void Mc202Processor::publish() noexcept
{
    const auto d = engine.display();
    std::uint64_t v = 0;
    for (size_t i = 0; i < d.text.size(); ++i)
        v |= (std::uint64_t) (std::uint8_t) d.text[i] << (8 * i);
    const bool marks[] = { d.cycle, d.slides, d.accented, d.shifted, engine.startLampIsLit(), engine.lfoIsUp() };
    for (size_t i = 0; i < std::size (marks); ++i)
        v |= (std::uint64_t) (marks[i] ? 1 : 0) << (42 + i);
    v |= (std::uint64_t) d.mode << 40;
    v |= (std::uint64_t) ((engine.playingNote() + 1) & 0xfff) << 48;
    view.store (v, std::memory_order_relaxed);
}

Display5 Mc202Processor::display() const noexcept
{
    const auto v = view.load (std::memory_order_relaxed);
    Display5 d;
    for (size_t i = 0; i < d.text.size(); ++i)
        d.text[i] = (char) (v >> (8 * i) & 0xff);
    const auto bit = [v] (int i) { return (v >> i & 1) != 0; };
    d.mode = (Mode) (v >> 40 & 3);
    d.cycle = bit (42);
    d.slides = bit (43);
    d.accented = bit (44);
    d.shifted = bit (45);
    return d;
}

void Mc202Processor::writeExtraState (juce::ValueTree& state) const
{
    writeRunning (state);
    notes.write (state, notesProperty);
}

void Mc202Processor::readExtraState (const juce::ValueTree& state)
{
    readRunning (state);
    notes.read (state, notesProperty, [] (Memory& loaded) { return loaded.repair(); });
}
} // namespace omega::mc202
