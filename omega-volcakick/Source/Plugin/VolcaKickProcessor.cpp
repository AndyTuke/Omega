#include "Plugin/VolcaKickProcessor.h"

#include "Plugin/VolcaKickFactoryPresets.h"
#include "Plugin/VolcaKickLines.h"
#include "UI/VolcaKickEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>
#include <Persistence/StepNoteState.h>

namespace omega::volcakick
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaKick" };
const juce::StringArray& laneNames()
{
    static const juce::StringArray names { "colour", "pulse", "attack", "decay", "drive", "tone", "pitch", "bend", "time", "accent",
                                           "colourEnd", "pulseEnd", "attackEnd", "decayEnd", "driveEnd", "toneEnd", "pitchEnd", "bendEnd", "timeEnd", "accentEnd" };
    return names;
}

juce::String pitchText (float v, int) { return juce::String (semitonesOf (v), 2) + " st"; }
float pitchValue (const juce::String& t) { return juce::jlimit (0.0f, 1.0f, t.getFloatValue() / 36.0f); }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VolcaKickProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, pitch);
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { knobSpecs[pitch].id, 1 }, knobSpecs[pitch].name, juce::NormalisableRange<float> (0.0f, 1.0f), knobSpecs[pitch].defaultValue,
                                                             juce::AudioParameterFloatAttributes().withStringFromValueFunction (pitchText).withValueFromStringFunction (pitchValue)));
    addKnobParameters (layout, knobSpecs + bend, numKnobs - bend);
    addSequenceParameters (layout, numSequences);
    addChainParameter (layout, numSequences);
    addChoice (layout, "roll", "Roll", juce::StringArray (rollNames, numRolls), 0);
    addToggle (layout, "octaveUp", "1 Octave Up", false);
    addToggle (layout, "twoOctavesUp", "2 Octaves Up", false);
    addToggle (layout, "sustain", "Sustain", false);
    addCableParameters (layout, VolcaKickEngine::makePatchBay());
    return layout;
}

VolcaKickProcessor::VolcaKickProcessor() : MotionProcessor (product, stateType, createLayout())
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
    roll = parameterPointer ("roll");
    octaveUp = parameterPointer ("octaveUp");
    twoOctavesUp = parameterPointer ("twoOctavesUp");
    sustain = parameterPointer ("sustain");
    cacheCableParameters (engine.patchBay());
    playLines ("Init", sequencer(), notes(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaKickProcessor::createEditor() { return new VolcaKickEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaKickProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaKickProcessor::readPanel()
{
    const auto isOn = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.steps = sequenceSettings();
    s.roll = juce::jlimit (0, numRolls - 1, juce::roundToInt (roll->load()));
    s.octave = isOn (octaveUp);
    s.twoOctaves = isOn (twoOctavesUp);
    s.sustain = isOn (sustain);
    s.effects = effectsNow();
    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    takeKeys ([this] (int note, bool down) { down ? engine.noteOn (note, 100) : engine.noteOff (note); });
}

void VolcaKickProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 4096.0f);
}

void VolcaKickProcessor::endBlock()
{
    MotionProcessor::endBlock();
    std::uint64_t low = 0, high = 0;
    if (const int note = engine.noteSounding(); note >= 0)
        (note < 64 ? low : high) |= std::uint64_t { 1 } << note % 64;
    showSounding (low, high);
}

// ---- States and presets

void VolcaKickProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), numRows);
    writeStepNotes (state, engine.notes());
    writeMotion (state, motion(), laneNames());
}

void VolcaKickProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), numRows);
    readStepNotes (state, engine.notes());
    readMotion (state, motion(), laneNames());
}

void VolcaKickProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playLines (preset.name, sequencer(), notes(), motion()); }
} // namespace omega::volcakick
