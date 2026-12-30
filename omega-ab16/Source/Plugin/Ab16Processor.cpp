#include "Plugin/Ab16Processor.h"
#include "Plugin/Ab16FactoryPresets.h"
#include "UI/Ab16Editor.h"

namespace omega::ab16
{
namespace
{
const juce::Identifier stateType { "OmegaAb16" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Ab16Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    constexpr const char* switches[ids::numStepSwitches] = { "Gate ", "Active Step ", "Slide " };
    for (int which = 0; which < ids::numStepSwitches; ++which)
        for (int step = 0; step < stepCount; ++step)
        {
            const auto* id = ids::stepSwitches[which][step];
            addToggle (layout, id, (switches[which] + juce::String (id).getLastCharacters (2)).toRawUTF8(), which != ids::slide);
        }
    const auto whole = [&layout] (const char* id, const juce::String& name, int from, int to, int initially)
    {
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, from, to, initially));
    };
    for (int row = 0; row < numRows; ++row)
    {
        const juce::String cv = row == 0 ? "CV A " : "CV B ";
        addChoice (layout, ids::ranges[row], (cv + "Range").toRawUTF8(), { "1V", "2V", "5V", "8V (Hz/V)" }, volts2);
        addChoice (layout, ids::behaviours[row], (cv + "Behavior").toRawUTF8(), { "Linear", "Minor", "Major", "Chroma", "Custom 1", "Custom 2", "Custom 3", "Custom 4" }, chroma);
        whole (ids::transpose[row], cv + "Transpose", -12, 11, 0);
    }
    for (int i = 0; i < numCustomScales; ++i)
        whole (ids::scales[i], "Custom Scale " + juce::String (i + 1), 0, 4095, (int) ownScales[(size_t) i]);
    addChoice (layout, ids::mode, "Sequencer Mode", { "A and B in turn", "A then B", "Both, there and back", "Both", "A, B sets duty", "A, B sets slide", "A random, B sets duty", "All random" }, parallel);
    addChoice (layout, ids::speeds, "Step Length", { "1/4, Sync x2", "1/8, Sync x2", "1/16, Sync x2", "1/4, Sync x1", "1/8, Sync x1", "1/16, Sync x1" }, numSpeeds - 1);
    addChoice (layout, ids::gatePolarity, "Gate Polarity", { "-", "+" }, 1);
    addChoice (layout, ids::syncPolarity, "Sync Polarity", { "-", "+" }, 1);
    addChoice (layout, ids::tempoSource, "Tempo Source", { "Internal", "Auto" }, 1);
    addToggle (layout, ids::sendNotes, "MIDI Notes", true);
    addToggle (layout, ids::midiTransport, "MIDI Start/Stop", true);
    whole (ids::channel, "MIDI Channel", 1, 16, 1);
    addToggle (layout, ids::start, "Play/Stop (press)", false);
    whole (ids::jump, "Step Jump", 0, stepCount, 0); // 0: no key is down
    addCableParameters (layout, Ab16Engine::makePatchBay());
    return layout;
}

Ab16Processor::Ab16Processor() : SequencerProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (int which = 0; which < ids::numStepSwitches; ++which)
        for (int step = 0; step < stepCount; ++step)
            stepParameters[(size_t) which][(size_t) step] = parameterPointer (ids::stepSwitches[which][step]);
    for (size_t row = 0; row < numRows; ++row)
    {
        rangeParameters[row] = parameterPointer (ids::ranges[row]);
        behaviourParameters[row] = parameterPointer (ids::behaviours[row]);
        transposeParameters[row] = parameterPointer (ids::transpose[row]);
    }
    for (size_t i = 0; i < scaleParameters.size(); ++i)
        scaleParameters[i] = parameterPointer (ids::scales[i]);
    mode = parameterPointer (ids::mode);
    speeds = parameterPointer (ids::speeds);
    gatePolarity = parameterPointer (ids::gatePolarity);
    syncPolarity = parameterPointer (ids::syncPolarity);
    tempoSource = parameterPointer (ids::tempoSource);
    sendNotes = parameterPointer (ids::sendNotes);
    midiTransport = parameterPointer (ids::midiTransport);
    channel = parameterPointer (ids::channel);
    jump = parameterPointer (ids::jump);

    cacheButton (ids::start);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    captureDefaultState();
}

