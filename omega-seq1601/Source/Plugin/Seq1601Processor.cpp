#include "Plugin/Seq1601Processor.h"
#include "Plugin/Seq1601FactoryPresets.h"
#include "UI/Seq1601Editor.h"

namespace omega::seq1601
{
namespace
{
const juce::Identifier stateType { "Omega1601" };
enum Button { stepPress, resetPress, startPress };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Seq1601Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, sliderSpecs, numSliders);
    for (int i = 0; i < numSteps; ++i)
        addChoice (layout, ids::gates[i], ("Step " + juce::String (i + 1) + " Gate").toRawUTF8(), { "Bus 3", "Bus 2", "Bus 1" }, bus1);
    addChoice (layout, ids::rows, "Rows", { "16/1", "8/2" }, sixteen);
    addChoice (layout, ids::order, "Order", { "Sequential", "Random" }, 0);
    addChoice (layout, ids::busThree, "Gate Bus 3 Action", { "Reset", "Off", "Skip" }, busOff);
    addChoice (layout, ids::source, "Sync Source", { "Internal", "USB (Song)", "MIDI", "Trig" }, fromSong);
    addChoice (layout, ids::divider, "Sync Divider", { "1PPS", "2PPQ", "24PPQ", "48PPQ" }, perStep);
    addChoice (layout, ids::startMode, "Start Mode", { "Trig", "Gate" }, 0);
    addToggle (layout, ids::step, "Step (press)", false);
    addToggle (layout, ids::reset, "Reset (press)", false);
    addToggle (layout, ids::start, "Start/Stop (press)", false);
    addCableParameters (layout, Seq1601Engine::makePatchBay());
    return layout;
}

Seq1601Processor::Seq1601Processor() : SynthProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < sliderParameters.size(); ++i)
        sliderParameters[i] = parameterPointer (sliderSpecs[i].id);
    for (size_t i = 0; i < gateParameters.size(); ++i)
        gateParameters[i] = parameterPointer (ids::gates[i]);
    rows = parameterPointer (ids::rows);
    order = parameterPointer (ids::order);
    busThree = parameterPointer (ids::busThree);
    source = parameterPointer (ids::source);
    divider = parameterPointer (ids::divider);
    startMode = parameterPointer (ids::startMode);

    // In Button order, so a press index is the button.
    stepButton = cacheButton (ids::step);
    cacheButton (ids::reset);
    startButton = cacheButton (ids::start);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    captureDefaultState();
}

juce::AudioProcessorEditor* Seq1601Processor::createEditor() { return new Seq1601Editor (*this); }
const std::vector<omega::FactoryPreset>& Seq1601Processor::presetTable() const { return factoryPresets(); }

Settings Seq1601Processor::readSettings() const
{
    const auto choice = [] (const std::atomic<float>* p, int last) { return juce::jlimit (0, last, (int) std::lround (p->load())); };
    Settings s;
    for (size_t i = 0; i < sliderParameters.size(); ++i)
        s.sliders[i] = sliderParameters[i]->load();
    for (size_t i = 0; i < gateParameters.size(); ++i)
        s.gates[i] = choice (gateParameters[i], bus1);
    s.rows = choice (rows, 1);
    s.random = choice (order, 1) == 1;
    s.busThree = choice (busThree, busSkips);
    s.source = choice (source, fromTrigger);
    s.divider = choice (divider, perQuarter48);
    s.startIsGate = choice (startMode, 1) == 1;
    s.startHeld = startButton->load() > 0.5f;
    s.hasHost = canSyncToHost();
    return s;
}

void Seq1601Processor::readPanel()
{
    engine.setSettings (readSettings());
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
    pollPresses ([this] (int button)
    {
        if (button == stepPress)
            engine.pressStep();
        else if (button == resetPress)
            engine.pressReset();
        else
            engine.pressStart();
    });
    engine.holdStep (stepButton->load() > 0.5f);
}

omega::StereoSample Seq1601Processor::tickEngine() noexcept
{
    engine.tick();
    for (size_t row = 0; row < sounding.size(); ++row)
    {
        const int note = engine.note ((int) row);
        const auto strike = engine.strike ((int) row);
        if (note == sounding[row] && strike == struck[row])
            continue;
        if (sounding[row] >= 0)
            sendNote ((int) row + 1, sounding[row], false);
        if (note >= 0)
            sendNote ((int) row + 1, note, true);
        sounding[row] = note;
        struck[row] = strike;
    }
    return {};
}

void Seq1601Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isControllerOfType (64))  engine.setPedal (m.getControllerValue() >= 64);
    else if (m.isMidiClock())       engine.midiClockPulse();
    else if (m.isMidiStart())       engine.midiStart();
    else if (m.isMidiContinue())    engine.midiContinue();
    else if (m.isMidiStop())        engine.midiStop();
}

void Seq1601Processor::endBlock()
{
    for (size_t row = 0; row < places.size(); ++row)
        places[row].store (engine.position ((int) row), std::memory_order_relaxed);
    runs.store (engine.isRunning(), std::memory_order_relaxed);
    clockView.store (engine.clockIsHigh(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
}
} // namespace omega::seq1601
