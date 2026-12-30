#include "Plugin/Qg8Processor.h"
#include "Persistence/Qg8State.h"
#include "Plugin/Qg8FactoryPresets.h"
#include "UI/Qg8Editor.h"

namespace omega::qg8
{
namespace
{
const juce::Identifier stateType { "OmegaQg8" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Qg8Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addToggle (layout, runParameterId, "Run", true);
    addChoice (layout, ids::syncSource, "Sync Source", { "Internal", "USB (Song)", "MIDI", "Clock In" }, StepClock::fromSong);
    for (int s = 0; s < numSequencers; ++s)
        addToggle (layout, ids::mutes[s], ("Mute " + juce::String (s + 1)).toRawUTF8(), false);
    for (int s = 0; s < numSequencers; ++s)
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { ids::transposes[s], 1 }, "Transpose " + juce::String (s + 1), -24, 24, 0));
    addCableParameters (layout, Qg8Engine::makePatchBay());
    return layout;
}

Qg8Processor::Qg8Processor() : SequencerProcessor (product, stateType, createLayout())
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

juce::AudioProcessorEditor* Qg8Processor::createEditor() { return new Qg8Editor (*this); }

void Qg8Processor::readPanel()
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

void Qg8Processor::handleMidi (const juce::MidiMessage& m)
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

void Qg8Processor::endBlock()
{
    for (int s = 0; s < numSequencers; ++s)
        for (int row = 0; row < numRows; ++row)
            stepsView[(size_t) (s * numRows + row)].store ((std::int8_t) (engine.isRunning() ? engine.playingStep (s, row) : -1), std::memory_order_relaxed);
    runs.store (engine.isRunning(), std::memory_order_relaxed);
}

// One number that is the same in two devices only while every line of both is on the same step.
std::uint32_t Qg8Processor::stepsInAll() const noexcept
{
    std::uint32_t sum = 0;
    for (const auto& s : stepsView)
        sum = sum * 131u + (std::uint32_t) (s.load (std::memory_order_relaxed) + 1);
    return sum;
}

void Qg8Processor::writeExtraState (juce::ValueTree& state) const { writeProject (state, data); }
void Qg8Processor::readExtraState (const juce::ValueTree& state)
{
    if (readProject (state, data))
        ++loads;
}

const std::vector<omega::FactoryPreset>& Qg8Processor::presetTable() const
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

void Qg8Processor::applyPresetExtras (const omega::FactoryPreset& preset)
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
            data.slot[s] = 0;
            for (auto& place : data.saved[s])
                place = nullptr;
        }
        ++loads;
    }
}
} // namespace omega::qg8