juce::AudioProcessorEditor* Ab16Processor::createEditor() { return new Ab16Editor (*this); }
const std::vector<omega::FactoryPreset>& Ab16Processor::presetTable() const { return factoryPresets(); }

Settings Ab16Processor::readSettings() const
{
    const auto choice = [] (Value p, int last, int first = 0) { return juce::jlimit (first, last, (int) std::lround (p->load())); };
    const auto mask = [this] (ids::StepSwitch which)
    {
        unsigned on = 0;
        for (size_t step = 0; step < stepCount; ++step)
            on |= stepParameters[(size_t) which][step]->load() > 0.5f ? 1u << step : 0u;
        return on;
    };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.gates = mask (ids::gate);
    s.active = mask (ids::active);
    s.slides = mask (ids::slide);
    for (size_t row = 0; row < numRows; ++row)
    {
        s.ranges[row] = choice (rangeParameters[row], numRanges - 1);
        s.behaviours[row] = choice (behaviourParameters[row], numBehaviours - 1);
        s.transpose[row] = choice (transposeParameters[row], 11, -12);
    }
    for (size_t i = 0; i < scaleParameters.size(); ++i)
        s.scales[i] = (unsigned) choice (scaleParameters[i], 4095);
    s.mode = choice (mode, numModes - 1);
    s.speeds = choice (speeds, numSpeeds - 1);
    s.gateIsPositive = choice (gatePolarity, 1) == 1;
    s.syncIsPositive = choice (syncPolarity, 1) == 1;
    s.tempoFromSong = choice (tempoSource, 1) == 1;
    s.hasHost = canSyncToHost();
    return s;
}

void Ab16Processor::readPanel()
{
    channelNow = juce::jlimit (1, 16, (int) std::lround (channel->load()));
    sendsNotes = sendNotes->load() > 0.5f;
    followsTransport = midiTransport->load() > 0.5f;
    applyCables (engine.patchBay());
    engine.setSettings (readSettings());
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    pollPresses ([this] (int) { engine.pressStart(); });

    const int down = juce::jlimit (0, stepCount, (int) std::lround (jump->load()));
    if (const int was = std::exchange (jumpWas, down); was >= 0 && was != down)
        down > 0 ? engine.jumpTo (down - 1) : engine.releaseStep();
}

omega::StereoSample Ab16Processor::tickEngine() noexcept
{
    engine.tick();
    for (int row = 0; row < numRows; ++row)
        playRow ((size_t) row, channelOf (row), sendsNotes ? engine.note (row) : -1, engine.strike (row));
    return {};
}

void Ab16Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isMidiClock())                              engine.midiClockPulse();
    else if (m.isMidiStart() && followsTransport)     engine.midiStart();
    else if (m.isMidiContinue() && followsTransport)  engine.midiContinue();
    else if (m.isMidiStop() && followsTransport)      engine.midiStop();
    else if (m.isAllNotesOff() || m.isAllSoundOff())  engine.allNotesOff();
    else if (m.isNoteOnOrOff() && sendsNotes)
        for (int row = 0; row < numRows; ++row)
            if (m.getChannel() == channelOf (row))
                m.isNoteOn() ? engine.noteOn (row, m.getNoteNumber()) : engine.noteOff (row, m.getNoteNumber());
}

void Ab16Processor::endBlock()
{
    stepsView.store (engine.litSteps(), std::memory_order_relaxed);
    runs.store (engine.isRunning(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
}
} // namespace omega::ab16
