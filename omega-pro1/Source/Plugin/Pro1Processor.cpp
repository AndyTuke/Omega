#include "Plugin/Pro1Processor.h"
#include "Plugin/Pro1FactoryPresets.h"
#include "UI/Pro1Editor.h"

#include <cstring>

namespace omega::pro1
{
namespace
{
const juce::Identifier stateType { "OmegaPro1" };
const juce::Identifier notesProperty { "notes" };
constexpr int hostStepChoices[] = { 1, 2, 4, 8 };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Pro1Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    for (const auto& s : switchSpecs)
        addChoice (layout, s.id, s.name, { s.off, s.on }, s.initially ? 1 : 0);
    for (const auto& d : destinationSpecs)
        addChoice (layout, d.id, d.name, { "Direct", "Off", "Wheel" }, d.initially);
    addChoice (layout, ids::oscAOctave, "Osc A Octave", { "0", "1", "2", "3" }, 2);
    addChoice (layout, ids::oscBOctave, "Osc B Octave", { "0", "1", "2", "3" }, 2);
    addChoice (layout, ids::bank, "Sequencer", { "Seq 2", "Off", "Seq 1" }, bankOff);
    addChoice (layout, ids::arpeggio, "Arpeggiator", { "Up/Down", "Off", "Up" }, arpOff);
    addToggle (layout, ids::hostSync, "Sync To Host", true);
    addChoice (layout, ids::hostSteps, "Host Steps Per Quarter", { "1", "2", "4", "8" }, 2);
    addCableParameters (layout, Pro1Engine::makePatchBay());
    return layout;
}

Pro1Processor::Pro1Processor() : SynthProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (size_t i = 0; i < switchParameters.size(); ++i)
        switchParameters[i] = parameterPointer (switchSpecs[i].id);
    for (size_t i = 0; i < destinationParameters.size(); ++i)
        destinationParameters[i] = parameterPointer (destinationSpecs[i].id);
    oscAOctave = parameterPointer (ids::oscAOctave);
    oscBOctave = parameterPointer (ids::oscBOctave);
    bank = parameterPointer (ids::bank);
    arpeggio = parameterPointer (ids::arpeggio);
    hostSync = parameterPointer (ids::hostSync);
    hostSteps = parameterPointer (ids::hostSteps);

    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    captureDefaultState();
}

juce::AudioProcessorEditor* Pro1Processor::createEditor() { return new Pro1Editor (*this); }
const std::vector<omega::FactoryPreset>& Pro1Processor::presetTable() const { return factoryPresets(); }

void Pro1Processor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    publishedEdits = ~0u;
}

Settings Pro1Processor::readSettings() const
{
    const auto choice = [] (const std::atomic<float>* p, int last) { return juce::jlimit (0, last, (int) std::lround (p->load())); };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < switchParameters.size(); ++i)
        s.on[i] = switchParameters[i]->load() > 0.5f;
    for (size_t i = 0; i < destinationParameters.size(); ++i)
        s.sources[i] = choice (destinationParameters[i], busWheel);
    s.oscAOctave = choice (oscAOctave, 3);
    s.oscBOctave = choice (oscBOctave, 3);
    s.bank = choice (bank, bank1);
    s.arpeggio = choice (arpeggio, arpUp);
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.hostPulsesPerQuarter = hostStepChoices[choice (hostSteps, 3)];
    return s;
}

void Pro1Processor::readPanel()
{
    exchangeNotes();
    engine.setSettings (readSettings());
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
}

void Pro1Processor::handleMidi (const juce::MidiMessage& m)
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

void Pro1Processor::endBlock()
{
    gateView.store (engine.gateIsOn(), std::memory_order_relaxed);
    stepView.store (engine.playStep(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
}

// Hand loaded notes to the engine and publish the current ones for saving, without ever waiting.
void Pro1Processor::exchangeNotes()
{
    const juce::SpinLock::ScopedTryLockType lock (notesLock);
    if (! lock.isLocked())
        return;
    if (std::exchange (hasIncomingNotes, false))
        engine.setNoteMemory (incomingNotes);
    else if (engine.editCounter() != publishedEdits)
        publishedNotes = engine.noteMemory();
    publishedEdits = engine.editCounter();
}

NoteMemory Pro1Processor::savedNotes() const
{
    const juce::SpinLock::ScopedLockType lock (notesLock);
    return publishedNotes;
}

void Pro1Processor::writeExtraState (juce::ValueTree& state) const
{
    writeRunning (state);
    const auto notes = savedNotes();
    state.setProperty (notesProperty, juce::MemoryBlock (&notes, sizeof (notes)).toBase64Encoding(), nullptr);
}

void Pro1Processor::readExtraState (const juce::ValueTree& state)
{
    readRunning (state);
    juce::MemoryBlock block;
    if (! block.fromBase64Encoding (state.getProperty (notesProperty).toString()) || block.getSize() != sizeof (NoteMemory))
        return; // a foreign state: keep the notes we have

    NoteMemory loaded;
    std::memcpy (&loaded, block.getData(), sizeof (loaded));
    if (loaded.version != 1)
        return;
    const juce::SpinLock::ScopedLockType lock (notesLock);
    incomingNotes = publishedNotes = loaded;
    hasIncomingNotes = true;
}
} // namespace omega::pro1
