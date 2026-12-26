#include "Plugin/LmDrumProcessor.h"

#include <Persistence/DrumPatternState.h>

namespace omega::lmdrum
{
namespace
{
const juce::Identifier stateType { "OmegaLmDrum" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout LmDrumProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    juce::StringArray patterns;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        patterns.add (patternName (i));
    addChoice (layout, "pattern", "Pattern", patterns, 0);
    addToggle (layout, "run", "Play / Stop", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    addToggle (layout, "click", "Click", false);

    addCableParameters (layout, LmDrumEngine::makePatchBay());
    return layout;
}

LmDrumProcessor::LmDrumProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));
    patternChoice = parameterPointer ("pattern");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    click = parameterPointer ("click");
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

const std::vector<omega::FactoryPreset>& LmDrumProcessor::presetTable() const
{
    static const std::vector<omega::FactoryPreset> none; // they come with the panel
    return none;
}

void LmDrumProcessor::readPanel()
{
    const auto on = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.run = on (run);
    s.hostSync = on (hostSync) && canSyncToHost();
    s.recording = on (record);
    s.click = on (click);
    engine.sequencer().selectPattern (juce::roundToInt (patternChoice->load()));
    engine.setSettings (s);
    applyCables (engine.patchBay());
}

void LmDrumProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); // a drum rings until its memory ends, so note-offs mean nothing
    else if (m.isMidiClock())    engine.transport().midiClockPulse();
    else if (m.isMidiStart())    engine.midiStart();
    else if (m.isMidiContinue()) engine.transport().midiContinue();
    else if (m.isMidiStop())     engine.transport().midiStop();
}

void LmDrumProcessor::endBlock()
{
    stepView.store (engine.playingStep(), std::memory_order_relaxed);
    patternView.store (engine.sequencer().playingPattern(), std::memory_order_relaxed);
}

// ---- Patterns

juce::String LmDrumProcessor::patternName (int index)
{
    return juce::String (index < 16 ? "A-" : "B-") + juce::String (index % 16 + 1);
}

juce::String LmDrumProcessor::patternTitle (int index) const
{
    const auto now = engine.sequencer().pattern (index);
    for (const auto& b : beats)
        if (b.pattern == now)
            return patternName (index) + "  " + juce::String (b.name).toUpperCase();
    return patternName (index);
}

void LmDrumProcessor::writeExtraState (juce::ValueTree& state) const { writeDrumPatterns (state, engine.sequencer(), numVoices); }
void LmDrumProcessor::readExtraState (const juce::ValueTree& state) { readDrumPatterns (state, engine.sequencer(), numVoices); }
} // namespace omega::lmdrum
