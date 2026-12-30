#include "Plugin/VolcaBassProcessor.h"

#include "Plugin/VolcaBassFactoryPresets.h"
#include "Plugin/VolcaBassLines.h"
#include "UI/VolcaBassEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>
#include <Persistence/StepNoteState.h>

namespace omega::volcabass
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaBass" };
const juce::StringArray& laneNames()
{
    static const juce::StringArray names { "octave", "peak", "cutoff", "lfoRate", "lfoInt", "pitch1", "pitch2", "pitch3", "attack", "decay", "egInt",
                                           "peakEnd", "cutoffEnd", "lfoRateEnd", "lfoIntEnd", "attackEnd", "decayEnd", "egIntEnd" };
    return names;
}

juce::String octaveText (float v, int) { return "Octave " + juce::String (octaveOf (v) + 1); }
float octaveValue (const juce::String& t) { return juce::jlimit (0.0f, 1.0f, ((float) t.retainCharacters ("0123456789").getIntValue() - 0.5f) / (float) numOctaves); }
juce::String pitchText (float v, int) { const float s = semitonesOf (v); return (s > 0.005f ? "+" : "") + (std::fabs (s) < 0.995f ? juce::String (juce::roundToInt (100.0f * s)) + " ct" : juce::String (juce::roundToInt (s)) + " st"); }
float pitchValue (const juce::String& t) { return knobOfSemitones (juce::jlimit (-12.0f, 12.0f, t.getFloatValue() * (t.contains ("ct") ? 0.01f : 1.0f))); }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VolcaBassProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto inWords = [&layout] (int k, auto text, auto value)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { knobSpecs[k].id, 1 }, knobSpecs[k].name, juce::NormalisableRange<float> (0.0f, 1.0f), knobSpecs[k].defaultValue,
                                                                 juce::AudioParameterFloatAttributes().withStringFromValueFunction (text).withValueFromStringFunction (value)));
    };
    inWords (octave, octaveText, octaveValue);
    addKnobParameters (layout, knobSpecs + peak, pitch1 - peak);
    for (int k : { pitch1, pitch2, pitch3 })
        inWords (k, pitchText, pitchValue);
    addKnobParameters (layout, knobSpecs + attack, numKnobs - attack);
    addSequenceParameters (layout, numSequences);

    addChoice (layout, "vco", "Selected VCO", { "VCO 1", "VCO 2", "VCO 3" }, 0);
    addChoice (layout, "group", "VCO Group", { "Separate", "1 with 2", "Together" }, together);
    addChoice (layout, "wave1", "VCO 1 Wave", { "Saw", "Square" }, 0);
    addChoice (layout, "wave2", "VCO 2 Wave", { "Saw", "Square" }, 0);
    addChoice (layout, "wave3", "VCO 3 Wave", { "Saw", "Square" }, 0);
    addToggle (layout, "mute1", "VCO 1 Mute", false);
    addToggle (layout, "mute2", "VCO 2 Mute", false);
    addToggle (layout, "mute3", "VCO 3 Mute", false);
    addToggle (layout, "lfoAmp", "LFO To Amp", false);
    addToggle (layout, "lfoPitch", "LFO To Pitch", false);
    addToggle (layout, "lfoCutoff", "LFO To Cutoff", true);
    addChoice (layout, "lfoWave", "LFO Wave", { "Triangle", "Square" }, 0);
    addToggle (layout, "sustain", "Sustain", false);
    addToggle (layout, "ampEg", "Amp EG", false);
    addCableParameters (layout, VolcaBassEngine::makePatchBay());
    return layout;
}

VolcaBassProcessor::VolcaBassProcessor() : MotionProcessor (product, stateType, createLayout())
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
    for (int i = 0; i < numOscillators; ++i)
    {
        mutes[(size_t) i] = parameterPointer ("mute" + juce::String (i + 1));
        waves[(size_t) i] = parameterPointer ("wave" + juce::String (i + 1));
    }
    group = parameterPointer ("group");
    vco = parameterPointer ("vco");
    lfoAmp = parameterPointer ("lfoAmp");
    lfoPitch = parameterPointer ("lfoPitch");
    lfoCutoff = parameterPointer ("lfoCutoff");
    lfoWave = parameterPointer ("lfoWave");
    sustain = parameterPointer ("sustain");
    ampEg = parameterPointer ("ampEg");
    cacheCableParameters (engine.patchBay());
    playLines ("Init", sequencer(), notes(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaBassProcessor::createEditor() { return new VolcaBassEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaBassProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaBassProcessor::readPanel()
{
    const auto isOn = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < mutes.size(); ++i)
    {
        s.muted[i] = isOn (mutes[i]);
        s.square[i] = isOn (waves[i]);
    }
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.steps = sequenceSettings();
    s.group = juce::roundToInt (group->load());
    s.chosen = juce::roundToInt (vco->load());
    s.lfoToAmp = isOn (lfoAmp);
    s.lfoToPitch = isOn (lfoPitch);
    s.lfoToCutoff = isOn (lfoCutoff);
    s.lfoSquare = isOn (lfoWave);
    s.sustain = isOn (sustain);
    s.ampEnvelope = isOn (ampEg);
    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    takeKeys ([this] (int note, bool down) { down ? engine.noteOn (note, 100) : engine.noteOff (note); });
}

void VolcaBassProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 4096.0f);
}

void VolcaBassProcessor::endBlock()
{
    MotionProcessor::endBlock();
    std::uint64_t low = 0, high = 0;
    for (int i = 0; i < numOscillators; ++i)
        if (const int note = engine.noteSounding (i); note >= 0)
            (note < 64 ? low : high) |= std::uint64_t { 1 } << note % 64;
    showSounding (low, high);
}

// ---- States and presets

void VolcaBassProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), numOscillators);
    writeStepNotes (state, engine.notes());
    writeMotion (state, motion(), laneNames());
}

void VolcaBassProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), numOscillators);
    readStepNotes (state, engine.notes());
    readMotion (state, motion(), laneNames());
}

void VolcaBassProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playLines (preset.name, sequencer(), notes(), motion()); }
} // namespace omega::volcabass
