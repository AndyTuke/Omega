#include "Plugin/Bq10Processor.h"
#include "Plugin/Bq10FactoryPresets.h"
#include "UI/Bq10Editor.h"

namespace omega::bq10
{
namespace
{
const juce::Identifier stateType { "OmegaBq10" };
enum Button { stepPress, startPress };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Bq10Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    const juce::StringArray volts { "1V", "2V", "5V", "8V (Hz/V)" };
    addChoice (layout, ids::ranges[0], "Channel A Voltage", volts, volts2);
    addChoice (layout, ids::ranges[1], "Channel B Voltage", volts, volts2);
    addChoice (layout, ids::ranges[2], "Channel C Voltage", volts, volts5);
    addChoice (layout, ids::mode, "Sequence Mode", { "A then B back, stepped", "A then B back", "Three channels", "A then B, stepped", "A then B", "A then B, once", "A and B in turn", "Random" }, continuous);
    addChoice (layout, ids::source, "Sync Source", { "Internal", "USB (Song)", "MIDI", "Trig" }, StepClock::fromSong);
    addChoice (layout, ids::divider, "Sync Divider", { "1PPS", "2PPQ", "24PPQ", "48PPQ" }, StepClock::perStep);
    addChoice (layout, ids::triggerLevel, "Trigger Level", { "5V", "10V" }, 1);
    addChoice (layout, ids::processors[0], "Trigger Processor 1", { "Reverse", "Normal" }, 1);
    addChoice (layout, ids::processors[1], "Trigger Processor 2", { "Reverse", "Normal" }, 1);
    addToggle (layout, ids::step, "Step (press)", false);
    addToggle (layout, ids::start, "Start/Stop (press)", false);
    addCableParameters (layout, Bq10Engine::makePatchBay());
    return layout;
}

Bq10Processor::Bq10Processor() : SequencerProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (size_t i = 0; i < rangeParameters.size(); ++i)
        rangeParameters[i] = parameterPointer (ids::ranges[i]);
    for (size_t i = 0; i < processorParameters.size(); ++i)
        processorParameters[i] = parameterPointer (ids::processors[i]);
    mode = parameterPointer (ids::mode);
    source = parameterPointer (ids::source);
    divider = parameterPointer (ids::divider);
    triggerLevel = parameterPointer (ids::triggerLevel);

    stepButton = cacheButton (ids::step); // in Button order, so a press index is the button
    cacheButton (ids::start);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    captureDefaultState();
}

juce::AudioProcessorEditor* Bq10Processor::createEditor() { return new Bq10Editor (*this); }
const std::vector<omega::FactoryPreset>& Bq10Processor::presetTable() const { return factoryPresets(); }

Settings Bq10Processor::readSettings() const
{
    const auto choice = [] (const std::atomic<float>* p, int last) { return juce::jlimit (0, last, (int) std::lround (p->load())); };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < rangeParameters.size(); ++i)
        s.ranges[i] = choice (rangeParameters[i], numRanges - 1);
    for (size_t i = 0; i < processorParameters.size(); ++i)
        s.reversed[i] = choice (processorParameters[i], 1) == 0;
    s.mode = choice (mode, numModes - 1);
    s.source = choice (source, StepClock::fromTrigger);
    s.divider = choice (divider, StepClock::perQuarter48);
    s.triggersAreTen = choice (triggerLevel, 1) == 1;
    s.hasHost = canSyncToHost();
    return s;
}

void Bq10Processor::readPanel()
{
    engine.setSettings (readSettings());
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
    pollPresses ([this] (int button)
    {
        if (button == stepPress)
            engine.pressStep();
        else
            engine.pressStart();
    });
    engine.holdStep (stepButton->load() > 0.5f);
}

omega::StereoSample Bq10Processor::tickEngine() noexcept
{
    engine.tick();
    for (int row = 0; row < 2; ++row)
        playRow ((size_t) row, row + 1, engine.note (row), engine.strike (row));
    return {};
}

void Bq10Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isMidiClock())            engine.midiClockPulse();
    else if (m.isMidiStart())       engine.midiStart();
    else if (m.isMidiContinue())    engine.midiContinue();
    else if (m.isMidiStop())        engine.midiStop();
}

void Bq10Processor::endBlock()
{
    columnView.store (engine.column(), std::memory_order_relaxed);
    rowsView.store ((engine.rowIsOn (0) ? 1 : 0) | (engine.rowIsOn (1) ? 2 : 0) | (engine.rowIsOn (2) ? 4 : 0), std::memory_order_relaxed);
    runs.store (engine.isRunning(), std::memory_order_relaxed);
    clockView.store (engine.clockIsHigh(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
}
} // namespace omega::bq10
