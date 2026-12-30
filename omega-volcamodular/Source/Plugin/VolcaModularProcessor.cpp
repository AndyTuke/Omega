#include "Plugin/VolcaModularProcessor.h"

#include "Plugin/VolcaModularFactoryPresets.h"
#include "Plugin/VolcaModularLines.h"
#include "UI/VolcaModularEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>
#include <Persistence/StepNoteState.h>

namespace omega::volcamodular
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaModular" };
const juce::StringArray& laneNames()
{
    // The knobs, and then where each of them ends its step
    static const juce::StringArray names { "ratio", "mod", "fold", "attack", "release", "shape", "time", "cutoff1", "cutoff2", "space",
                                           "ratioEnd", "modEnd", "foldEnd", "attackEnd", "releaseEnd", "shapeEnd", "timeEnd", "cutoff1End", "cutoff2End", "spaceEnd" };
    return names;
}

juce::String ratioText (float v, int) { return juce::String (ratioOf (v), 2) + ":1"; }
float ratioValue (const juce::String& t) { return knobOfRatio (t.getFloatValue()); }
const char* const noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VolcaModularProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { knobSpecs[ratio].id, 1 }, knobSpecs[ratio].name, juce::NormalisableRange<float> (0.0f, 1.0f), knobSpecs[ratio].defaultValue,
                                                             juce::AudioParameterFloatAttributes().withStringFromValueFunction (ratioText).withValueFromStringFunction (ratioValue)));
    addKnobParameters (layout, knobSpecs + modulation, numKnobs - modulation);
    addSequenceParameters (layout, numSequences, false);
    addChainParameter (layout, numSequences);
    juce::StringArray scaleNames, tonics;
    for (const auto& s : keyScales)
        scaleNames.add (s.name);
    for (int i = 0; i < 12; ++i)
        tonics.add (noteNames[(i + 9) % 12]);
    addChoice (layout, "scale", "Scale", scaleNames, 0);
    addChoice (layout, "tonic", "Tonic", tonics, tonicKey);
    addChoice (layout, "octave", "Octave", { "-2", "-1", "0", "+1", "+2" }, 2);
    addToggle (layout, "longGates", "Long Gates", true);
    addChoice (layout, "stepOrder", "Step Order", { "Forward", "Bounce", "Stochastic" }, 0);
    for (int i = 0; i < 12; ++i)
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "cents" + juce::String (i), 1 }, "Microtune " + juce::String (noteNames[i]), juce::NormalisableRange<float> (-100.0f, 100.0f), 0.0f,
                                                                 juce::AudioParameterFloatAttributes().withLabel ("cents")));
    addCableParameters (layout, VolcaModularEngine::makePatchBay());
    return layout;
}

VolcaModularProcessor::VolcaModularProcessor() : MotionProcessor (product, stateType, createLayout())
{
    attach (engine.motionSequencer());
    std::vector<MotionKnob> turned;
    for (int i = 0; i < numKnobs; ++i)
    {
        knobParameters[(size_t) i] = parameterPointer (knobSpecs[i].id);
        if (i < numMotionKnobs)
            turned.push_back ({ knobSpecs[i].id, 0, i });
    }
    cacheMotionKnobs (turned);
    for (int i = 0; i < 12; ++i)
        cents[(size_t) i] = parameterPointer ("cents" + juce::String (i));
    octave = parameterPointer ("octave");
    longGates = parameterPointer ("longGates");
    order = parameterPointer ("stepOrder");
    cacheCableParameters (engine.patchBay());
    playLines ("Init", sequencer(), notes(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaModularProcessor::createEditor() { return new VolcaModularEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaModularProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaModularProcessor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.steps = sequenceSettings();
    s.steps.order = (StepOrder) juce::roundToInt (order->load());
    for (size_t i = 0; i < cents.size(); ++i)
        s.cents[i] = cents[i]->load();
    s.octave = juce::roundToInt (octave->load()) - 2;
    s.longGates = longGates->load() > 0.5f;
    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    takeKeys ([this] (int note, bool down) { down ? engine.noteOn (note, 100) : engine.noteOff (note); });
}

void VolcaModularProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 4096.0f);
}

void VolcaModularProcessor::endBlock()
{
    MotionProcessor::endBlock();
    std::uint64_t low = 0, high = 0;
    if (const int note = engine.noteSounding(); note >= 0)
        (note < 64 ? low : high) |= std::uint64_t { 1 } << note % 64;
    showSounding (low, high);
    steppedUp.store (engine.steppedVolts() > 0.0f, std::memory_order_relaxed);
    smoothUp.store (engine.smoothVolts() > 0.0f, std::memory_order_relaxed);
}

// ---- States and presets

void VolcaModularProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), 1);
    writeStepNotes (state, engine.notes());
    writeMotion (state, motion(), laneNames());
}

void VolcaModularProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), 1);
    readStepNotes (state, engine.notes());
    readMotion (state, motion(), laneNames());
}

void VolcaModularProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playLines (preset.name, sequencer(), notes(), motion()); }
} // namespace omega::volcamodular
