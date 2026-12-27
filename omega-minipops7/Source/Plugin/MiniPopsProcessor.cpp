#include "Plugin/MiniPopsProcessor.h"
#include "Plugin/MiniPopsFactoryPresets.h"
#include "UI/MiniPopsEditor.h"

#include <Persistence/DrumPatternState.h>

namespace omega::minipops7
{
namespace
{
const juce::Identifier stateType { "OmegaMiniPops7" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout MiniPopsProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    juce::StringArray names, patterns;
    for (const auto& i : instruments)
        names.add (i.name);
    for (int i = 0; i < numPatterns; ++i)
        patterns.add (patternName (i));
    addChoice (layout, "instrument", "Instrument", names, 0);
    addChoice (layout, "variant", "Drum Variant", { "1", "2" }, 0);
    addChoice (layout, "distortionOn", "Distortion Switch", { "Off", "On" }, 0);
    addChoice (layout, "mode", "Mode", { "Pattern Play", "Pattern Write" }, 1);
    addChoice (layout, "pattern", "Pattern", patterns, 0);
    addToggle (layout, "run", "Start / Stop", false);
    addChoice (layout, "sync", "Sync", { "Internal", "MIDI", "USB", "Trigger" }, syncMidi);
    addChoice (layout, "syncRate", "Sync In Rate", { "1 a step", "2 a quarter", "24 a quarter", "48 a quarter" }, 0);
    addToggle (layout, "btnTap", "Tap (press)", false);

    addCableParameters (layout, MiniPopsEngine::makePatchBay());
    return layout;
}

MiniPopsProcessor::MiniPopsProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));
    instrument = parameterPointer ("instrument");
    variant = parameterPointer ("variant");
    distortionOn = parameterPointer ("distortionOn");
    mode = parameterPointer ("mode");
    patternChoice = parameterPointer ("pattern");
    run = parameterPointer ("run");
    sync = parameterPointer ("sync");
    syncRate = parameterPointer ("syncRate");
    cacheButton ("btnTap");
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* MiniPopsProcessor::createEditor() { return new MiniPopsEditor (*this); }

const std::vector<omega::FactoryPreset>& MiniPopsProcessor::presetTable() const { return factoryPresets(); }

Settings MiniPopsProcessor::readSettings() const
{
    const auto on = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.instrument = juce::jlimit (0, numInstruments - 1, juce::roundToInt (instrument->load()));
    s.otherSnare = on (variant);
    s.distortionOn = on (distortionOn);
    s.writing = on (mode);
    s.run = on (run);
    const int source = juce::roundToInt (sync->load());
    s.hostSync = (source == syncMidi || source == syncUsb) && canSyncToHost();
    s.waitForSync = source == syncTrigger;
    s.syncRate = juce::jlimit (0, (int) syncRates.size() - 1, juce::roundToInt (syncRate->load()));
    return s;
}

int MiniPopsProcessor::selectedPattern() const noexcept
{
    return juce::jlimit (0, numPatterns - 1, juce::roundToInt (patternChoice->load()));
}

void MiniPopsProcessor::readPanel()
{
    engine.sequencer().selectPattern (selectedPattern());
    auto settings = readSettings();
    settings.run = mayRun (settings.run, settings.hostSync || settings.waitForSync || engine.transport().isMidiClockActive());
    engine.setSettings (settings);
    applyCables (engine.patchBay());
    pollPresses ([this] (int) { engine.tap(); });
}

void MiniPopsProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())       engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())      engine.noteOff (m.getNoteNumber());
    else if (m.isMidiClock())    engine.transport().midiClockPulse();
    else if (m.isMidiStart())    engine.midiStart();
    else if (m.isMidiContinue()) engine.transport().midiContinue();
    else if (m.isMidiStop())     engine.transport().midiStop();
}

void MiniPopsProcessor::endBlock()
{
    stepView.store (engine.playingStep(), std::memory_order_relaxed);
    patternView.store (engine.sequencer().playingPattern(), std::memory_order_relaxed);
}

// ---- Patterns

void MiniPopsProcessor::setPattern (int index, const omega::DrumPattern& p)
{
    engine.sequencer().setPattern (index, p);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void MiniPopsProcessor::toggleStep (int index, int which, int step)
{
    const bool on = (stepsOf (pattern (index), which) >> step & 1) != 0;
    setStep (engine.sequencer(), index, which, step, ! on);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

juce::String MiniPopsProcessor::patternName (int index)
{
    return juce::String (index < 16 ? "I-" : "II-") + juce::String (index % 16 + 1);
}

juce::String MiniPopsProcessor::patternTitle (int index) const
{
    const auto now = pattern (index);
    for (const auto& r : rhythms)
        if (inSixteenths (r.pattern) == now)
            return patternName (index) + "  " + juce::String (r.name).toUpperCase();
    return patternName (index);
}

void MiniPopsProcessor::writeExtraState (juce::ValueTree& state) const { writeDrumPatterns (state, engine.sequencer(), numVoices); }
void MiniPopsProcessor::readExtraState (const juce::ValueTree& state) { readDrumPatterns (state, engine.sequencer(), numVoices); }
} // namespace omega::minipops7
