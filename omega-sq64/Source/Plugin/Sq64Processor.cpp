#include "Plugin/Sq64Processor.h"
#include "Persistence/Sq64State.h"
#include "Plugin/Sq64FactoryPresets.h"
#include "UI/Sq64Editor.h"

namespace omega::sq64
{
namespace
{
const juce::Identifier stateType { "OmegaSq64" }, slotId { "slot" }, currentId { "current" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Sq64Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numParams);
    addToggle (layout, runParameterId, "Run", true);
    addChoice (layout, ids::syncSource, "Sync Source", { "Internal", "USB (Song)", "MIDI", "Sync In" }, StepClock::fromSong);
    for (int line = 0; line < numLines; ++line)
        addToggle (layout, ids::mutes[line], ("Mute " + juce::String (ids::mutes[line]).substring (4)).toRawUTF8(), false);
    addCableParameters (layout, Sq64Engine::makePatchBay());
    return layout;
}

Sq64Processor::Sq64Processor() : SequencerProcessor (product, stateType, createLayout())
{
    tempoValue = parameterPointer (knobSpecs[tempo].id);
    swingValue = parameterPointer (knobSpecs[swing].id);
    run = parameterPointer (runParameterId);
    source = parameterPointer (ids::syncSource);
    for (size_t line = 0; line < numLines; ++line)
        muteValues[line] = parameterPointer (ids::mutes[line]);
    // As it is new: a project of our own under each of the first pads, and an empty one to begin with, next to them.
    int slot = 0;
    for (const auto& p : songPresets())
        if (p.fill)
            saved[(size_t) slot++] = treeOf (*p.make());
    current = slot;
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
    startTimerHz (20);
}

Sq64Processor::~Sq64Processor() { stopTimer(); }

juce::AudioProcessorEditor* Sq64Processor::createEditor() { return new Sq64Editor (*this); }

// ---- The audio thread

void Sq64Processor::readPanel()
{
    Settings s;
    s.tempo = tempoValue->load();
    s.swing = swingValue->load() * 100.0;
    s.source = juce::jlimit (0, (int) StepClock::fromTrigger, (int) std::lround (source->load()));
    s.hasHost = canSyncToHost();
    for (size_t i = 0; i < numLines; ++i)
        s.muted[i] = muteValues[i]->load() > 0.5f;
    applyCables (engine.patchBay());
    engine.beginBlock (s);
    bpm.store (s.source == StepClock::fromSong && s.hasHost ? hostTempo : s.tempo, std::memory_order_relaxed);
    engine.setRunning (mayRun (run->load() > 0.5f, engine.isMidiClockActive()), true);
}

omega::StereoSample Sq64Processor::tickEngine() noexcept
{
    if (programToSend.load (std::memory_order_relaxed) >= 0)
        if (const int program = programToSend.exchange (-1, std::memory_order_relaxed), channel = data.globals.sendsProgram; program >= 0 && channel > 0)
            sendControl (juce::MidiMessage::programChange (channel, program));
    engine.tick();
    for (int i = 0; i < numLights; ++i) // a trigger is shorter than a block
        brightest[(size_t) i] = std::max (brightest[(size_t) i], std::fabs (engine.patchBay().readOutput (i)));
    return {};
}

void Sq64Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isMidiClock())                              engine.midiClockPulse();
    else if (m.isMidiStart())                         engine.midiStart();
    else if (m.isMidiContinue())                      engine.midiContinue();
    else if (m.isMidiStop())                          engine.midiStop();
    else if (m.isAllNotesOff() || m.isAllSoundOff())  engine.allNotesOff();
    else if (m.isNoteOnOrOff())                       engine.midiNote (m.getChannel(), m.getNoteNumber(), m.isNoteOn() ? m.getVelocity() : 0);
    else if (m.isProgramChange() && m.getProgramChangeNumber() < numProjects)
        if (const int from = data.globals.programFrom; from == 0 || from == m.getChannel())
            askedFor.store (m.getProgramChangeNumber(), std::memory_order_relaxed);
}

void Sq64Processor::endBlock()
{
    for (size_t i = 0; i < brightest.size(); ++i)
    {
        const float now = std::min (1.0f, std::exchange (brightest[i], 0.0f) * 0.2f); // five volts is as bright as it gets
        if (now > lights[i].load (std::memory_order_relaxed))
            lights[i].store (now, std::memory_order_relaxed);
    }
    engine.tellPanel();
    runs.store (engine.isRunning(), std::memory_order_relaxed);
}

