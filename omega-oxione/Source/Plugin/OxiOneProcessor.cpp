#include "Plugin/OxiOneProcessor.h"
#include "Persistence/OxiOneState.h"
#include "Plugin/OxiOneFactoryPresets.h"
#include "UI/OxiOneEditor.h"

#include <algorithm>

namespace omega::oxione
{
namespace
{
const juce::Identifier stateType { "OmegaOxiOne" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout OxiOneProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addToggle (layout, runParameterId, "Run", true);
    addChoice (layout, ids::syncSource, "Sync Source", { "Internal", "USB (Song)", "MIDI", "Clock In" }, StepClock::fromSong);
    for (int s = 0; s < numSequencers; ++s)
        addToggle (layout, ids::mutes[s], ("Mute " + juce::String (s + 1)).toRawUTF8(), false);
    for (int s = 0; s < numSequencers; ++s)
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { ids::transposes[s], 1 }, "Transpose " + juce::String (s + 1), -24, 24, 0));
    addCableParameters (layout, OxiOneEngine::makePatchBay());
    return layout;
}

OxiOneProcessor::OxiOneProcessor() : SequencerProcessor (product, stateType, createLayout())
{
    tempoValue = parameterPointer (knobSpecs[tempo].id);
    run = parameterPointer (runParameterId);
    source = parameterPointer (ids::syncSource);
    for (size_t s = 0; s < numSequencers; ++s)
    {
        muteValues[s] = parameterPointer (ids::mutes[s]);
        transposeValues[s] = parameterPointer (ids::transposes[s]);
    }
    for (auto& s : stepsView)
        s = -1;
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* OxiOneProcessor::createEditor() { return new OxiOneEditor (*this); }

void OxiOneProcessor::readPanel()
{
    Settings s;
    s.tempo = tempoValue->load();
    s.source = juce::jlimit (0, (int) StepClock::fromTrigger, (int) std::lround (source->load()));
    s.hasHost = canSyncToHost();
    for (size_t i = 0; i < numSequencers; ++i)
    {
        s.muted[i] = muteValues[i]->load() > 0.5f;
        s.transpose[i] = (int) std::lround (transposeValues[i]->load());
    }
    applyCables (engine.patchBay());
    engine.beginBlock (s);
    bpm.store (s.source == StepClock::fromSong && s.hasHost ? hostTempo : s.tempo, std::memory_order_relaxed);
    engine.setRunning (mayRun (run->load() > 0.5f, engine.isMidiClockActive()), true);
}

void OxiOneProcessor::handleMidi (const juce::MidiMessage& m)
{
    const int s = data.selected & 7, row = data.selectedRow & 7;
    if (m.isMidiClock())                              engine.midiClockPulse();
    else if (m.isMidiStart())                         engine.midiStart();
    else if (m.isMidiContinue())                      engine.midiContinue();
    else if (m.isMidiStop())                          engine.midiStop();
    else if (m.isAllNotesOff() || m.isAllSoundOff())  engine.allNotesOff();
    else if (m.isNoteOn())                            engine.keyDown (s, row, m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                           engine.keyUp (s, row, m.getNoteNumber());
}

void OxiOneProcessor::controllerChanged (int channel, int what, int value)
{
    sendControl (what == send::bend ? juce::MidiMessage::pitchWheel (channel, value)
              : what == send::pressure ? juce::MidiMessage::channelPressureChange (channel, value)
                                       : juce::MidiMessage::controllerEvent (channel, what - send::firstController, value));
}

void OxiOneProcessor::programChanged (int channel, int bank, int program)
{
    if (bank >= 0)
    {
        sendControl (juce::MidiMessage::controllerEvent (channel, 0, 0));
        sendControl (juce::MidiMessage::controllerEvent (channel, 32, bank));
    }
    if (program >= 0)
        sendControl (juce::MidiMessage::programChange (channel, program));
}

void OxiOneProcessor::endBlock()
{
    for (int s = 0; s < numSequencers; ++s)
        for (int row = 0; row < numRows; ++row)
            stepsView[(size_t) (s * numRows + row)].store ((std::int8_t) (engine.isRunning() ? engine.playingStep (s, row) : -1), std::memory_order_relaxed);
    runs.store (engine.isRunning(), std::memory_order_relaxed);
}

// One number that is the same in two devices only while every line of both is on the same step.
std::uint32_t OxiOneProcessor::stepsInAll() const noexcept
{
    std::uint32_t sum = 0;
    for (const auto& s : stepsView)
        sum = sum * 131u + (std::uint32_t) (s.load (std::memory_order_relaxed) + 1);
    return sum;
}

void OxiOneProcessor::writeExtraState (juce::ValueTree& state) const { writeProject (state, data); }
void OxiOneProcessor::readExtraState (const juce::ValueTree& state)
{
    if (readProject (state, data))
        ++loads;
}

const std::vector<omega::FactoryPreset>& OxiOneProcessor::presetTable() const
{
    static const auto table = []
    {
        std::vector<omega::FactoryPreset> all;
        for (const auto& p : gridPresets())
            all.push_back ({ p.name, { { knobSpecs[tempo].id, p.tempo } }, {} });
        return all;
    }();
    return table;
}

void OxiOneProcessor::applyPresetExtras (const omega::FactoryPreset& preset)
{
    for (const auto& p : gridPresets())
    {
        if (juce::String (p.name) != preset.name)
            continue;
        const auto fresh = std::make_unique<std::array<Pattern, numSequencers>>();
        for (int s = 0; s < numSequencers; ++s)
            Project::setUp ((*fresh)[(size_t) s], s);
        p.fill (*fresh);
        const std::lock_guard guard (data.lock);
        for (size_t s = 0; s < numSequencers; ++s)
        {
            data.playing.put (s, std::make_unique<Pattern> ((*fresh)[s]));
            // What was saved stays. SAVE goes to the first empty place, so it does not write over any of it.
            const auto& places = data.saved[s];
            const auto empty = std::find (places.begin(), places.end(), nullptr);
            if (empty != places.end())
                data.slot[s] = (std::uint8_t) (empty - places.begin());
        }
        data.songIsArmed = false;
        data.groove = 0;
        data.letGo();
        data.refreshSong();
        ++loads;
    }
}
} // namespace omega::oxione
