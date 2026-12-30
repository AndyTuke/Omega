#include "Plugin/VolcaKeysProcessor.h"

#include "Plugin/VolcaKeysFactoryPresets.h"
#include "Plugin/VolcaKeysLines.h"
#include "UI/VolcaKeysEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>
#include <Persistence/StepNoteState.h>

namespace omega::volcakeys
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaKeys" };
const juce::StringArray& laneNames()
{
    // The knobs, and then where each of them ends its step
    static const juce::StringArray names { "detune", "portamento", "pitchEg", "cutoff", "cutoffEg", "lfoRate", "lfoPitch", "lfoCutoff", "attack", "decay", "sustain", "delayTime", "feedback",
                                           "detuneEnd", "portamentoEnd", "pitchEgEnd", "cutoffEnd", "cutoffEgEnd", "lfoRateEnd", "lfoPitchEnd", "lfoCutoffEnd", "attackEnd", "decayEnd", "sustainEnd", "delayTimeEnd", "feedbackEnd" };
    return names;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VolcaKeysProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addSequenceParameters (layout, numSequences, false);
    addFluxParameters (layout);
    addChoice (layout, "voice", "Voice", { "Poly", "Unison", "Octave", "Fifth", "Unison Ring", "Poly Ring" }, poly);
    addChoice (layout, "octave", "Octave", { "32'", "16'", "8'", "4'", "2'", "1'" }, plainFootage);
    addChoice (layout, "lfoWave", "LFO Wave", { "Saw", "Triangle", "Square" }, lfoTriangle);
    addToggle (layout, "lfoSync", "LFO Trigger Sync", false);
    addToggle (layout, "stepTrigger", "Step Trigger", false);
    addToggle (layout, "tempoDelay", "Tempo Delay", false);
    addToggle (layout, "metronome", "Metronome", false);
    addCableParameters (layout, VolcaKeysEngine::makePatchBay());
    return layout;
}

VolcaKeysProcessor::VolcaKeysProcessor() : MotionProcessor (product, stateType, createLayout())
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
    voicing = parameterPointer ("voice");
    footage = parameterPointer ("octave");
    lfoWave = parameterPointer ("lfoWave");
    trigSync = parameterPointer ("lfoSync");
    stepTrigger = parameterPointer ("stepTrigger");
    tempoDelay = parameterPointer ("tempoDelay");
    metronome = parameterPointer ("metronome");
    cacheCableParameters (engine.patchBay());
    playLines ("Init", sequencer(), notes(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaKeysProcessor::createEditor() { return new VolcaKeysEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaKeysProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaKeysProcessor::readPanel()
{
    const auto isOn = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.steps = sequenceSettings();
    s.voicing = juce::roundToInt (voicing->load());
    s.footage = juce::roundToInt (footage->load());
    s.lfoWave = juce::roundToInt (lfoWave->load());
    s.lfoStartsWithNote = isOn (trigSync);
    s.stepTrigger = isOn (stepTrigger);
    s.delayFollowsTempo = isOn (tempoDelay);
    s.metronome = isOn (metronome);
    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    takeKeys ([this] (int note, bool down) { down ? engine.noteOn (note, 100) : engine.noteOff (note); });
}

void VolcaKeysProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 4096.0f);
}

void VolcaKeysProcessor::endBlock()
{
    MotionProcessor::endBlock();
    std::uint64_t low = 0, high = 0;
    for (int i = 0; i < numOscillators; ++i)
        if (const int note = engine.noteSounding (i); note >= 0)
            (note < 64 ? low : high) |= std::uint64_t { 1 } << note % 64;
    showSounding (low, high);
}

// ---- States and presets

void VolcaKeysProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), 1);
    writeStepNotes (state, engine.notes());
    writeMotion (state, motion(), laneNames());
}

void VolcaKeysProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), 1);
    readStepNotes (state, engine.notes());
    readMotion (state, motion(), laneNames());
}

void VolcaKeysProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playLines (preset.name, sequencer(), notes(), motion()); }
} // namespace omega::volcakeys