// One number that is the same in two devices only while every line of both is on the same step.
std::uint32_t Sq64Processor::stepsInAll() const noexcept
{
    std::uint32_t sum = 0;
    for (const auto& s : data.stepOn)
        sum = sum * 131u + (std::uint32_t) (s + 1);
    return sum;
}

// ---- The projects

void Sq64Processor::timerCallback()
{
    if (const int slot = askedFor.exchange (-1, std::memory_order_relaxed); slot >= 0 && hasProject (slot))
        loadProject (slot);
}

bool Sq64Processor::hasProject (int slot) const
{
    const std::lock_guard guard (data.lock);
    return juce::isPositiveAndBelow (slot, numProjects) && saved[(size_t) slot].isValid();
}

juce::String Sq64Processor::projectName (int slot) const
{
    if (! juce::isPositiveAndBelow (slot, numProjects))
        return {};
    const std::lock_guard guard (data.lock);
    const auto name = nameIn (saved[(size_t) slot]);
    juce::String text;
    for (int i = 0; name != 0 && i < Name::size; ++i)
        text << juce::String::charToString ((juce::juce_wchar) Name::letter (name, i));
    return text.trimEnd();
}

void Sq64Processor::play (std::unique_ptr<Content> fresh, bool atOnce)
{
    const std::lock_guard guard (data.lock);
    data.letGo();
    if (atOnce || ! isRunning())
        data.shelf.put (0, std::move (fresh));
    else
        data.shelf.launch (0, std::move (fresh));
    ++loads;
}

void Sq64Processor::loadProject (int slot)
{
    {
        const std::lock_guard guard (data.lock);
        if (! hasProject (slot))
            return;
        play (contentFrom (saved[(size_t) slot]), false);
    }
    current = slot;
    programToSend = slot;
    projectEdited();
}

void Sq64Processor::saveProject (int slot)
{
    if (! juce::isPositiveAndBelow (slot, numProjects))
        return;
    {
        const std::lock_guard guard (data.lock);
        saved[(size_t) slot] = treeOf (data.content());
    }
    current = slot;
    projectEdited();
}

void Sq64Processor::clearProject (int slot)
{
    if (slot < 0)
        play (std::make_unique<Content>(), true);
    else if (slot < numProjects)
    {
        const std::lock_guard guard (data.lock);
        saved[(size_t) slot] = {};
    }
    projectEdited();
}

// The project being played goes with the sound; the saved ones and GLOBAL are the player's own, and a preset leaves them.
void Sq64Processor::writeExtraState (juce::ValueTree& state) const
{
    const std::lock_guard guard (data.lock);
    for (const auto& type : { projectTree, deviceTree })
        while (state.getChildWithName (type).isValid())
            state.removeChild (state.getChildWithName (type), nullptr);
    state.appendChild (treeOf (data.content()), nullptr);
    juce::ValueTree device (deviceTree);
    writeGlobals (device, data);
    device.setProperty (currentId, current.load(), nullptr);
    for (int slot = 0; slot < numProjects; ++slot)
        if (saved[(size_t) slot].isValid())
            device.appendChild (saved[(size_t) slot].createCopy().setProperty (slotId, slot, nullptr), nullptr);
    state.appendChild (device, nullptr);
}

void Sq64Processor::readExtraState (const juce::ValueTree& state)
{
    if (const auto tree = state.getChildWithName (projectTree); tree.isValid())
        play (contentFrom (tree), true);
    if (const auto device = state.getChildWithName (deviceTree); device.isValid())
    {
        const std::lock_guard guard (data.lock);
        readGlobals (device, data);
        current = juce::jlimit (0, numProjects - 1, (int) device[currentId]);
        saved = {};
        for (const auto child : device)
            if (const int slot = child.getProperty (slotId, -1); child.hasType (projectTree) && juce::isPositiveAndBelow (slot, numProjects))
                saved[(size_t) slot] = treeOf (*contentFrom (child)); // so that what is kept has been checked
    }
}

const std::vector<omega::FactoryPreset>& Sq64Processor::presetTable() const
{
    static const auto table = []
    {
        std::vector<omega::FactoryPreset> all;
        for (const auto& p : songPresets())
            all.push_back ({ p.name, { { knobSpecs[tempo].id, p.tempo }, { knobSpecs[swing].id, p.swing * 0.01f } }, {} });
        return all;
    }();
    return table;
}

void Sq64Processor::applyPresetExtras (const omega::FactoryPreset& preset)
{
    for (const auto& p : songPresets())
        if (juce::String (p.name) == preset.name)
            play (p.make(), true);
}
} // namespace omega::sq64
